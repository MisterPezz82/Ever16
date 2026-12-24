/* SPDX-License-Identifier: GPL-3.0-or-later
   E-Swat: Cyber Police on the Mega Drive: the arcade program runs on the console's 68000, and this draws its picture with the
   console's own video chip. The FPGA holds the arcade's tile, text and palette memory and recolours artwork as it is copied. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned long u32; typedef signed char s8; typedef short s16; typedef long s32;
#define R8(a) (*(volatile u8 *)(a))
#define R16(a) (*(volatile u16 *)(a))
#define R32(a) (*(volatile u32 *)(a))
#define CTRL R32(0xc00004)
#define VREG R16(0xc00004)
#define DATA R16(0xc00000)
#define DATAL R32(0xc00000)
#define G8(a) (*(volatile u8 *)(0xffff0000UL|(a)))
#define G16(a) (*(volatile u16 *)(0xffff0000UL|(a)))
/* FPGA */
#define F_ART R16(0x3e0010)     /* {place 6 bits, sprite palette 6 bits} for the sprite window */
#define F_LUT R16(0x3e0012)     /* {arcade colour 11 bits, console colour 4 bits} */
#define F_LUT2 R16(0x3e0014)    /* the same for every other dot */
#define F_BANKS R16(0x3e0016)   /* what the game last wrote to its two tile bank switches: second<<8 | first */
#define F_TEXTDIRTY ((volatile u16 *)0x3e0080)  /* rows of text really changed since last read, 2 words */
#define F_PALDIRTY ((volatile u16 *)0x3e0090)   /* rows of 16 colours really changed since last read, 8 words */
/* The FPGA keeps the background: it walks the 41x29 cells in view of both layers, looks each one's code up in the place table
   and reports what is missing, what is in use, and which rows and edge columns differ from what the console was last sent. */
#define F_SCAN R16(0x3e0020)    /* write: 1 start, 4 front layer always in front, 8 clear the place table. read: busy */
#define F_FIRST R16(0x3e0022)   /* the map word a block copy will start with, so that it is ready in time */
#define F_PAGES(l) R16(0x3e0024+2*(l))
#define F_POS(l) R16(0x3e0028+2*(l))    /* first row in view <<8 | first column */
#define F_MISSES R16(0x3e002c)  /* codes without a place, listed at MISSING */
#define F_PAGES2 R16(0x3e002c)  /* write: the pages of the front layer's last four rows, when they stand elsewhere */
#define F_ODD R16(0x3e002e)     /* 0x8000 one row of the front layer (bits 8-12) begins at another column, 0x4000 the last four do */
#define F_ROWS(l) R32(0x3e0060+4*(l))
#define F_EDGES R16(0x3e0068)   /* 1 left, 2 right column of the front layer changed, 4 and 8 the back layer's */
#define F_USED ((volatile u16 *)0x3e0100)       /* places in view, 16 a word, first is bit 0 */
#define MAPW 0x3c0000UL         /* the console's map, ready to copy: layer<<12 | row<<7 | column<<1. Reading marks it as sent */
#define MISSING ((const volatile u16 *)0x2d0000)
#define TILEW 0x300000UL
#define TEXTW 0x380000UL
#define SPRW 0x3a0000UL
#define TEXTRAM ((volatile u16 *)0x2b0000)
#define TILERAM ((volatile u16 *)0x2a0000)
#define PALRAM ((volatile u16 *)0x260000)
#define SLOTOF ((volatile u16 *)0x2c0000)
#define VRAMCMD(a) (0x40000000UL|((u32)((a)&0x3fff)<<16)|((a)>>14))
/* video memory, in tiles: 0 empty, 1-751 background, 752-799 text, 800-1535 sprites, 1536 back layer's map, 1664-1791 text, 1792 front layer's map,
   1920 sprite list, 1944-1951 text, 1952-1983 line positions, 1984-2047 text */
#define PLANE_A 0xe000
#define PLANE_B 0xc000
#define SATV 0xf000
#define HSCR 0xf400
#define BGN 752
#define TEXT1 25              /* text units with a place of their own among the tables */
#define TEXT2 (TEXT1+6)      /* and these, between background and sprites */
#define SPR0 800
#define SPRUNITS 92             /* of 8 tiles */
#define SPRLESS 52              /* where pages of text borrow the rest */
/* tables made by tools/build.py */
struct gfx { u16 w,h,nt,np; const struct piece *p; u16 bank,src; };
struct piece { s16 y; u16 size,ofs; s16 x; };           /* np of these for each of the four ways round */
struct fit { const u16 *cram; const u8 *line,*lut,*map; const u16 *live,*ref; };        /* live: pairs of arcade colour and place in the console's palette */
struct letter { u32 start; u16 first,pad; };
struct tables { const struct gfx *gfx; const u16 *rec; const u8 *dots; const struct fit *fits; const u16 *colour; const struct letter *title; u32 nfit; };
#define TB ((const struct tables *)0x60000)
#define REC0 0x43f00UL
#define REC1 0x48500UL

#define COLD __attribute__((section(".cold")))      /* the 32 KB the 68000 cannot reach with a short address */
#define AS16 __attribute__((always_inline)) static inline

/* the arcade's own memory */
#define MODE G16(0xc466)
#define OUTPUT G8(0xc426)       /* bit 5: show the picture */
#define PLAYERS G8(0xc468)      /* 4, 5 joined, 2, 3 playing, 7 in a game */

/* ---- work for the next picture, handed to the interrupt */
#define NT (TEXT2+40)           /* text units. The last 40 borrow from the sprites */
struct dma { u8 k93,len0,k94,len1,k95,s0,k96,s1,k97,s2; u16 art,to,go; };      /* a copy, as the words the video chip wants, so that little is left to do when it is made */
#define NJOBS 760
COLD static struct dma jobs[NJOBS]; static u16 njobs,jobtiles; static u32 jsrc; static u16 jdst,jlen;     /* jobtiles: tiles in all. jsrc.. where the last copy ends */
u16 sat[80][4]; u16 nsat; volatile u16 split_y;
static u32 rowdirty[2];
static s16 hs[2],vs[2],hs_odd; static u8 odd,odd_shown;    /* odd: 0, 1 one row (ODDROW) or 2 the last four stand elsewhere */
#define ODDROW 26
/* The score at the bottom (rows 25-27) as part of a layer and not as sprites, for the console draws only 320 dots of sprites on a line and
   the police car at the start of a stage needs them. The stage is then all on the back plane there, and the front plane holds the score.
   strip: 0 no, 1 only the front layer has anything there, and moves to the back plane, 2 the back layer is there already, and what little the
   front layer has takes the place of the cells behind it: both move together, and it is solid but for an edge */
#define STRIP 25
#define STRIPROWS 0x0e000000UL
static u8 strip,strip_new,hud_new; static u32 stripdirty; COLD static u16 hud[3][40];
COLD static struct { u16 to,cell; } over[3*41]; static u16 nover;
static u8 bigjob,on_next,shown; static u8 cram_new; static volatile u8 ready,tick;     /* tick: ends of picture the game has not used yet */
static u16 cram[64];
struct cellup { u16 dst,code; };        /* code 0xffff: clear */
COLD static struct cellup cellq[512]; static volatile u16 cq_in,cq_out;
u16 stat_late,stat_alloc,stat_defer,stat_big,stat_frames,stat_bgfail,stat_norec,stat_recol,stat_skip,stat_units;
#ifdef TIMED
#define MARK(n) (R16(0x2f0000)=(n))
#define VLOG { u16 w=jobtiles<<4,r=0; for(u16 i=0;i<32;i++) r+=((rowdirty[0]>>i)&1)+((rowdirty[1]>>i)&1); if(ready) { R16(0x2f0020)=w>>4; R16(0x2f0022)=njobs; R16(0x2f0024)=r+maps*100; R16(0x2f0026)=edges; } }
#define COUNTS (R16(0x2f0002)=nobs,R16(0x2f0004)=nobs,R16(0x2f0006)=nsat)
static u16 owed;
#define JOBSTALL(w) { u16 b=(w)<<1; b=b>80?b-80:0; if(b) stall(b,off); }       /* waiting itself takes as long as 80 bytes do */
static void stall(u16 bytes,u8 off) {   /* the emulator copies in no time at all, so wait as long as a console would */
    u16 y=R8(0xc00008);
    for(;;) { u16 rate=(off || y>=224)?200:16; if(owed+bytes<rate) { owed+=bytes; return; } bytes-=rate-owed; owed=0; u16 z; while((z=R8(0xc00008))==y){} y=z; }
}
#else
#define stall(b,o)
#define JOBSTALL(w)
#define MARK(n)
#define COUNTS
#define VLOG
#endif
static u8 maps; static u16 edges; static s16 colx[2],rowy[2];   /* maps: 1 rows and edges to send, 2 all */

AS16 void dma_go(u32 src,u16 words,u32 cmd) {
    src>>=1;
    CTRL=((0x9300UL|(words&255))<<16)|0x9400|(words>>8);
    CTRL=((0x9500UL|(src&255))<<16)|0x9600|((src>>8)&255);
    VREG=0x9700|((src>>16)&127);
    CTRL=cmd|0x80;
}
AS16 void map_go(u16 at,u16 words,u32 cmd) { F_FIRST=at; dma_go(MAPW+((u32)at<<1),words,cmd); }      /* at: layer<<11 | row<<6 | column */
static u8 start_t; static volatile u8 start_new,pad_new;     /* what was pressed since the last look, on either pad */
static volatile u8 blend; static u8 blend_now,dip;       /* blend: close colours take turns dot by dot. dip: the arcade's second row of switches, 1 is on */
static void pads(void) {
    u8 out[2];
    for(u16 i=0;i<2;i++) {
        volatile u8 *p=(volatile u8 *)(0xa10003+2*i); u8 a,b;
        *p=0x40; __asm__ volatile("nop\n\tnop\n\tnop"); a=*p; *p=0; __asm__ volatile("nop\n\tnop\n\tnop"); b=*p; *p=0x40;
        a=~a; b=~b;     /* a: C B right left down up   b: start A . . down up */
        u8 v=0;
        if(a&1) v|=0x20;
        if(a&2) v|=0x10;
        if(a&4) v|=0x80;
        if(a&8) v|=0x40;
        if(b&0x10) v|=2;
        if(a&0x10) v|=4;
        if(a&0x20) v|=1;
        out[i]=v; if(b&0x20) start_t|=1<<i; else start_t&=~(1<<i);
    }
    static u8 start_was,pad_was; u8 k=out[0]|out[1]; start_new|=start_t&~start_was; start_was=start_t; pad_new|=k&~pad_was; pad_was=k;
    /* the game has no use for its third button. Between games it opens the options */
    u8 menu=(MODE==0x28 || !(PLAYERS&0x3c)) && (k&1);
    R8(0x281003)=~out[0]; R8(0x281007)=~out[1];
    R8(0x281001)=~((start_t&1?0x10:0)|(start_t&2?0x20:0)|(menu?4:0));
}
/* called at the start of vertical blanking */
static void picture2(void);
void picture(void) { VLOG; MARK(1); picture2(); MARK(0x81); }
static void picture2(void) {
    pads(); if(tick<9) tick++;
    VREG=0x8f02;
    if(!ready) { stat_late++; return; }        /* the game is still working on the next picture */
    stat_frames++;
    u8 want=(OUTPUT&0x20)!=0,off=!want || bigjob || !shown;
    if(bigjob || !want) { VREG=0x8134; shown=0; }
    { u32 a=(u32)sat>>1; u16 n=nsat*4; if(!n) { n=4; }
      CTRL=((0x9300UL|(n&255))<<16)|0x9400|(n>>8); CTRL=((0x9500UL|(a&255))<<16)|0x9600|((a>>8)&255); VREG=0x9700|((a>>16)&127); CTRL=VRAMCMD(SATV)|0x80; stall(n*2,off); }
    if((odd|strip<<4)!=odd_shown) { odd_shown=odd|strip<<4; VREG=odd|strip?0x8b02:0x8b00; VREG=odd==2?0x8014:0x8004; VREG=0x8abe; }        /* a position for each row of cells, and the line interrupt */
    CTRL=0x40000010; DATA=vs[0]; DATA=vs[1];
    if(odd|strip) {
        u16 a=hs[0],b=hs[1]; VREG=0x8f20;
        CTRL=VRAMCMD(HSCR); for(u16 i=0;i<28;i++) DATA=odd?(odd==1?i==ODDROW:i>=24)?hs_odd:a:i>=STRIP?0:a;
        CTRL=VRAMCMD(HSCR+2); for(u16 i=0;i<28;i++) DATA=strip==1 && i>=STRIP?a:b;
        VREG=0x8f02;
    } else { CTRL=VRAMCMD(HSCR); DATA=hs[0]; DATA=hs[1]; }
    if(cram_new) { cram_new=0; CTRL=0xc0000000; const u32 *c=(const u32 *)cram; for(u16 i=0;i<32;i++) DATAL=*c++; }
    const struct dma *j=jobs;
    for(u16 n=njobs;n;n--,j++) { const u32 *w=(const u32 *)j; if(j->art!=0xffff) F_ART=j->art; CTRL=w[0]; CTRL=w[1]; VREG=(u16)(w[2]>>16); { u32 c=w[3]; CTRL=c; } JOBSTALL((j->len1<<8)|j->len0); }
    njobs=0; jobtiles=0; jsrc=0;
    if(maps) {
        if(maps==2) { maps=1; map_go(0,2048,VRAMCMD(PLANE_A)); stall(4096,off); map_go(0x800,2048,VRAMCMD(PLANE_B)); stall(4096,off); if(strip) { hud_new=1; if(strip==1) { map_go(STRIP<<6,192,VRAMCMD(PLANE_B+(STRIP<<7))); stall(384,off); } } }
        else for(u16 l=0;l<2;l++) {
            u32 m=rowdirty[l]; u16 e=edges>>(l*2);
            for(u16 k=1;k<3;k<<=1) if(e&k) {
                u16 c=(colx[l]+(k==2?40:0))&63; const volatile u16 *s=(const volatile u16 *)(MAPW+((u32)l<<12)+(c<<1)); u16 d=(l?PLANE_B:PLANE_A)+(c<<1);
                VREG=0x8f80; CTRL=VRAMCMD(d); if(strip && (!l || strip==1)) {        /* rows 25-27 belong elsewhere, but have to be read */
                    for(u16 i=0;i<25;i++) { DATA=*s; s+=64; }
                    if(!l && strip==1) CTRL=VRAMCMD(PLANE_B+(STRIP<<7)+(c<<1));
                    if(!l && strip==1) for(u16 i=0;i<3;i++) { DATA=*s; s+=64; } else for(u16 i=0;i<3;i++) { (void)*s; s+=64; }
                    CTRL=VRAMCMD(d+(28<<7)); for(u16 i=0;i<4;i++) { DATA=*s; s+=64; }
                } else for(u16 i=0;i<8;i++) { DATA=s[0]; DATA=s[64]; DATA=s[128]; DATA=s[192]; s+=256; } VREG=0x8f02;
            }
            for(u16 r=0;m;) {
                if(!(m&1)) { r++; m>>=1; continue; }
                u16 n=0,r0=r; while(m&1) { n++; r++; m>>=1; }
                u16 d=(l?PLANE_B:PLANE_A)+(r0<<7); map_go((l<<11)|(r0<<6),n<<6,VRAMCMD(d)); stall(n<<7,off);
            }
        }
        if(stripdirty) { map_go(STRIP<<6,192,VRAMCMD(PLANE_B+(STRIP<<7))); stall(384,off); }
        for(u16 i=0;i<nover;i++) { CTRL=VRAMCMD(over[i].to); DATA=over[i].cell; }
        maps=0;
    }
    if(hud_new) { hud_new=0; if(strip) for(u16 r=0;r<3;r++) { CTRL=VRAMCMD(PLANE_A+((STRIP+r)<<7)); const u32 *p=(const u32 *)hud[r]; for(u16 i=0;i<20;i++) DATAL=*p++; } }
    u16 room=off?512:32;
    while(cq_out!=cq_in && room--) {
        struct cellup *c=&cellq[cq_out]; CTRL=VRAMCMD(c->dst);
        if(c->code==0xffff) for(u16 k=0;k<8;k++) DATAL=0;
        else { const volatile u32 *s=(const volatile u32 *)(TEXTW+((u32)c->code<<5)); DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s; }
        cq_out=(cq_out+1)&511;
    }
    if(!bigjob && want && !shown) { shown=1; if(R8(0xc00008)>=224 || R8(0xc00008)<4) VREG=0x8174; else on_next=1; }
    else if(on_next) { on_next=0; VREG=0x8174; }
    if(!want) on_next=0;
    bigjob=0; ready=0;
}

/* ---- colours. A fit is the choice of console colours for one of the game's palette sets */
static const struct fit *fit; static u8 line[192]; static u8 fit_now;
u16 fit_want;                   /* 0-14 the stages, 15 wanted, badge, file, title, plans, ending, ranking */
u16 sline[64];
COLD static u16 cur[2048];      /* the arcade's palette as this knows it */
COLD static u8 lutnow[2048];    /* each arcade colour's pair of console colours */
static u16 livemask[128]; static u8 recol[192],nrecol; static u8 text_recol;
static u8 pal_all;              /* compare every colour */
void menu_fit(u32 d0) {         /* the game asks for a palette set by twice its number */
    static const u8 f[]={15,16,17,18,19,20,21},n[]={14,24,30,32,34,36,38}; u16 d=d0;
    for(u16 i=0;i<7;i++) if(n[i]==d) { fit_want=f[i]; return; }
    if(d<30) fit_want=d>>1;
}
AS16 u8 pair(u8 l,u16 c) { u16 i=(l<<12)|(c&0xfff); if(blend_now) return fit->map[i]; u8 v=fit->map[i>>1]; v=i&1?v&15:v>>4; return v|(v<<4); }
AS16 void put_lut(u16 e,u8 c) { lutnow[e]=c; e<<=4; F_LUT=e|(c&15); F_LUT2=e|(c>>4); }
/* places marked 0x4000 follow one colour until the camera gets to the last room and another, marked 0x8000, from there: the two are never in sight together */
static u16 live_hide,livehid[128],latemask[8],lateq[8];       /* livehid: colours of a row out of sight now. latemask: rows that hold such colours. lateq: those that changed and wait their turn, one a picture */
static struct { const u16 *from; u16 *to; } lives[17];          /* one arcade colour for each place that follows one, those in a place always change together */
static void live_colours(void) { const u16 *t=TB->colour; for(u16 i=0;lives[i].to;i++) *lives[i].to=t[*lives[i].from&0xfff]; cram_new=1; }
static void palettes(void) {
    u8 live=0; nrecol=0;
    { u16 h=G16(0xcd0c)<1275?0x8000:0x4000; if(h!=live_hide) {
        live_hide=h; pal_all=1; live=1; for(u16 i=0;i<128;i++) livehid[i]=0; for(u16 i=0;i<8;i++) latemask[i]=lateq[i]=0;
        for(const u16 *p=fit->live;*p!=0xffff;p+=2) if(p[1]&h) { u16 r=p[0]>>4; livehid[r]|=1<<(p[0]&15); latemask[r>>4]|=1<<(r&15); }
        u16 n=0; for(const u16 *p=fit->live;*p!=0xffff;p+=2) if(!(p[1]&h)) { u16 *c=&cram[p[1]&63],i=0; while(i<n && lives[i].to!=c) i++; if(i==n && n<16) { lives[n].from=&cur[p[0]]; lives[n++].to=c; } }
        lives[n].to=0; } }
    u8 one=1;
    for(u16 w=0;w<8;w++) {
        u16 m=F_PALDIRTY[w],r=w<<4; if(pal_all) { m=0xffff; lateq[w]=0; }
        else if(latemask[w]) { u16 q=lateq[w]|(m&latemask[w]); m&=~latemask[w]; if(q && one) { u16 b=q&-q; one=0; m|=b; q&=~b; } lateq[w]=q; }
        for(;m;m>>=1,r++) {
            if(!(m&1)) continue;
            u16 e=r<<4,lm=livemask[r]; const volatile u16 *p=PALRAM+e; u16 *c=cur+e;
            for(u16 i=0;i<16;i++,e++,p++,c++) {
                if(!(i&1) && *(const volatile u32 *)p==*(u32 *)c) { i++; e++; p++; c++; continue; }
                u16 x=*p; if(x==*c) continue;
                *c=x;
                if(lm>>i&1) { if(!(livehid[r]>>i&1)) live=1; continue; }
                u16 k=r<64?e>>3:64+r;
                if(r>=64 && (i==0 || i==15)) continue;
                u8 v=x==fit->ref[e]?fit->lut[e]:pair(line[k],x);
                if(v!=lutnow[e]) { put_lut(e,v); recol[k]|=1<<(i&7); nrecol=1; }
            }
        }
    }
    pal_all=0; if(live) live_colours();
}

/* ---- background tiles: a cell shows one of 751 places in video memory, shared between equal cells.
   The place table, SLOTOF[key]: 0 not in video memory, negative nothing to draw, otherwise place and palette.
   key: code, + 0x2000 back layer */
COLD static u16 slkey[BGN];     /* what each place holds, 0xffff nothing */
static u8 sldots[BGN]; static u16 slnext[BGN],slprev[BGN],plhead[128];  /* the places of each palette, in a chain */
COLD static u8 slold[BGN]; COLD static u16 oldq[1024]; static u16 oq_in,oq_out;     /* places whose colours have changed since they were copied. slold: 1 in the queue, 2 in it but no longer meant */
static void unplace(u16 s) { u16 k=slkey[s]; if(k==0xffff) return; u16 n=slnext[s],p=slprev[s]; if(p) slnext[p]=n; else plhead[(k>>6)&127]=n; if(n) slprev[n]=p; SLOTOF[k]=0; slkey[s]=0xffff; if(slold[s]) slold[s]=2; }
static u8 text_all,tlist; static u8 valid; static u16 banks; static u8 fg_front,newkeys;

static u16 free_place(void) {   /* the next place nothing in view shows. The FPGA knows which */
    static u16 at=0; u16 s=at,n=BGN;
    do { if(++s>=BGN) s=1; if(!(F_USED[s>>4]>>(s&15)&1)) { at=s; return s; } } while(--n);
    return 0;
}
#define DOTS(real) (TB->dots[real])    /* which of the 8 colours a tile has, a bit each */
AS16 u8 blank(u16 real) { return !(DOTS(real)&0xfe); }
static u16 realof(u16 key) { u16 b=key&0x1000?banks>>8:banks&255; return (b<<12)|(key&0xfff); }
#define SWAB(x) ({ u16 v_=(x); __asm__("rol.w #8,%0":"+d"(v_)::"cc"); v_; })
AS16 void job(u32 src,u16 words,u16 dst,u16 art) {      /* the bytes between, 93 to 97, are always there */
    struct dma *j=&jobs[njobs++]; u32 v=((u32)SWAB(words)<<16)|SWAB((u16)(src>>1));
    __asm__ volatile("movep.l %0,1(%1)"::"d"(v),"a"(j):"memory"); j->s2=(u16)(src>>16)>>1;
    j->art=art; j->to=0x4000|(dst&0x3fff); j->go=0x80|((dst>>14)&3); jobtiles+=words>>4;
}
static void tile_job(u16 key,u16 s) {
    u32 src=(key&0x2000?TILEW+0x40000UL:TILEW)+((u32)(key&0x1fff)<<5); u16 dst=s<<5;
    if(jsrc==src && jdst==dst && (src&0x1ffff)) { jlen+=16; struct dma *j=&jobs[njobs-1]; j->len0=jlen; j->len1=jlen>>8; jobtiles++; }
    else { job(src,16,dst,0xffff); jlen=16; }
    jsrc=src+32; jdst=dst+32;
}
static void miss(u16 key) {
    u16 s,p=(key>>6)&127;
    if((!(key&0x2000) || !p) && blank(realof(key))) { SLOTOF[key]=0x8000; return; }     /* colour 0 of palette 0 is what lies behind everything */
    if(njobs>=NJOBS-140 || !(s=free_place())) { stat_bgfail++; SLOTOF[key]=0; return; }
    unplace(s); { u16 n=plhead[p]; slnext[s]=n; slprev[s]=0; if(n) slprev[n]=s; plhead[p]=s; }
    sldots[s]=key&0x2000?DOTS(realof(key)):DOTS(realof(key))&0xfe; slkey[s]=key; SLOTOF[key]=((u16)line[p]<<13)|s;
    tile_job(key,s);
}
/* measured with study/bottom3.py: where which layer is free, by stage and camera. Past the police car there is no need */
static u8 strip_for(s16 apart) {
    u16 cam=G16(0xcd0c);
    switch(fit_now) {
    case 0: case 2: case 8: case 12: return cam>=32?1:0;                     /* 1.1, 1.3, 3.3, 5.1 */
    case 1: case 7: if(cam>=704) return 0; break;                           /* 1.2, 3.2 */
    case 11: if(cam<352 || cam>=704) return 0; break;                       /* 4.3, once the gate the car drives past is out of sight */
    case 6: if(cam>=704 && cam<1536) return 0; break;                       /* 3.1, where it comes back at the end */
    case 9: if(cam>=560) return 0; break;                                   /* 4.1 */
    default: return 0;
    }
    return apart>=-1 && apart<=1?2:0;
}
static void put_over(u16 r,u16 c) {
    u16 w=((const volatile u16 *)MAPW)[(r<<6)|c],s=w&0x7ff; if(!s || slkey[s]==0xffff || (DOTS(realof(slkey[s]))&1)) return;     /* nothing, or not solid */
    over[nover].to=PLANE_B+(r<<7)+(c<<1); over[nover++].cell=w;
}
static void overlay(void) {
    u32 d=(rowdirty[0]|rowdirty[1])&STRIPROWS; if(maps==2) d=STRIPROWS;
    rowdirty[1]|=d;
    for(u16 r=STRIP;r<STRIP+3;r++) {
        if(d>>r&1) { const volatile u16 *s=(const volatile u16 *)MAPW+(r<<6); for(u16 i=0;i<64;i++) (void)*s++; for(u16 i=0;i<41;i++) put_over(r,(colx[1]+i)&63); }
        else for(u16 k=1;k<3;k<<=1) if((edges|edges>>2)&k) put_over(r,(colx[1]+(k==2?40:0))&63);
    }
}
static void background(void) {
    u16 x[2],y[2]; u8 how=1; u16 c0=G16(0xcd00),xo=0;
    x[0]=(0xc0-(c0&0x8000?0:c0))&0x3ff; x[1]=(0xc0-G16(0xcd02))&0x3ff; y[0]=G16(0xcd04)&0x1ff; y[1]=G16(0xcd06)&0x1ff;
    odd=0;
    if(TEXTRAM[0x7d8]&0x8000) { odd=2; xo=(0xc0-G16(0xcd30))&0x3ff; F_PAGES2=TEXTRAM[0x742]; split_y=((((y[0]>>3)+25)<<3)-192+(TEXTRAM[0x74a]&7))&255; }
    else if(c0&0x8000) { odd=1; xo=(0xc0-(MODE==0x1c?G16(0xcd3a):TEXTRAM[0x7da]))&0x3ff; }
    hs_odd=-(s16)xo;
    { u8 s=(MODE>=0x20 && MODE<=0x2c) && !odd && !y[0] && !y[1]?strip_for(x[0]-x[1]):0; if(s!=strip) { strip=s; strip_new=1; tlist=1; } }
    if(fg_front) how|=4;
    if(newkeys) { newkeys=0; how|=8; for(u16 i=0;i<BGN;i++) { slkey[i]=0xffff; slold[i]=0; } for(u16 i=0;i<128;i++) plhead[i]=0; oq_in=oq_out=0; }
    F_PAGES(0)=G16(0xcd08); F_PAGES(1)=G16(0xcd0a);
    for(u16 l=0;l<2;l++) { colx[l]=x[l]>>3; rowy[l]=y[l]>>3; F_POS(l)=(rowy[l]<<8)|colx[l]; hs[l]=-(s16)x[l]; vs[l]=y[l]&255; }
    F_ODD=odd==1?0x8000|((rowy[0]+ODDROW)&31)<<8|(xo>>3):odd?0x4000|(xo>>3):0;
    F_SCAN=how;
}
static void background_done(void) {     /* the scan ran while the text was looked at */
    while(F_SCAN&1){}
    u16 n=F_MISSES; const volatile u16 *k=MISSING;
    if(n>300 || !valid) { bigjob=1; stat_big++; maps=2; valid=1; } else maps=1;
    while(n--) miss(*k++);
    rowdirty[0]=F_ROWS(0); rowdirty[1]=F_ROWS(1); edges=F_EDGES; stripdirty=0; nover=0;
    if(strip_new) { strip_new=0; rowdirty[0]|=STRIPROWS; rowdirty[1]|=STRIPROWS; }
    if(strip==2) overlay();
    if(strip) { if(strip==1) { stripdirty=rowdirty[0]&STRIPROWS; rowdirty[1]&=~STRIPROWS; } rowdirty[0]&=~STRIPROWS; }
}
/* tiles whose colours changed are copied again: those in view as room allows, the others when they come into view */
static u16 room_left(void) { u16 b=jobtiles+(njobs<<2); for(u16 l=0;l<2;l++) for(u32 m=rowdirty[l];m;m&=m-1) b+=4; return bigjob?1200:b>150?25:175-b; }
static void recolour(void) {
    if(nrecol) for(u16 k=0;k<128;k++) if(recol[k]) { u8 c=recol[k]; for(u16 s=plhead[k],n;s;s=n) {
        n=slnext[s]; if(!(sldots[s]&c) || slold[s]==1) continue;     /* it has none of the colours that changed */
        if(!(F_USED[s>>4]>>(s&15)&1)) unplace(s);
        else { if(!slold[s]) { oldq[oq_in]=s; oq_in=(oq_in+1)&1023; } slold[s]=1; }
    } }
    if(oq_in==oq_out) return;
    u16 room=room_left(); if(!bigjob) room-=room>>2;
    while(oq_out!=oq_in && room && njobs<NJOBS-100) {
        u16 at=oldq[oq_out]; oq_out=(oq_out+1)&1023; u8 o=slold[at]; slold[at]=0;
        if(o==1) { u16 was=njobs; tile_job(slkey[at],at); u16 cost=njobs!=was?5:1; room=room>cost?room-cost:0; stat_recol++; }
    }
}

/* ---- text: small sprites of up to 4x2 cells over everything */
static u16 tcell[28][40]; COLD static u16 traw[28][40]; static u8 tcount[15][10],tslot[15][10]; static u8 tused[NT]; static u8 sprunits;
static void cellput(u16 dst,u16 code) { u16 n=(cq_in+1)&511; if(n==cq_out) return; cellq[cq_in].dst=dst; cellq[cq_in].code=code; cq_in=n; }
COLD static u16 tvram[NT][8];   /* what each unit's 8 tiles hold, or will once the queue is done */
static u16 tplace(u16 t) { return t<16?1664+(t<<3):t<24?1984-128+(t<<3):t==24?1944:t<TEXT2?BGN-TEXT1*8+(t<<3):SPR0+(SPRLESS-TEXT2)*8+(t<<3); }
static void tile_put(u16 t,u16 k,u16 w) { if(tvram[t][k]==w) return; tvram[t][k]=w; cellput((tplace(t)+k)<<5,w?w&0xfff:0xffff); }
static void unit_fill(u16 u,u16 c) {
    u16 t=tslot[u][c]-1;
    for(u16 x=0;x<4;x++) for(u16 y=0;y<2;y++) { s16 r=u*2-1+y; u16 w=(r<0||r>27)?0:tcell[r][c*4+x]; tile_put(t,(x<<1)|y,w); }
}
static void text(void) {
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; u32 m=((u32)b<<16)|a;
    if(text_all) { m=0xfffffff; tlist=1; }
    if(text_recol) { text_recol=0; for(u16 i=0;i<NT;i++) for(u16 k=0;k<8;k++) { u16 w=tvram[i][k]; if(w && tused[i]) { tvram[i][k]=0xfffe; tile_put(i,k,w); } else tvram[i][k]=0xfffe; } }
    if(m&0xfffffff) for(u16 r=0;r<28;r++) if(m>>r&1) {
        const volatile u16 *s=TEXTRAM+(r<<6)+24,*s0=s+40; u16 *raw=traw[r],*t=tcell[r],u=(r+1)>>1;
        for(;s<s0;raw++) {
            u16 w=*s++; if(w==*raw && !text_all) continue;
            u16 c=raw-traw[r]; *raw=w; if(!(w&0x1ff) || blank(((banks&255)<<12)|(w&0x1ff))) w=0; else w|=0x8000;
            if(w==t[c]) continue;
            u16 q=c>>2; u8 n=tcount[u][q];
            if(t[c]) n--;
            if(w) n++;
            if(!w || !t[c]) tlist=1;
            t[c]=w; tcount[u][q]=n;
            if(tslot[u][q]) { if(!n) { tused[tslot[u][q]-1]=0; tslot[u][q]=0; } else tile_put(tslot[u][q]-1,((c&3)<<1)|((r+1)&1),w); }
        }
    }
    text_all=0;
}
static u8 twas[NT]; /* where each place was used last, + 1 */
static u16 tsat[NT][4]; static u16 ntsat;       /* the units as console sprites, remade only when their shapes change */
static void text_sprites(void) {
    if(tlist) {
        u16 nt=sprunits==SPRUNITS?TEXT2:NT; tlist=0; ntsat=0; u16 want=0; if(strip) { hud_new=1; u32 *h=(u32 *)hud; for(u16 i=0;i<60;i++) *h++=0; }
        for(u16 u=0;u<15;u++) for(u16 c=0;c<10;c++) if(tcount[u][c]) {
            want++; if(!tslot[u][c]) { u16 k=u*10+c+1,i; for(i=0;i<nt;i++) if(!tused[i] && twas[i]==k) break; if(i==nt) for(i=0;i<nt;i++) if(!tused[i] && !twas[i]) break; if(i==nt) for(i=0;i<nt;i++) if(!tused[i]) break; if(i==nt) { tlist=1; continue; } tused[i]=1; twas[i]=k; tslot[u][c]=i+1; unit_fill(u,c); }
            if(strip && u>=13) { u16 at=0x8000|((u16)line[0]<<13)|tplace(tslot[u][c]-1); for(u16 y=0;y<2;y++) { u16 r=u*2-1+y-STRIP; if(r<3) for(u16 x=0;x<4;x++) if(tcell[r+STRIP][c*4+x]) hud[r][c*4+x]=at+((x<<1)|y); } continue; }
            /* only as wide as it must be: the console draws 320 dots of sprites on a line */
            u16 x0=4,x1=0; for(u16 y=0;y<2;y++) { s16 r=u*2-1+y; if(r<0 || r>27) continue; const u16 *t=&tcell[r][c*4]; for(u16 x=0;x<4;x++) if(t[x]) { if(x<x0) x0=x; if(x>=x1) x1=x+1; } }
            if(x1<=x0) continue;
            u16 *s=tsat[ntsat++]; if(want>stat_units) stat_units=want; s[0]=128-8+(u<<4); s[1]=0x0100|((x1-x0-1)<<10); s[2]=0x8000|((u16)line[0]<<13)|(tplace(tslot[u][c]-1)+(x0<<1)); s[3]=128+(c<<5)+(x0<<3);
        }
    }
    const u32 *t=(const u32 *)tsat; u32 *s=(u32 *)sat[nsat]; u16 n=nsat;
    for(u16 i=ntsat;i && n<80;i--) { *s++=*t++|(u16)++n; *s++=*t++; }
    nsat=n;
}

/* ---- the arcade's objects */
struct ent { u16 g,next,tile; u8 pal,used,done,units; u16 unit; };     /* art held in video memory. done: 1 complete, 2 complete in colours that have changed since */
#define NE 63
#define EP(v) ((struct ent *)(0xffff0000UL|(v)))
#define GP(v) ((const struct gfx *)((const u8 *)TB->gfx+(v)))   /* graphics are named by the offset of their record. The first stands for none */
struct ent ent[NE+1]; static u16 owner[SPRUNITS]; COLD u16 head[1600]; static u16 entdone[NE+1]; u8 now;
struct ob { u16 o,g; s16 x,y,ax,ay; u8 pal,flip,hi,wait; u16 e; };     /* one object in sight. ax, ay: where the object itself is */
#define NOB 100
struct ob obs[NOB]; u16 nobs;
struct old { u16 g; s16 dx,dy; u8 pal,flip; u32 kind,pad[2]; };        /* what each object showed last, for when its new art has to wait */
struct old last[100];
/* crt.S. known: finds each object's art and says whether any has to be fetched. emit: writes the console sprites and notes what was shown */
u32 known(void); void emit(u32 top); u8 *gfxbase;

static void kill(struct ent *p) {
    u16 e=(u16)(u32)p,*q=&head[p->g>>4]; while(*q && *q!=e) q=&EP(*q)->next;
    if(*q) *q=p->next;
    for(u16 i=0;i<p->units;i++) owner[p->unit+i]=0;
    p->units=0;
}
static void forget_sprites(void) { for(u16 e=1;e<=NE;e++) ent[e].units=0; for(u16 i=0;i<1600;i++) head[i]=0; for(u16 i=0;i<SPRUNITS;i++) owner[i]=0; for(u16 i=0;i<100;i++) last[i].g=0; }
static u16 find(u16 g,u8 pal) { u16 e=head[g>>4]; while(e && EP(e)->pal!=pal) e=EP(e)->next; return e; }
static u16 make(u16 g,u8 pal) {
    u16 need=(GP(g)->nt+7)>>3,i,run=0,left=sprunits+need,best=0xffff; static u16 at; struct ent *p;
    i=at; if(i>=sprunits) i=0;
    while(i && i<sprunits && owner[i] && owner[i]==owner[i-1]) i++;     /* begin at the edge of a held block */
    if(i==sprunits) i=0;
    for(;;) {           /* first run of places free or held by art nobody shows now */
        u16 o=owner[i],n=1;
        if(o) { n=EP(o)->units; if(EP(o)->used==now) run=0; else run+=n; } else run++;
        i+=n; if(run>=need) { best=i-run; break; }
        if(left<=n) break;
        left-=n; if(i>=sprunits) { i=0; run=0; }
    }
    if(best==0xffff) { stat_alloc++; return 0; }
    for(i=best;i<best+need;i++) if(owner[i]) kill(EP(owner[i]));
    { static struct ent *hint; u16 t=NE; p=hint; if(!p) p=ent+1; while(t && p->units) { t--; if(++p>ent+NE) p=ent+1; } hint=p<ent+NE?p+1:ent+1; if(!t) p=ent+NE+1; }
    if(p>ent+NE) { for(p=ent+1;p<=ent+NE;p++) if(p->used!=now) break; if(p>ent+NE) return 0; kill(p); }
    at=best+need; u16 e=(u16)(u32)p;
    for(i=best;i<best+need;i++) owner[i]=e;
    p->g=g; p->pal=pal; p->unit=best; p->units=need; p->tile=SPR0+(best<<3); p->used=now; p->done=0; p->next=head[g>>4]; head[g>>4]=e; entdone[p-ent]=0;
    return e;
}
static u16 budget;
static u8 load(struct ent *p) {         /* copy as much as fits. 1 when the art is complete */
    if(p->done==1) return 1;
    const struct gfx *g=GP(p->g); u16 *dn=&entdone[p-ent],left=g->nt-*dn; if(left>budget) left=budget;
    if(left) {
        job(SPRW+((u32)g->src<<1)+((u32)*dn<<5),left<<4,(p->tile+*dn)<<5,(g->bank<<6)|p->pal); jsrc=0;
        *dn+=left; budget-=left; budget=budget>4?budget-4:0;
    }
    if(*dn==g->nt) { p->done=1; return 1; }
    return p->done;
}
static struct old *oldof(const struct ob *o) { u16 i=(u16)(o->o-0xd000)>>2; return i<2000?(struct old *)((u8 *)last+i):0; }      /* an object is 80 bytes */
static void sprites(void) {
    u16 n=nobs; static u8 turn; u8 waiting; struct ob *o=obs;
    if(nrecol) for(struct ent *p=ent+1;p<=ent+NE;p++) if(p->units && recol[128+p->pal]) { if(p->done) p->done=2; entdone[p-ent]=0; }
    waiting=known();
    if(waiting && n) {
        budget=room_left(); turn++; u16 k=turn&63; while(k>=n) k-=n;
        /* new art that fits this frame replaces the old picture at once. Where it does not, the old one must stay */
        u16 est=budget,j=k; o=&obs[k];
        for(u16 i=n;i;i--,o++) {
            if(j++==n) { j=1; o=obs; }
            if(!o->wait || (o->e && EP(o->e)->done)) continue;
            u16 t=GP(o->g)->nt; if(o->e) t-=entdone[EP(o->e)-ent];
            if(t<=est) { est-=t; continue; }
            est=0; struct old *q=oldof(o); if(q && q->g && q->kind==*(u32 *)(0xffff0000UL|(o->o+2))) { u16 e=find(q->g,q->pal); if(e) EP(e)->used=now; }
        }
        o=&obs[k];
        for(u16 i=n;i;i--,o++) {
            if(k++==n) { k=1; o=obs; }
            if(!o->wait) continue;
            if(!o->e) { o->e=find(o->g,o->pal); if(o->e) EP(o->e)->used=now; else if(njobs<NJOBS-1) o->e=make(o->g,o->pal); }
            if(o->e && load(EP(o->e))) { o->wait=0; continue; }
            stat_defer++; struct old *q=oldof(o); o->e=0;
            if(q && q->g && q->kind==*(u32 *)(0xffff0000UL|(o->o+2))) { u16 e=find(q->g,q->pal); if(e && EP(e)->done) { EP(e)->used=now; o->e=e; o->g=q->g; o->x=o->ax+q->dx; o->y=o->ay+q->dy; o->pal=q->pal; o->flip=q->flip; } }
        }
    }
}
static u8 screen_was,paused;
static void new_fit(void) {
    fit_now=fit_want; blend_now=blend; const struct fit *f=fit=&TB->fits[fit_now+(blend_now?0:TB->nfit)]; u16 i;
    for(i=0;i<192;i++) line[i]=f->line[i];
    for(i=0;i<64;i++) { sline[i]=(u16)line[128+i]<<13; cram[i]=f->cram[i]; }
    for(i=0;i<2048;i++) { cur[i]=f->ref[i]; put_lut(i,f->lut[i]); }
    for(i=0;i<128;i++) livemask[i]=0;
    for(const u16 *p=f->live;*p!=0xffff;p+=2) livemask[p[0]>>4]|=1<<(p[0]&15);
    live_hide=0; pal_all=1; newkeys=1; valid=0; text_all=1; forget_sprites();
    for(u16 u=0;u<15;u++) for(u16 c=0;c<10;c++) tslot[u][c]=0;
    for(i=0;i<NT;i++) { tused[i]=0; for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
    cq_in=cq_out;
}
static void build2(void) {
    u8 on=OUTPUT&0x20; now++; nsat=0; njobs=0; jobtiles=0; jsrc=0;
    if(!on) { screen_was=0; valid=0; return; }
    u8 less=MODE==4 || MODE==0xc || MODE==0x30 || G8(0xc420),su=less?SPRLESS:SPRUNITS;      /* pages of text */
    if(!fit || fit_want!=fit_now || blend!=blend_now || su!=sprunits) { sprunits=su; new_fit(); }
    if(!screen_was) { screen_was=1; valid=0; text_all=1; }
    { u16 b=F_BANKS; if(b!=banks) { banks=b; newkeys=1; valid=0; text_all=1; } }
    { u8 ff=fit_now==9 || fit_now==11; if(ff!=fg_front) { fg_front=ff; valid=0; } }     /* in stages 4.1 and 4.3 some characters go behind the front layer */
    MARK(3); palettes(); if(nrecol) for(u16 i=0;i<8;i++) if(recol[i]) text_recol=1;
    MARK(0x83); MARK(4); background(); text(); text_sprites(); MARK(0x84);
    MARK(5); background_done(); recolour(); MARK(0x85); MARK(6); sprites(); MARK(0x86);
    if(nrecol) for(u16 i=0;i<192;i++) recol[i]=0;
    MARK(7); emit(strip==1?4:fg_front?2:3); if(strip==2) for(u16 *s=sat[0],i=nsat;i;i--,s+=4) if((s16)s[0]>128+STRIP*8-32 && s[0]+(((s[1]>>8)&3)<<3)>=128+STRIP*8-7) s[2]&=0x7fff;      /* the score stays in front. Nothing of the stage is before the characters down there */
    MARK(0x87); COUNTS;
    if(nsat) sat[nsat-1][1]&=0xff00; else { sat[0][0]=0; sat[0][1]=0; sat[0][2]=0; sat[0][3]=0; }
}
static void build(void) { MARK(2); build2(); MARK(0x82); }
static void show(void) { MARK(10); ready=1; while(ready){} tick=0; MARK(0x8a); }
static void pause(void);
#ifdef JUMPS
/* a version for trying the bosses: begins just before one, and nobody runs out of energy, lives or time */
u8 jump; static u8 jumped;        /* 0 stage 1.1, 1 the ape, 2 the last boss */
static void jumps(void) {
    static u8 armed,beat; static u16 top[2]; u16 m=MODE;
    if(m==0) armed=0;
    if(m==0x20 && !armed && (PLAYERS&0x80) &&       /* as the first stage is about to be set up */
        !(G16(0xc45c)|G16(0xc45a))) { armed=1; jumped=0; top[0]=top[1]=0; if(jump) { G16(0xc45c)=jump==1?2:4; G16(0xc45a)=jump==1?1:2; } else jumped=1; }
    if(!armed) return;
    if(m==0x2c && !jumped) { jumped=1; G16(0xcd0c)=G16(0xcd2c)=jump==1?1400:1300; G16(0xcd0e)=G16(0xcd2e)=0;       /* the camera */
        if(jump==1) for(u16 o=0;o<4;o++) *(volatile u8 *)(0xffffd2d0UL+o*80)=0; }      /* and away with the police car, all four parts. In 5.3 the first of these is something the start needs */
    if(jump==2 && m==0x2c) for(u16 o=0;o<34;o++) {      /* the jump brings two things that a walk leaves behind. The arcade's own routine puts them away */
        volatile u32 *r=(volatile u32 *)(0xffffd552UL+o*80); if(*r==0x118a8) *r=0xc006;
    }
    if(++beat==50) { beat=0; G8(0xc460)=0x60; }
    for(u16 i=0;i<2;i++) {
        volatile u16 *lives=(volatile u16 *)(0xffffc80eUL+i*0x40),*energy=lives+1; if(*lives<9) *lives=3;
        if(*energy<0x8000 && *energy>top[i]) top[i]=*energy;
        if(top[i] && m==0x2c) *energy=top[i];
    }
}
#endif
/* the game has finished with a picture. Where drawing it takes too long the game does not wait: it goes on at once and its next
   picture goes by unseen, so that a busy moment costs pictures and not speed */
void wait(void) {
#ifdef JUMPS
    jumps();
#endif
    if(ready) stat_skip++; else { build(); if(start_new) pause(); ready=1; }
    MARK(10); while(!tick){}
    tick=tick>2?0:tick-1; G8(0xc454)=0; MARK(0x8a);
}
void setup(void) {
    static const u16 regs[]={0x8004,0x8134,0x8238,0x8334,0x8406,0x8578,0x8700,0x8abe,0x8b00,0x8c81,0x8d3d,0x8f02,0x9001,0x9100,0x9200};
    R16(0xa11100)=0x100;
    for(u16 i=0;i<15;i++) VREG=regs[i];
    CTRL=VRAMCMD(0); for(u16 i=0;i<16384;i++) DATAL=0;
    CTRL=0xc0000000; for(u16 i=0;i<32;i++) DATAL=0;
    CTRL=0x40000010; for(u16 i=0;i<20;i++) DATAL=0;
    R8(0xa10009)=0x40; R8(0xa1000b)=0x40;
#ifdef JUMPS
    jump=1;
#endif
    blend=blend_now=1; dip=0x02; R8(0x282001)=0xfd; R8(0x282003)=0x00;       /* switches as they left the factory, but free play */
    R8(0x281001)=0xff; R8(0x281003)=0xff; R8(0x281007)=0xff;
    for(u16 i=0;i<NJOBS;i++) { jobs[i].k93=0x93; jobs[i].k94=0x94; jobs[i].k95=0x95; jobs[i].k96=0x96; jobs[i].k97=0x97; }
    gfxbase=(u8 *)TB->gfx; sprunits=SPRUNITS; forget_sprites(); newkeys=1; text_all=1; banks=0xffff;
}

/* ---- the menus. The game's own letters and sounds */
#define SND_MOVE 0x56
#define SND_SET 0x57
void arcade(u32 routine,u32 d0,u32 a0,u32 a1);
static void beep(u8 n) { arcade(0xafb6,n,0,0); }
static void small(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; while(*t) *d++=0x8000|(pal<<9)|(u8)*t++; }

/* options, in place of the arcade's test menu: its own switches on the board of its SUPER COPS LIST */
struct option { const char *name; u8 shift,n; const char *v[4]; };     /* v: in the order the switches count */
static const struct option opts[]={
    {"DIFFICULTY",4,4,{"NORMAL ","EASY   ","HARD   ","HARDEST"}},
    {"LIVES",6,4,{"3","4","2","1"}},
    {"TIMER",3,2,{"NORMAL","HARD  "}},
#ifdef JUMPS
    {"START AT",10,3,{"STAGE 1  ","THE APE  ","LAST BOSS"}},
#else
    {"DEMO SOUND",1,2,{"OFF","ON "}},
#endif
    {"DITHERING",8,2,{"OFF","ON "}},
    {"EXIT",9,0,{0}},
};
#define NOPT 6
#define OROW(i) (10+2*(i)+((i)==NOPT-1?2:0))
static const u8 steps[2][4]={{1,0,2,3},{3,2,0,1}};      /* the order to go through difficulty and lives in */
static u16 opt_value(u16 i) { const struct option *o=&opts[i];
#ifdef JUMPS
    if(o->shift==10) return jump;
#endif
    return o->shift==8?blend:(dip>>o->shift)&(o->n-1); }
static void opt_draw(u16 i,u8 on) { small(OROW(i),7,on?2:6,opts[i].name); if(opts[i].n) small(OROW(i),25,on?2:6,opts[i].v[opt_value(i)]); }
static void opt_change(u16 i,s16 d) {
    const struct option *o=&opts[i]; u16 v=opt_value(i);
    if(o->shift==8) { blend^=1; return; }
#ifdef JUMPS
    if(o->shift==10) { jump=d>0?(jump==2?0:jump+1):jump?jump-1:2; return; }
#endif
    if(o->n==2) v^=1; else { const u8 *s=steps[i]; u16 k=0; while(s[k]!=v) k++; v=s[(k+d)&3]; }
    dip=(dip&~((o->n-1)<<o->shift))|(v<<o->shift);
}
static void bar(u16 row,u16 a,u16 b) {  /* one of the board's white bars. a is odd for the left one, even for the right one */
    volatile u16 *t=TILERAM+row*64+24; u8 last=row>=20;
    t[a]=0x1e90; for(u16 c=a+1;c<b;c++) t[c]=0x1e91; t[b]=0x1e93; t+=64;
    u16 e=last?9:0; for(u16 c=a+1;c<b;c++) t[c]=(c&1?0x1e96:0x1e97)+e;
    t[b]=0x1e9a+e; if(a&1) { t[a]=0x1e94+e; t[a+1]=0x1e95+e; } else { t[a]=0x1e9b+e; t[a+1]=0x1e9c+e; }
}
static void board(void) {
    static const u8 word[4][14]={{0xb0,0xb1,0x0e,0x0f,0x12,0x13,0xf0,0xf1,0xb0,0xb1,0xfa,0xfb,0x10,0x11},{0xc0,0xc1,0xea,0,0x38,0x39,0,1,0xc0,0xc1,0x0a,0x0b,0xc6,0xc7},     /* OPTIONS, in letters the arcade carries but never shows */
        {0,0,1,1,1,1,0,0,0,0,0,0,1,1},{0,0,0,0,1,1,1,1,0,0,1,1,0,0}};
    for(u16 r=2;r<26;r++) {
        volatile u16 *t=TILERAM+r*64+24; u16 odd=r&1; t[1]=0x1e00; t[2]=0x1e01;
        for(u16 c=3;c<37;c++) t[c]=r==2?(c==3?0x1e02:c&1?0x1e04:0x1e03):r==25?(c==3?0x1ea6:c&1?0x1ea8:0x1ea7):odd?(c==3?0x1e05:c&1?0x1e07:0x1e06):(c==3?0x1e0e:c&1?0x1e10:0x1e0f);
        t[37]=r==2?0x1ea9:r==25?0x1eb4:odd?0x1eab:0x1eac; t[38]=0x1eaa; t[39]=0x1e00;
    }
    for(u16 i=0;i<NOPT;i++) { bar(OROW(i),5,21); if(opts[i].n) bar(OROW(i),22,35); }
    for(u16 y=0;y<2;y++) for(u16 x=0;x<14;x++) { u16 c=word[y][x]|word[y+2][x]<<8; if(c) TEXTRAM[(5+y)*64+24+13+x]=0x8c00|c; }
}
void options(void) {
    u16 at=0;
    G8(0xc420)=1; OUTPUT&=~0x20; ready=0; paused=0; fit=0; nobs=0;     /* whatever the interrupt broke off begins again */
    __asm__ volatile("move.w #0x2000,%sr");
    beep(0); arcade(0x24f06,0,0,0); arcade(0x24f06,0xffff,0,0); arcade(0x77c,38,0,0);
    R8(0x220001)=0; R8(0x220003)=5;
    G16(0xcd00)=G16(0xcd02)=0xc0-192; G16(0xcd04)=G16(0xcd06)=0; G16(0xcd08)=0; G16(0xcd0a)=0x1111; TEXTRAM[0x7d8]=0;
    build(); show(); build(); show();
    board(); for(u16 i=0;i<NOPT;i++) opt_draw(i,i==at);
    OUTPUT|=0x20; pad_new=start_new=0;
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; u16 was=at;
        if(start_new || (at==NOPT-1 && (p&7))) break;
        if(p&0x20) at=at?at-1:NOPT-1; else if(p&0x10) at=at==NOPT-1?0:at+1;
        if(at!=was) { opt_draw(was,0); opt_draw(at,1); beep(SND_MOVE); }
        else if(at<NOPT-1 && (p&0xc7)) { opt_change(at,p&0x80?-1:1); opt_draw(at,1); beep(SND_SET); }
    }
    beep(SND_SET); for(u16 i=0;i<20;i++) { build(); show(); }
    OUTPUT&=~0x20; build(); show(); start_new=0;
    R8(0x282001)=~dip; beep(0); build(); show(); build(); show();
}

/* pause: the game waits inside its own frame, so all its clocks stand still */
#define P_ROW 9
#define P_ROWS 5
static void pause_draw(u16 at) {
    small(P_ROW,17,7,"PAUSE"); small(P_ROW+2,17,at==0?6:7,"RESUME");
    small(P_ROW+4,13,at==1?6:7,"DITHERING"); small(P_ROW+4,23,at==1?6:7,blend?"ON ":"OFF");
}
static void pause(void) {
    u8 st=start_new; start_new=0; u16 at=0; COLD static u16 save[P_ROWS][40]; volatile u16 *t=TEXTRAM+P_ROW*64+24;
    /* only for someone who is playing: anyone else's Start is the arcade's, to join in */
    if(MODE!=0x2c || !(OUTPUT&0x20) || !(PLAYERS&0x80)) return;
    if(!((st&1) && (PLAYERS&4)) && !((st&2) && (PLAYERS&8))) return;
    u32 clock=*(u32 *)0xffffc422UL;
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) { save[r][c]=t[r*64+c]; t[r*64+c]=0; }
    pad_new=0; paused=1; beep(SND_SET); pause_draw(at);
    for(;;) {
        show();         /* what was built before building again */
        u8 p=pad_new; pad_new=0;
        if(start_new || (at==0 && (p&7))) break;
        if(p&0x30) { at^=1; beep(SND_MOVE); }
        else if(at==1 && (p&0xc7)) { blend^=1; beep(SND_SET); }
        pause_draw(at); build();
    }
    paused=0; beep(SND_SET);
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) t[r*64+c]=save[r][c];
    build(); show(); *(u32 *)0xffffc422UL=clock; build();
    start_new=0; G8(0xc416)=G8(0xc41a)=G8(0xc41e)=0;       /* what closed the menu is no move in the game */
}
