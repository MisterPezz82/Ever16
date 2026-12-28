/* SPDX-License-Identifier: GPL-3.0-or-later   see zoom.h. Nothing here divides; the products are of 16 bits */
#include "zoom.h"
#ifdef DEBUG
#define DBG(a,b,c) (*(volatile u16 *)0x2f1008=(a),*(volatile u16 *)0x2f100a=(b),*(volatile u16 *)0x2f100c=(c))
#else
#define DBG(a,b,c)
#endif
#define COLD __attribute__((section(".cold")))
#define AS static inline __attribute__((always_inline))
COLD static struct zpic pics[ZCOPIES];
static struct zpic *bucket[64],*own[2*ZUNITS],*zfree; static u16 znext; u8 zline[64];
struct was { u32 key; u16 size; struct zpic *p; u16 x; u8 y,cut; };
struct ent { u16 x; u8 y,pri; struct zpic *best,*job; u32 key; u16 size; u8 col,rows,smoke,trows; u16 tsize,off,urge; s16 dz,dx; struct was *w; u8 hold,cut; };   /* x, y, pri: from the list, which may be another one by the time they are used. smoke: a puff of it, asked for in one of two sizes: size and rows are what is asked for, tsize and trows what the list says. best: what can be shown. off: how far its size is from the one due, 99 nothing */
COLD static struct ent ents[ZENTS]; static u16 nents;
COLD static struct was was[ZENTS];      /* what each place of the list had in the last picture, and what was shown for it */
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
AS u16 hash(u32 key) { u16 a=key>>16; return (a^(a>>6))&63; }
static void drop(struct zpic *p) {
    struct zpic **b=&bucket[hash(p->key)]; while(*b!=p) b=&(*b)->next; *b=p->next;
    if(p->units) { struct zpic **o=own+p->unit; for(u16 n=p->units;n;n--) *o++=0; } p->units=0; p->next=zfree; zfree=p;
}
void zoom_clear(void) { job_limit=0; for(u16 i=0;i<64;i++) bucket[i]=0; for(u16 i=0;i<2*ZUNITS;i++) own[i]=0; zfree=0; struct zpic *p=pics+ZCOPIES; for(u16 i=ZCOPIES;i;i--) { p--; p->units=0; p->seen=now; p->next=zfree; zfree=p; } znext=0; widekey=0; nents=njob=nzcopy=0; for(u16 i=0;i<ZENTS;i++) { was[i].size=0xffff; was[i].p=0; was[i].cut=0; } }
void zoom_range(u16 low) { for(u16 i=2*zlow;i<2*low;i++) if(own[i]) drop(own[i]); zlow=low; }
void zoom_drop(u16 col) { for(u16 h=0;h<64;h++) for(struct zpic *p=bucket[h];p;) { struct zpic *n=p->next; if(p->col==col) { if(p->whole) p->look|=1; else drop(p); } p=n; } }
/* room for a copy: the next run of units in turn that nothing on show is using */
static u16 place(struct zpic *p,u16 n) {
    /* The host partitions VRAM in eights. Allocate in groups of four internally. */
    const u16 lo=2*zlow,hi=2*zunits;
    u16 at=znext,run=0; const u16 t=now; if(at+n>hi || at<lo) at=lo;
    for(s16 k=hi-lo+n;k>0;) {          /* from one copy to the next: they lie in one piece each */
        const struct zpic *x=own[at]; u16 w=1;
        if(x) { w=x->unit+x->units-at; if(x->seen==t || (x->puff && (u16)(t-x->seen)<12)) { run=0; goto on; } }
        run+=w;
        if(run>=n) {
            at+=w-run; struct zpic **q=own+at; p->unit=at; p->units=n; at+=n; znext=at>=hi?lo:at;
            for(u16 m=n;m;m--,q++) { if(*q) { u16 u=p->unit,v=p->units; drop(*q); p->unit=u; p->units=v; } *q=p; } return 1;
        }
    on: at+=w; k-=w; if(at>=hi) { at=lo; run=0; }
    }
    return 0;
}
/* The smoke round a boss is one picture, 17 times over in 16 sizes and 3 to 5 sets of colours: twice the tiles, sprites and dots of a line a console has.
   Here it has two sizes, none wider than two sprites, and only as many puffs show as there is room for, the front ones first */
#define SMOKE(w3,w4) ((w3)==0x01d0 && ((w4)&0xf00)==0x600)
/* the column of light at the end of a round (bank 4): it must stay behind the head that rises in it */
#define COLUMN(k) (((k)&0x1e00)==0x800 && (u16)((k)>>16)>=0xfbae && (u16)((k)>>16)<=0xfdbd)
static const struct { u16 size; u8 rows; } puff[2]={{14*33,54},{22*33,46}};
u16 zskip,zskipped,zmask[64],zflash[4]; u8 zred[64]; u16 zload[14]; u8 zsmoke,zfull; u16 zsum; u16 zst_puffs,zst_hidden,zst_cut;       /* dots on each band of 16 lines, the text's put in by the caller */
AS void ask(const struct zpic *p) { Z_ASK(p->key,((u32)(p->size&0x3ff)<<16)|p->rows); }
COLD static struct memo { struct zpic *best,*pend; u16 off,t; u32 pad; } memo[128];      /* what was found for the last puff of the same kind in this picture */
AS u16 area(const struct ent *e) { s16 p=(s8)e->key; if(p<0) p=-p; u16 w=(u16)p<<2; if(e->dx) w=w>240?w-240:8; else if(w>250) w=250; w=(u16)(w*(64-(e->size&31)))>>6; return ((u16)(w*e->rows)>>6)+2; }
void zoom_look(const volatile u16 *s) {
    struct ent *e=ents,**nd=need; struct was *h=was; u16 n=0,ne=0,nn=0; const u16 t=++now; u16 skip=zskipped=zskip; zsmoke=0; zsum=0;
    for(;n<ZENTS;s+=8,h++) {
        u16 w2=s[2]; if(w2&0x8000) break;
        n++; if(w2&0x4000) continue;
        u16 w0=s[0]; s16 rows=(w0>>8)-(u8)w0; if(rows<=0 || (u8)w0>=224) continue;
        u16 rawx=s[1],x=(rawx&511)-0xb8+320; if(x>=640) continue;           /* the scaler's pictures are up to 250 dots wide */
        u16 w4=s[4],size=s[5]&0x3ff; u32 key=((u32)s[3]<<16)|((w4&0x0f00)<<1)|(w2&0x1ff); const u8 c=w4&63; s16 dx=0; const u16 tsize=size; const u8 trows=rows; u8 sm=0;
        if(SMOKE(s[3],w4)) { u16 q=(size&31)>=19; size=puff[q].size; rows=puff[q].rows; sm=1; zsmoke++; if(skip) { skip--; continue; } }
        const s16 sh=size&31,sv=size>>5;
        for(;;) {
            u16 off=99; struct zpic *best=0,*pend=0,*p; struct memo *mm=0;
            if(sm) { mm=(struct memo *)((u8 *)memo+(u16)(((u16)(size==puff[0].size?c:c+64))<<4)); if(mm->t==t) { best=mm->best; pend=mm->pend; off=mm->off; goto found; } }
            struct zpic *oth=0;
            if(!sm && !dx && (p=h->p) && p->key==key && p->size==size && p->col==c && p->rows==rows && p->whole && p->units && !(p->look&1)) { best=p; off=0; goto found; }        /* as in the last picture */
            for(p=bucket[hash(key)];p;p=p->next) if(p->key==key) { if(p->col!=c) { if(p->whole && (!oth || p->seen==t || (u16)(t-p->seen)<(u16)(t-oth->seen))) oth=p; continue; }
                if(!p->whole) pend=p; else { u16 d=offby(p,size,rows,sh,sv); if(p->look&1) d++; if(d<off) { off=d; best=p; if(!d) break; } }
            }
            if(!best && oth && !sm) {       /* it is there in other colours. If those can be turned red, that is all; else they do until the right ones are there */
                if(zred[c] && zmask[oth->col] && !offby(oth,size,rows,sh,sv)) { zflash[zline[oth->col]>>5]|=zmask[oth->col]; best=oth; off=0; pend=0; }
                else { best=oth; off=98; }
            }
            if(mm) { mm->t=t; mm->best=best; mm->pend=pend; mm->off=off; }
        found:
            if(best) best->seen=t;
            e->hold=e->cut=0; e->w=dx?0:h;
            if(!best && !sm && !dx && h->p && h->p->col==c && h->p->whole && h->p->seen==(u16)(t-1)) { best=h->p; best->seen=t; e->hold=1; }     /* rather the last step of a movement for a picture or two more than nothing */
            if(pend) pend->seen=t;
            if(best) zsum+=best->w;
            e->x=rawx; e->y=w0; e->pri=(w4>>6)&3; e->best=best; e->job=pend; e->key=key; e->size=size; e->col=c; e->rows=rows; e->smoke=sm; e->tsize=tsize; e->trows=trows; e->off=off; e->dx=dx;
            /* Request missing actors first, then those with substitute art.
               Smoke also has a background layer and can wait behind both. */
            if(off) { e->urge=off>=98?(sm?0x4000:(!best?0xc000:0x8000))|rows:(u16)off*(u16)rows; e->dz=!dx && !sm && h->key==key && h->size!=0xffff && sh==sv && off<98?sh-(h->size&31):0; *nd++=e; nn++; }
            if(!dx) { h->key=key; h->size=size; } 
            e++; ne++;
            if(dx || size || ne>=ZENTS) break;
            if(best && best->w>=240) widekey=key;                    /* remembered, so that the rest comes at once when only the colours change */
            if(key!=widekey) break;
            dx=240; key+=w2&0x100?-(60UL<<16):60UL<<16;                /* the rest of a wide picture */
        }
        if(ne>=ZENTS) break;
    }
    for(;n<ZENTS && h->size!=0xffff;n++,h++) h->size=0xffff;
    nents=ne; zfull=zsmoke || (zsum>300 && !(t&7)); njob=0; Z_RESTART(); if(!nn) return;
    /* ask, what is missing altogether first, then what is furthest off, the large before the small. guess: tiles asked for; the buffer holds 254 */
    u16 limit=job_limit?job_limit:ZJOBS; job_limit=0;
    for(u16 guess=0,buf=0;njob<limit && guess<180;) {
        struct ent *b=0; u16 top=0; nd=need;
        struct ent **bn=nd; for(u16 k=nn;k;k--) { e=*nd++; if(e->urge>top) { top=e->urge; b=e; bn=nd-1; } }
        if(!b) break;
        *bn=need[--nn];
        struct zpic *p=b->job; const u32 key=b->key; const u16 off=b->off,size=b->size; const u8 c=b->col;
        /* Allow 49 tiles for estimation error in sparse and scaled artwork.
           A resumed upload still needs the whole sprite in the scaler. */
        u16 tiles=p && p->nt?p->nt:(b->best && b->best->key==key && b->best->size==size?b->best->nt:area(b));
        if(njob && buf+tiles>205) continue;
        buf+=tiles;
        if(p && !(off>=98 || !b->dz || offby(p,size,b->rows,size&31,size>>5)<off)) { drop(p); p=0; }
        if(!p) {
            struct zpic *q=bucket[hash(key)],*old=0; u16 m=0,a=0;       /* not too many sizes of one picture */
            for(;q;q=q->next) if(q->key==key && q->col==c) { u16 z=t-q->seen; m++; if(z>a) { a=z; old=q; } }
            if(m>=ZFAMILY && old) drop(old);
            if(!zfree) { static u16 turn; old=0; a=0; q=pics+turn; for(m=ZCOPIES;m;m--) { u16 z=t-q->seen; if(z>a) { a=z; old=q; } if(++turn==ZCOPIES) { turn=0; q=pics; } else q++; if(z>30) break; } if(!old) { zst_noplace++; break; } drop(old); }
            p=zfree; zfree=p->next; p->key=key; p->col=c; p->size=size; p->rows=b->rows; p->whole=0; p->done=0; p->nt=0; p->units=0; p->look=zline[c]; p->puff=b->smoke;
            if(b->dz && off<98 && b->best->nt>150) {              /* it takes more than one blanking: aim at the size it will have */
                s16 z=(size&31)+b->dz+b->dz; if(z<0) z=0; if(z>31) z=31;
                if(z!=(size&31)) { u16 full=((u16)(b->rows*(32+(size>>5))))>>5; p->rows=((u32)full*tall[z])>>15; p->size=z*33; }
            }
            p->h=p->size&31; p->v=p->size>>5;
            struct zpic **f=&bucket[hash(key)]; p->next=*f; *f=p;
        }
        p->seen=t; ask(p); jobpic[njob++]=p; guess+=p->nt?p->nt-p->done:(b->rows>>1)+4;
        b->job=p; nd=need; for(u16 k=nn;k;k--) { e=*nd++; if((u16)(e->key>>16)==(u16)(key>>16) && e->key==key && e->col==c) { e->job=p; *--nd=need[--nn]; } }      /* one copy at a time for each picture */
    }
}
void zoom_take(u16 left) {
    s16 room=left; u16 st; nzcopy=0; if(!njob) return;
    do st=Z_STATE; while(!(st&0x4000));
    const volatile u32 *hd=Z_HEAD;
    u16 n=njob;
    if(st&0x8000) {
        /* Done includes the truncated job and every subsequent empty header.
           Discard the last nonempty job as well: its final piece may be missing.
        */
        zst_over++;
        if((st&0x7f)<n) n=st&0x7f;
        while(n>1 && !((u16)hd[n-1]>>8)) n--;
        if(n==1 && njob>1) job_limit=1;
        if(n && njob>1) n--;      /* one job by itself had the whole buffer: what it gave is all there will ever be */
    }
    struct zcopy *z=zcopy; struct zpic **jp=jobpic;
    for(;n && room>0;n--) {
        struct zpic *p=*jp++; u32 h=*hd++; u16 nt=(u16)h>>8,first=(u8)h;
        if(!p->nt) {
            u16 np=(u16)(h>>16)>>9; if(!nt) { p->whole=1; p->np=0; p->w=0; continue; }
            if(!place(p,(nt+3)>>2)) { zst_noplace++; DBG(0xffff,nt,p->key>>16); continue; }
            if(np>ZPIECES) np=ZPIECES;
            const volatile u32 *q=Z_PIECE+(u8)(h>>16); struct zpiece *o=p->p; u16 w=0; const u16 base=ZSPR0+(p->unit<<2)-first;
            p->np=np; p->nt=nt;
            for(;np;np--,o++) { u32 v=*q++; u16 a=v>>16,b=v,x=(u8)a; o->y=(a>>8)+128; o->x=x+128; u16 sz=(b>>4)&0xf00; o->size=sz; o->ofs=base+(u8)b; x+=((sz>>7)&0x18)+8; if(x>w) w=x; }
            p->w=w>255?255:w;
        }
        if(nt!=p->nt) continue; /* never resume from a shorter buffer */
        u16 k=nt-p->done; if(k>(u16)room) k=room;
        z->src=Z_TILE(first+p->done); z->to=ZSPR0+(p->unit<<2)+p->done; z->tiles=k; z->art=ZART(p->col); z++; nzcopy++;
        p->done+=k; room-=k+4; zst_tiles+=k; if(p->done==nt) p->whole=1;
    }
}
u16 zoom_emit(u16 (*sat)[4],u16 n,u16 top) {
    u16 *o=sat[n]; struct ent *e=ents+nents; u16 first_sat=n; u8 cuts=0;
    if(zfull) {            /* room for the players and the boss, then for the puffs from the front to the back */
        u16 c=n; u8 pass=0; const u8 last=zsmoke?2:1;
        for(;pass<last;pass++) { e=ents+nents; for(u16 k=nents;k;k--) {
            e--; if(e->smoke!=pass) continue; struct zpic *p=e->job && e->job->whole?e->job:e->best; if(e->w) e->w->cut=0; if(!p) continue;
            s16 y=e->y; u16 a=y>>4,b=(u16)(y+e->trows-1)>>4,w=(p->w+7)&0xf8; if(b>13) b=13; if(pass) {
                u8 ok=c+p->np<=80; for(u16 i=a;i<=b && ok;i++) if(zload[i]+w>328) ok=0;
                if(!ok) { e->best=e->job=0; e->smoke=2; zst_hidden++; continue; } zst_puffs++;
            } else if(p->np<=6 && !COLUMN(e->key)) for(u16 i=a;i<=b;i++) if(zload[i]+w>320) { e->cut=1; if(e->w) e->w->cut=1; cuts=1; zst_cut++; break; }       /* the last ones on a full line are not drawn: better a bit of the boss than somebody who moves */
            c+=p->np; for(u16 i=a;i<=b;i++) zload[i]+=w;
        } }
        e=ents+nents;
    }
    if(!zfull && zsum>300) { struct ent *f=ents; for(u16 k=nents;k;k--,f++) if(f->w && f->w->cut) { f->cut=1; cuts=1; } }      /* as it was found a few pictures ago */
    again:
    for(u16 k=nents;k;k--) {
        e--; struct zpic *p=e->best,*j=e->job; u16 size=e->size;
        if(e->smoke==2 || e->cut!=cuts) continue;
        if(j && j->whole && (!p || (p->look&1) || e->hold || p->col!=e->col || offby(j,size,e->rows,size&31,size>>5)<offby(p,size,e->rows,size&31,size>>5))) p=j;        /* it lands in this very blanking */
        if(!p) { zst_missing++; DBG(e->key>>16,j?0x100|j->done:0,j?j->units<<8|j->nt:0); continue; }
        size=e->tsize; u16 ex=e->x; s16 y=e->y; u8 trows=e->trows;
        if(e->w) { struct was *w=e->w; if(e->hold && p==e->best) { ex=w->x; y=w->y; size=p->size; trows=p->rows; } else { w->p=p; w->x=ex; w->y=y; } }
        s16 x=(ex&511)-0xb8+e->dx; u16 at=(u16)(p->look&0x60)<<8; if(e->pri>=top) at|=0x8000;
        if(p->size!=size) {
            zst_near++; s16 d=(p->size&31)-(size&31);     /* both have the same middle */
            if(d) x+=((s32)(s16)((s16)p->w*d)*(s16)wide[p->size&31])>>18;
            y+=((s16)trows-p->rows)>>1;
        } else if(p->rows!=trows) zst_near++;
        else zst_exact++;
        const struct zpiece *q=p->p;
        for(u16 m=p->np;m;m--,q++) {
            s16 py=q->y+y,px=q->x+x; if((u16)(py-97)>=255 || (u16)(px-97)>=351) continue;
            if(n>=80) goto full;
            n++; *o++=py; *o++=q->size|n; *o++=q->ofs|at; *o++=px;
        }
    }
    if(cuts) { cuts=0; e=ents+nents; goto again; }
full: zst_pieces=n-first_sat; if(n) o[-3]&=0xff00; return n;
}
/* the puffs of smoke as they are now, for the front layer: gives back how many, the last in front */
u16 zoom_puffs(struct zpuff *o,u16 most) {
    struct ent *e=ents; u16 n=0; for(u16 k=nents;k && n<most;k--,e++) {
        if(!e->smoke) continue; struct zpic *p=e->job && e->job->whole?e->job:e->best; if(!p) continue;
        s16 d=(p->size&31)-(e->tsize&31); o->x=(e->x&511)-0xb8+(((s32)(s16)((s16)p->w*d)*(s16)wide[p->size&31])>>18); o->y=e->y+(((s16)e->trows-p->rows)>>1);
        o->tile=0x8000|((u16)(p->look&0x60)<<8)|(ZSPR0+(p->unit<<2)); o->size=p->size!=puff[0].size; o++; n++;
    } return n;
}
