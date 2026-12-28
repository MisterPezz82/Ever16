/* SPDX-License-Identifier: GPL-3.0-or-later   see zoom.h. Nothing here divides; the products are of 16 bits */
#include "zoom.h"
#define COLD __attribute__((section(".cold")))
#define AS static inline __attribute__((always_inline))
COLD static struct zpic pics[ZCOPIES];
static struct zpic *bucket[64],*own[ZUNITS],*zfree; static u16 znext; u8 zline[64];
struct ent { s16 x,y; u16 w4; struct zpic *best,*job; u32 key; u16 size; u8 col,rows; u16 off,urge; s16 dz,dx; struct last *held; u16 mir; };      /* mir: 0, or the full width of a sprite that looks the other way: it shows the same copy, turned round by the console */   /* best: what can be shown. off: how far its size is from the one due, 99 nothing */
COLD static struct ent ents[ZENTS]; static u16 nents;
/* what the picture before showed. Art that is new altogether takes a blanking or two: until then the old picture of the same colours nearby stays (an explosion, a step of a walk), if its place in video memory is not needed */
struct last { struct zpic *p; u32 key; u16 size; s16 x,y,ax; u8 col,age,mir,used; };      /* x: where it is drawn, for one that is turned round the right edge. ax: the arcade's x, to know it again by */
 COLD static struct last lasts[2][ZENTS]; static u16 nlast,nheld; static u8 lside;
AS u8 there(const struct last *l) { const struct zpic *p=l->p; return p->units && p->whole && p->key==l->key && p->size==l->size && p->col==l->col; }
struct was { u32 key; u16 size,mir,rows; struct zpic *p; u32 a,b; }; COLD static struct was was[ZENTS];     /* what each place of the list had in the last picture. p, if it was shown just right: then nothing need be looked up when its words a and b are the same */
COLD static struct ent *need[ZENTS];
/* An overflow with just one nonempty header is ambiguous. Give the
   next request the buffer to itself rather than caching a partial sprite. */
static u16 job_limit=0; /* zero uses the normal queue */
static struct zpic *jobpic[ZJOBS]; static u16 njob; static u16 now; static u32 widekey;
COLD struct zcopy zcopy[ZJOBS]; u16 nzcopy,zunits,zlow;
u16 zst_missing,zst_near,zst_exact,zst_noplace,zst_over,zst_tiles,zst_pieces;
/* 65536*2/(64-h) and 65536*32/(32+v)/2 */
#define A(h) (131072UL/(64-(h)))
#define B(v) (1048576UL/(32+(v)))
#define X4(M,n) M(n),M(n+1),M(n+2),M(n+3)
static const u16 wide[32]={X4(A,0),X4(A,4),X4(A,8),X4(A,12),X4(A,16),X4(A,20),X4(A,24),X4(A,28)},tall[32]={X4(B,0),X4(B,4),X4(B,8),X4(B,12),X4(B,16),X4(B,20),X4(B,24),X4(B,28)};
/* 0: this copy will do. A row more or less is let pass at a reduced size, where the arcade rounds top and bottom apart. sh, sv: size's two halves */
AS u16 offby(const struct zpic *p,u16 size,s16 rows,s16 sh,s16 sv) {
    if(p->size==size) { s16 r=p->rows-rows; if(!r) return 0; if(r<0) r=-r; return r>1 || !size?1+(r>>2):0; }
    s16 x=p->h-sh,y=p->v-sv; if(x<0) x=-x; if(y<0) y=-y; return x>y?x:y; }
AS u16 hash(u32 key,u16 col) { u16 a=key>>16; return (a^(a>>6)^col)&63; }
static void drop(struct zpic *p) {
    struct zpic **b=&bucket[hash(p->key,p->col)]; while(*b!=p) b=&(*b)->next; *b=p->next;
    if(p->units) { struct zpic **o=own+p->unit; for(u16 n=p->units;n;n--) *o++=0; } p->units=0; p->next=zfree; zfree=p;
}
void zoom_clear(void) { job_limit=0; for(u16 i=0;i<64;i++) bucket[i]=0; for(u16 i=0;i<ZUNITS;i++) own[i]=0; zfree=0; struct zpic *p=pics+ZCOPIES; for(u16 i=ZCOPIES;i;i--) { p--; p->units=0; p->seen=now; p->next=zfree; zfree=p; } znext=0; widekey=0; nlast=0; nents=njob=nzcopy=0; for(u16 i=0;i<ZENTS;i++) { was[i].size=0xffff; was[i].p=0; } }
void zoom_old(void) { for(u16 h=0;h<64;h++) for(struct zpic *p=bucket[h];p;) { struct zpic *n=p->next; if(p->whole) p->look|=1; else drop(p); p=n; } }
void zoom_drop(u16 col) { for(u16 h=0;h<64;h++) for(struct zpic *p=bucket[h];p;) { struct zpic *n=p->next; if(p->col==col) { if(p->whole) p->look|=1; else drop(p); } p=n; } }
/* room for a copy: the next run of units in turn that nothing on show is using */
static u16 place2(struct zpic *p,u16 n,u8 keep) {
    u16 at=znext,run=0; const u16 t=now; if(at+n>zunits || at<zlow) at=zlow; struct zpic **o=own+at;
    for(u16 k=zunits-zlow+n;k;k--) {
        const struct zpic *x=*o++; at++;
        if(x && (x->seen==t || (keep && x->hold==t))) run=0;
        else if(++run==n) {
            struct zpic **q=o-n; for(u16 m=n;m;m--,q++) { if(*q) drop(*q); *q=p; }
            p->unit=at-n; p->units=n; znext=at==zunits?0:at; return 1;
        }
        if(at==zunits) { at=zlow; run=0; o=own+zlow; }
    }
    return 0;
}
static u16 place(struct zpic *p,u16 n) { return (nheld && place2(p,n,1)) || place2(p,n,0); }
AS void ask(const struct zpic *p) { Z_ASK(p->key,((u32)(p->size&0x3ff)<<16)|p->rows); }
/* about how many tiles it takes: its area */
/* Each dimension rounds up to whole 8-pixel tiles. A sparse sprite may
   use less than its bounding box, so always allow the first job. */
AS u16 area(const struct ent *e) {
    s16 pitch=(s8)e->key;
    if(pitch<0) pitch=-pitch;
    u16 w=(u16)pitch<<2;
    if(e->dx) w=w>240?w-240:8;
    else if(w>250) w=250;
    u16 cols=((u16)(w*(64-(e->size&31)))+511)>>9;
    return cols*((e->rows+7)>>3);
}
void zoom_look(const volatile u16 *s) {
    struct ent *e=ents,**nd=need; struct was *h=was; u16 n=0,ne=0,nn=0; const u16 t=++now;
    for(;n<ZENTS;s+=8,h++) {
        u16 w2=s[2]; if(w2&0x8000) break;
        n++; if(w2&0x4000) continue;
        u16 w0=s[0]; s16 rows=(w0>>8)-(u8)w0; if(rows<=0 || (u8)w0>=224) continue;
        u16 x=(s[1]&511)-0xb8+320; if(x>=640) continue;           /* the scaler's pictures are up to 250 dots wide */
        { struct zpic *p=h->p; const u32 a=*(const volatile u32 *)(s+2),b=*(const volatile u32 *)(s+4);
          if(p && a==h->a && b==h->b && (u16)rows==h->rows && p->key==h->key && p->size==h->size && p->whole && p->units && !(p->look&1) && p->col==(u8)((b>>16)&63)) {
              p->seen=t; e->x=x-320; e->y=(u8)w0; e->w4=b>>16; e->best=p; e->job=0; e->key=p->key; e->size=p->size; e->col=p->col; e->rows=rows; e->off=0; e->dx=0; e->held=0; e->mir=h->mir;
              e++; if(++ne>=ZENTS) break; continue; }
          h->a=a; h->b=b; h->p=0; }
        u16 w4=s[4],size=s[5]&0x3ff; u16 mir=0,adr=s[3];
        /* turned round, the arcade reads the same rows from their other end, pitch-1 words on (study/mirror.py: no exception in all recordings) */
        if(w2&0x100) { s16 pt=(s8)w2; if(pt<0) pt=-pt; adr-=pt-1; mir=pt<<2; w2&=0xff; }
        u32 key=((u32)adr<<16)|((w4&0x0f00)<<1)|(w2&0x1ff); const u8 c=w4&63; const s16 sh=size&31,sv=size>>5; s16 dx=0;
        for(;;) {
            u16 off=99; struct zpic *best=0,*pend=0,*p;
            for(p=bucket[hash(key,c)];p;p=p->next) if(p->key==key && p->col==c) {
                if(!p->whole) pend=p; else { u16 d=offby(p,size,rows,sh,sv); if(p->look&1) d++; if(d<off) { off=d; best=p; if(!d) break; } }
            }
            if(best) best->seen=t;
            if(pend) pend->seen=t;
            e->x=x-320; e->y=(u8)w0; e->w4=w4; e->best=best; e->job=pend; e->key=key; e->size=size; e->col=c; e->rows=rows; e->off=off; e->dx=dx; e->held=0; e->mir=mir;
            if(off) { e->urge=off==99?0x8000|rows:(u16)off*(u16)rows; e->dz=!dx && h->key==key && h->size!=0xffff && sh==sv?sh-(h->size&31):0; *nd++=e; nn++; }
            if(!dx) { h->key=key; h->size=size; h->rows=rows; h->mir=mir; if(!off && best->rows==rows && best->w<240) h->p=best; } 
            e++; ne++;
            if(dx || size || ne>=ZENTS) break;
            if(best && best->w>=240) widekey=key;                    /* remembered, so that the rest comes at once when only the colours change */
            if(key!=widekey) break;
            dx=240; key+=60UL<<16;                /* the rest of a wide picture */
        }
        if(ne>=ZENTS) break;
    }
    for(;n<ZENTS && h->size!=0xffff;n++,h++) { h->size=0xffff; h->p=0; }
    nents=ne; njob=0; nheld=0; Z_RESTART(); if(!nn) return;
    if(nlast) for(u16 k=0;k<nn;k++) {
        e=need[k]; if(e->off!=99 || e->dx) continue;
        struct last *l=lasts[lside],*b=0; u16 d=80;
        for(u16 i=nlast;i;i--,l++) if(l->col==e->col && l->age<12 && l->p->seen!=t && l->used!=(u8)t && there(l)) { s16 x=l->ax-e->x,y=l->y-e->y; if(x<0) x=-x; if(y<0) y=-y; u16 z=x+y; if(z<d) { d=z; b=l; } }
        if(b) { e->held=b; b->used=t; b->p->hold=t; nheld++;       /* several may show the same art: the feet of the lightning */ }
    }
    /* ask, what is missing altogether first, then what is furthest off, the large before the small. guess: tiles asked for; the buffer holds 254 */
    u16 limit=job_limit?job_limit:ZJOBS; job_limit=0;
    for(u16 guess=0,buf=0;njob<limit && guess<180;) {      /* buf: the scaler draws all of a picture again, also what has been copied */
        struct ent *b=0; u16 top=0; nd=need;
        struct ent **bn=nd; for(u16 k=nn;k;k--) { e=*nd++; if(e->urge>top) { top=e->urge; b=e; bn=nd-1; } }
        if(!b) break;
        *bn=need[--nn];
        struct zpic *p=b->job;
        u16 all=p && p->nt?p->nt:area(b);
        if(njob && buf+all>240) continue; /* allow 14 tiles for scaling and rounding */
        buf+=all;
        const u32 key=b->key; const u16 off=b->off,size=b->size; const u8 c=b->col;
        if(p && !(off==99 || !b->dz || offby(p,size,b->rows,size&31,size>>5)<off)) { drop(p); p=0; }
        if(!p) {
            struct zpic *q=bucket[hash(key,c)],*old=0; u16 m=0,a=0;       /* not too many sizes of one picture */
            for(;q;q=q->next) if(q->key==key && q->col==c) { u16 z=t-q->seen; m++; if(z>a) { a=z; old=q; } }
            if(m>=ZFAMILY && old) drop(old);
            if(!zfree) { old=0; a=0; q=pics; for(m=ZCOPIES;m;m--,q++) { u16 z=t-q->seen; if(z>a) { a=z; old=q; } } if(!old) { zst_noplace++; break; } drop(old); }
            p=zfree; zfree=p->next; p->key=key; p->col=c; p->size=size; p->rows=b->rows; p->whole=0; p->done=0; p->nt=0; p->units=0; p->look=zline[c]|(spend[c]!=0);      /* the list can change after sprite_sets(): art fetched before its colours are known is fetched again */
            if(b->dz && off!=99 && b->best->nt>150) {              /* it takes more than one blanking: aim at the size it will have */
                s16 z=(size&31)+b->dz+b->dz; if(z<0) z=0; if(z>31) z=31;
                if(z!=(size&31)) { u16 full=((u16)(b->rows*(32+(size>>5))))>>5; p->rows=((u32)full*tall[z])>>15; p->size=z*33; }
            }
            p->h=p->size&31; p->v=p->size>>5;
            struct zpic **f=&bucket[hash(key,c)]; p->next=*f; *f=p;
        }
        p->seen=t; ask(p); jobpic[njob++]=p; guess+=p->nt?p->nt-p->done:(b->rows>>1)+4;
        b->job=p; nd=need; for(u16 k=nn;k;k--) { e=*nd++; if((u16)(e->key>>16)==(u16)(key>>16) && e->key==key && e->col==c) { e->job=p; *--nd=need[--nn]; } }      /* one copy at a time for each picture */
    }
}
void zoom_take(u16 left) {
    s16 room=left; u16 st; nzcopy=0; if(!njob) return;
    do st=Z_STATE; while(!(st&0x4000));
    u16 n=njob; const volatile u32 *hd=Z_HEAD;
    if(st&0x8000) {     /* the buffer was full. The job that filled it is cut short and those after it are empty, but the scaler counts them as done: ask again. */
        zst_over++; st&=0x7f; if(st<n) n=st;
        while(n>1 && !((u16)hd[n-1]>>8)) n--;
        if(n==1 && njob>1) job_limit=1;
        if(n && njob>1) n--;      /* one job by itself had the whole buffer: what it gave is all there will ever be */
    }
    struct zcopy *z=zcopy; struct zpic **jp=jobpic;
    for(;n && room>0;n--) {
        struct zpic *p=*jp++; u32 h=*hd++; u16 nt=(u16)h>>8,first=(u8)h;
        if(!p->nt) {
            u16 np=(u16)(h>>16)>>9; if(!nt) { p->whole=1; p->np=0; p->w=0; continue; }
            if(!place(p,(nt+7)>>3)) { zst_noplace++; continue; }
            if(np>ZPIECES) np=ZPIECES;
            const volatile u32 *q=Z_PIECE+(u8)(h>>16); struct zpiece *o=p->p; u16 w=0; const u16 base=ZSPR0+(p->unit<<3)-first;
            p->np=np; p->nt=nt;
            for(;np;np--,o++) { u32 v=*q++; u16 a=v>>16,b=v,x=(u8)a; o->y=(a>>8)+128; o->x=x+128; u16 sz=(b>>4)&0xf00; o->size=sz; o->ofs=base+(u8)b; x+=((sz>>7)&0x18)+8; if(x>w) w=x; }
            p->w=w>255?255:w;
        }
        if(nt!=p->nt) continue;          /* never more than there is room for */
        u16 k=nt-p->done; if(k>(u16)room) k=room;
        z->src=Z_TILE(first+p->done); z->to=ZSPR0+(p->unit<<3)+p->done; z->tiles=k; z->art=ZART(p->col); z++; nzcopy++;
        p->done+=k; room-=k+4; zst_tiles+=k; if(p->done==nt) p->whole=1;
    }
}
u16 zoom_emit(u16 (*sat)[4],u16 n,u16 top) {
    u16 *o=sat[n]; struct ent *e=ents+nents; u16 first_sat=n,nl=0; lside^=1; struct last *o2=lasts[lside]; const struct zpic *fp=0; s16 fx=0,fy=0; u16 fa=0;      /* f: the last one drawn */
    for(u16 k=nents;k;k--) {
        e--; struct zpic *p=e->best,*j=e->job; u16 size=e->size;
        if(j && j->whole && (!p || (p->look&1) || offby(j,size,e->rows,size&31,size>>5)<offby(p,size,e->rows,size&31,size>>5))) p=j;        /* it lands in this very blanking */
        struct last *l=0; u8 age=0;
        if(!p) { l=e->held; if(!l || !there(l)) { zst_missing++; continue; } p=l->p; age=l->age+1; size=p->size; }
        u8 mir=e->mir!=0;
        s16 x=e->x+e->dx,y=e->y,ax=e->x; if(l) { ax=l->ax; x=l->x; y=l->y; mir=l->mir; }
        else if(mir) x=e->x-e->dx+(size&31?(u16)(e->mir*(64-(size&31)))>>6:e->mir);      /* the right edge */       /* as they were when the list was read: in a late picture the arcade's is another by now */ u16 at=(u16)(p->look&0x60)<<8; if(((e->w4>>6)&3)>=top) at|=0x8000;
        if(p->size!=size) {
            zst_near++; s16 d=(p->size&31)-(size&31);     /* both have the same middle */
            if(d) { s16 m=((s32)(s16)((s16)p->w*d)*(s16)wide[p->size&31])>>18; if(mir) x-=m; else x+=m; }
            y+=(e->rows-p->rows)>>1;
        } else if(l || p->rows!=e->rows) zst_near++;
        else zst_exact++;
        if(!e->dx && nl<ZENTS) { o2->p=p; o2->key=p->key; o2->size=p->size; o2->x=x; o2->y=y; o2->ax=ax; o2->col=p->col; o2->age=age; o2->mir=mir; o2->used=now-1; o2++; nl++; }
        /* a folded arm is up to seven of the same picture within a few dots of each other: they would use up the console's 320 dots a line, and what is left out hardly shows */
        if(p==fp && at==fa && (u16)(x-fx+4)<9 && (u16)(y-fy+4)<9) continue;
        fp=p; fx=x; fy=y; fa=at;
        const struct zpiece *q=p->p;
        if(mir) {       /* piece by piece from the right edge, 128 is the console's first column */
            at|=0x800; const s16 xr=x+256-8;
            for(u16 m=p->np;m;m--,q++) {
                s16 py=q->y+y,px=xr-q->x-((q->size>>7)&0x18); if((u16)(py-97)>=255 || (u16)(px-97)>=351) continue;
                if(n>=80) goto full;
                n++; *o++=py; *o++=q->size|n; *o++=q->ofs|at; *o++=px;
            }
            continue;
        }
        for(u16 m=p->np;m;m--,q++) {
            s16 py=q->y+y,px=q->x+x; if((u16)(py-97)>=255 || (u16)(px-97)>=351) continue;
            if(n>=80) goto full;
            n++; *o++=py; *o++=q->size|n; *o++=q->ofs|at; *o++=px;
        }
    }
full: nlast=nl; zst_pieces=n-first_sat; if(n) o[-3]&=0xff00; return n;
}
