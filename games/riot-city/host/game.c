/* SPDX-License-Identifier: GPL-3.0-or-later
   Riot City on the Mega Drive: the arcade program runs on the console's 68000, and this draws its picture with the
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
#define F_TEXTDIRTY ((volatile u16 *)0x3e0080)  /* rows of text really changed since last read, 2 words */
/* The FPGA keeps the background: it walks the 41x29 cells in view of both layers, looks each one's code up in the place table
   and reports what is missing, what is in use, and which rows and edge columns differ from what the console was last sent. */
#define F_SCAN R16(0x3e0020)    /* write: 1 start, 2 front layer is the text page, 4 front layer always in front, 8 clear the place table. read: busy */
#define F_FIRST R16(0x3e0022)   /* the map word a block copy will start with, so that it is ready in time */
#define F_PAGES(l) R16(0x3e0024+2*(l))
#define F_POS(l) R16(0x3e0028+2*(l))    /* first row in view <<8 | first column */
#define F_MISSES R16(0x3e002c)  /* codes without a place, listed at MISSING */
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
#define PLANE_A 0xe000
#define PLANE_B 0xc000
#define SATV 0xf000
#define HSCR 0xf400
#define WINDOW 0xd000     /* the arcade frames its picture stories. The window layer does it here. Its table leaves gaps, which hold background tiles */
#define BLACKT 0x86f0       /* 16 tiles of solid black, in front */
#define SPR0 800
#define SPRUNITS 84             /* of 8 tiles */
/* tables made by tools/build.py */
struct gfx { u16 w,h,nt,np; const struct piece *p; u16 bank,src; };
struct piece { s16 y; u16 size,ofs; s16 x; };           /* np of these for each of the four ways round */
struct part { s16 y,yf,x,xf; u16 g,attr; };             /* g: offset of the graphic's record */
struct frame { u16 n; struct part p[1]; };
struct fit { u16 hash,scene,cram[64]; u8 line[192],xline[8],lut[2048],xlut[80]; };
#define TB ((const u32 *)0xc0000)
#define GFX ((const struct gfx *)0xc0d80)
#define BLANK ((const u8 *)TB[2])
#define FITS ((const struct fit *)TB[3])
#define NFIT TB[4]
#define FITS1 ((const struct fit *)TB[6])        /* the same number again, for the picture without blended colours */

#define COLD __attribute__((section(".cold")))      /* the 32 KB the 68000 cannot reach with a short address */
#define AS16 __attribute__((always_inline)) static inline

#include "places.h"

/* ---- work for the next picture, handed to the interrupt */
#define NT 32                   /* text units */
struct dma { u32 src; u16 words,dst,art; };
COLD static struct dma jobs[900]; static u16 njobs;
u16 sat[80][4]; u16 nsat; 
static u32 rowdirty[2];
static s16 hs[2],vs[2];
volatile u16 frame_low; static u8 ftop; static u16 win_on;     /* frame_low: the line interrupt's word for the window. ftop: the first row of the picture inside a frame */
static u8 bigjob,on_next,shown; static u8 cram_new,textmode,framed,win_new; s16 xoff;   /* framed: a picture with a border of text cells. xoff: see view() */
static u16 cram[64];
struct cellup { u16 dst,code; };        /* code 0xffff: clear */
#define ROOM 32                 /* text tiles sent in one vertical blanking */
static struct cellup cellq[512]; static volatile u16 cq_in,cq_out;
u16 stat_late,stat_alloc,stat_defer,stat_big,stat_frames,stat_bgfail;
#ifdef TIMED
#define MARK(n) (R16(0x2f0000)=(n))
#define ALLOCLOG { u16 us=0; for(i=0;i<SPRUNITS;i++) if(owner[i] && EP(owner[i])->used==now) us++; R16(0x2f0008)=need; R16(0x2f000a)=us; R16(0x2f000c)=g; }
#define VLOG { u16 w=0,r=0; for(u16 i=0;i<njobs;i++) w+=jobs[i].words; for(u16 i=0;i<32;i++) r+=((rowdirty[0]>>i)&1)+((rowdirty[1]>>i)&1); if(!(G8(0xece0)&0x80)) { R16(0x2f0020)=w>>4; R16(0x2f0022)=njobs; R16(0x2f0024)=r+maps*100; R16(0x2f0026)=edges; } }
#define COUNTS (R16(0x2f0002)=nobs,R16(0x2f0004)=nvis,R16(0x2f0006)=nsat)
static u16 owed;
static void stall(u16 bytes,u8 off) {   /* the emulator copies in no time at all, so wait as long as a console would */
    u16 y=R8(0xc00008);
    for(;;) { u16 rate=(off || y>=224)?200:16; if(owed+bytes<rate) { owed+=bytes; return; } bytes-=rate-owed; owed=0; u16 z; while((z=R8(0xc00008))==y){} y=z; }
}
#else
#define stall(b,o)
#define MARK(n)
#define COUNTS
#define VLOG
#define ALLOCLOG
#endif
static const struct fit *fit; static u8 line[192];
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
    /* the arcade never looks at its third button. Between games it opens the options */
    u8 menu=G8(0xecea)!=1 && (G8(0xece1)&4) && (k&1);
    R8(0x281003)=~out[0]; R8(0x281007)=~out[1];
    R8(0x281001)=~((start_t&1?0x10:0)|(start_t&2?0x20:0)|(menu?4:0));
}
/* called at the start of vertical blanking */
static void picture2(void);
void picture(void) { VLOG; MARK(1); picture2(); MARK(0x81); }
static void picture2(void) {
    pads();
    VREG=0x8f02;
    if(win_on) VREG=win_on;         /* the rows above the picture now. The line interrupt then asks for those below it */
    if(G8(0xece0)&0x80) { stat_late++; return; }        /* the game is still working on the next picture */
    G8(0xece0)|=0x80; stat_frames++;
    u8 want=(G8(0xedac)&0x20)!=0,off=!want || bigjob || !shown;
    if(bigjob || !want) { VREG=0x8134; shown=0; }
    { u32 a=(u32)sat>>1; u16 n=nsat*4; if(!n) { n=4; }
      CTRL=((0x9300UL|(n&255))<<16)|0x9400|(n>>8); CTRL=((0x9500UL|(a&255))<<16)|0x9600|((a>>8)&255); VREG=0x9700|((a>>16)&127); CTRL=VRAMCMD(SATV)|0x80; stall(n*2,off); }
    CTRL=VRAMCMD(HSCR); DATA=hs[0]; DATA=hs[1]; CTRL=0x40000010; DATA=vs[0]; DATA=vs[1];
    if(cram_new) { cram_new=0; CTRL=0xc0000000; const u32 *c=(const u32 *)cram; for(u16 i=0;i<32;i++) DATAL=*c++; }
    const struct dma *j=jobs;
    for(u16 n=njobs;n;n--,j++) { u16 d=j->dst; if(j->art!=0xffff) F_ART=j->art; dma_go(j->src,j->words,VRAMCMD(d)); stall(j->words*2,off); }
    njobs=0;
    if(win_new) {       /* the window's table: black everywhere it shows */
        win_new=0;
        for(u16 r=0;r<28;r++) { u8 all=framed && (r<ftop || r>=ftop+19); u16 c=all?0:framed?34:40; CTRL=VRAMCMD(WINDOW+(r<<7)+(c<<1)); for(;c<40;c++) DATA=BLACKT; }
        if(framed) { CTRL=0x80349191; VREG=0x8a64; win_on=0x9200|ftop; frame_low=0x9280|(ftop+19); } else { CTRL=0x80049100; win_on=frame_low=0x9200; }
        VREG=win_on;
    }
    if(maps) {
        if(maps==2) { maps=1; map_go(0,2048,VRAMCMD(PLANE_A)); stall(4096,off); map_go(0x800,2048,VRAMCMD(PLANE_B)); stall(4096,off); }
        else for(u16 l=0;l<2;l++) {
            u32 m=rowdirty[l]; u16 e=edges>>(l*2);
            for(u16 k=1;k<3;k<<=1) if(e&k) {
                u16 c=(colx[l]+(k==2?40:0))&63; const volatile u16 *s=(const volatile u16 *)(MAPW+((u32)l<<12)+(c<<1)); u16 d=(l?PLANE_B:PLANE_A)+(c<<1);
                VREG=0x8f80; CTRL=VRAMCMD(d); for(u16 i=0;i<8;i++) { DATA=s[0]; DATA=s[64]; DATA=s[128]; DATA=s[192]; s+=256; } VREG=0x8f02;
            }
            for(u16 r=0;m;) {
                if(!(m&1)) { r++; m>>=1; continue; }
                u16 n=0,r0=r; while(m&1) { n++; r++; m>>=1; }
                u16 d=(l?PLANE_B:PLANE_A)+(r0<<7); map_go((l<<11)|(r0<<6),n<<6,VRAMCMD(d)); stall(n<<7,off);
            }
        }
        maps=0;
    }
    u16 room=off?512:ROOM;
    while(cq_out!=cq_in && room--) {
        struct cellup *c=&cellq[cq_out]; u16 d=c->dst; CTRL=VRAMCMD(d&~1);
        if(d&1) DATA=c->code;       /* a word of the window's table */
        else if(c->code==0xffff) for(u16 k=0;k<8;k++) DATAL=0;
        else { const volatile u32 *s=(const volatile u32 *)(TEXTW+((u32)c->code<<5)); DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s; }
        cq_out=(cq_out+1)&511;
    }
    if(!bigjob && want && !shown) { shown=1; if(R8(0xc00008)>=224 || R8(0xc00008)<4) VREG=0x8174; else on_next=1; }
    else if(on_next) { on_next=0; VREG=0x8174; }
    if(!want) on_next=0;
    bigjob=0;
    /* colour changes that the arcade program queued for its own interrupt */
    if(G16(0xee4c)) {
        G16(0xee4c)--; u16 i=G16(0xee4a); u16 n=G16(0xee08+i)+1; const u16 *s=*(const u16 **)(0xffffee08UL+i+2); volatile u16 *d=*(volatile u16 **)(0xffffee08UL+i+6);
        G16(0xee4a)=(i+16)&48; while(n--) *d++=*s++;
    }
    { u16 n=G16(0xee4e); if(n) { G16(0xee4e)=0; const u16 *s=(const u16 *)0xffffee50UL; while(n--) { volatile u16 *d=*(volatile u16 **)s; *d=s[2]; s+=3; } } }
    if(G16(0xefd0)) { G16(0xefd0)=0; u16 c=G16(0xefd2); volatile u16 *d=PALRAM; for(u16 i=0;i<128;i++,d+=8) *d=c; }
}

/* ---- background tiles: a cell shows one of 800 places in video memory, shared between equal cells.
   The place table, SLOTOF[key]: 0 not in video memory, negative nothing to draw, otherwise place and palette.
   key: code, + 0x2000 back layer, + 0x4000 text page */
static u16 slkey[BGN];          /* what each place holds, 0xffff nothing */
static u8 valid,scanning; static u16 bank0,bank1; static u8 fg_front,newkeys;

static u16 free_place(void) {   /* the next place nothing in view shows. The FPGA knows which */
    static u16 at; u16 s=at,m=framed?BGF:BGN,n=m;
    do { if(++s>=m) s=0; u16 t=btile[s]&1023; if(!(F_USED[t>>4]>>(t&15)&1)) { at=s; return s; } } while(--n);
    return 0xffff;
}
static void miss(u16 key) {
    u16 code=key&0x1fff,l=key>>13,s,v; u32 src;
    if(l==2) {
        u16 real=bank0|(code&0x1ff);
        if(!(code&0x1ff) || code==0x201 || (BLANK[real>>3]&(0x80>>(real&7)))) { SLOTOF[key]=0x8000; return; }
        v=(u16)line[code>>9]<<13; src=TEXTW;
    } else {
        if(l==0) { u16 real=(code&0x1000?bank1:bank0)|(code&0xfff); if(BLANK[real>>3]&(0x80>>(real&7))) { SLOTOF[key]=0x8000; return; } }
        v=(u16)line[(code>>6)&127]<<13; src=l?TILEW+0x40000UL:TILEW;
    }
    if(njobs>=880 || (s=free_place())==0xffff) { stat_bgfail++; SLOTOF[key]=0; return; }
    if(slkey[s]!=0xffff) SLOTOF[slkey[s]]=0;
    slkey[s]=key; s=btile[s]; SLOTOF[key]=v|s;
    src+=(u32)code<<5; u16 dst=s<<5;
    struct dma *j=&jobs[njobs];
    if(njobs && j[-1].art==0xffff && j[-1].src+((u32)j[-1].words<<1)==src && (u16)(j[-1].dst+(j[-1].words<<1))==dst && (src&0x1ffff)) j[-1].words+=16;
    else { j->src=src; j->words=16; j->dst=dst; j->art=0xffff; njobs++; }
}
/* The arcade covers 16 dots at each side. Here they show. Where a room ends there is nothing fit to show in them:
   there the picture moves over, up to 16 dots, so that it ends where the arcade's does. Positions are those of the
   arcade's camera in its map, whose pages are 512 dots wide. Different rooms meet where pages do */
static u8 view_new,in_room; static s16 view_now;
static s16 view_want(s16 x,s16 left) {
    s16 r=192-(s16)G16(0xede8),a=0,b=0; u8 m=G8(0xedec),sc=G8(0xeceb); if(sc==14) return 0;       /* the lift stands in the dark anyway */
    if(m&1) left=192-(s16)G16(0xedea);
    if(x>=left && x-left<16 && (m==3 || ((left+16)&511)<16)) a=16-(x-left);
    if(r>=x && r-x<16 && (m==3 || ((-(r+304))&511)<16)) b=16-(r-x);
    return a-b;
}
static u8 near(s16 d) { return d<32 && d>-32; }
static void view(void) {
    static s16 left,was; s16 cam=G16(0xedcc),x=192-cam,w=0,d=x-was; const u8 *h=(*(const u8 *const *const *)0x28034)[G8(0xeceb)];
    was=x; in_room=0;
    if(framed) { view_new=1; view_now=xoff=0; return; }
    if(d>16 || d<-16) view_new=1;
    if(view_new || x<left) left=x;
    /* in a room one of the layers follows the camera, apart from the shaking after a heavy blow */
    if(h[0]==G8(0xedaa) && h[1]==G8(0xedab) && (near(G16(0xedc2)-cam) || near(G16(0xedc6)-cam))) { in_room=1; w=view_want(x,left); }
    if(view_new) { view_new=0; view_now=w; }
    else if(w!=view_now) { u8 out=(w<0?-w:w)>(view_now<0?-view_now:view_now); s16 k=w-view_now,m=out?2:1; view_now+=k>m?m:k<-m?-m:k; }
    xoff=view_now;
}
static void background(void) {
    u16 x[2],y[2],p0=G16(0xedb6); u8 how=1;
    x[0]=(0xc0-G16(0xedc2))&0x3ff; x[1]=(0xc0-G16(0xedc6))&0x3ff; y[0]=G16(0xedba)&0x1ff; y[1]=G16(0xedbe)&0x1ff;
    view(); x[0]=(x[0]+xoff)&0x3ff; x[1]=(x[1]+xoff)&0x3ff;
    if(textmode) { x[0]=y[0]=p0=0; how|=2; }
    if(fg_front) how|=4;
    if(newkeys) { newkeys=0; how|=8; for(u16 i=0;i<BGN;i++) slkey[i]=0xffff; }
    F_PAGES(0)=p0; F_PAGES(1)=G16(0xedb8);
    for(u16 l=0;l<2;l++) { colx[l]=x[l]>>3; rowy[l]=y[l]>>3; F_POS(l)=(rowy[l]<<8)|colx[l]; hs[l]=-(s16)x[l]; vs[l]=y[l]&255; }
    F_SCAN=how; scanning=1;
}
static void background_done(void) {     /* the scan ran while the text and the objects were looked at */
    while(F_SCAN&1){}
    u16 n=F_MISSES; const volatile u16 *k=MISSING;
    if(n>300 || !valid) { bigjob=1; stat_big++; maps=2; valid=1; } else maps=1;
    while(n--) miss(*k++);
    rowdirty[0]=F_ROWS(0); rowdirty[1]=F_ROWS(1); edges=F_EDGES;
}

/* ---- text: small sprites of 4x2 cells over everything, or the front layer when there is a page full */
COLD static u16 tcell[28][40],traw[28][40]; static u8 tcount[15][10],tslot[15][10]; static u8 tused[NT]; static u16 tunits;
static const u16 tplace[NT]={0x5c0,0x5c8,0x5d0,0x5d8,0x5e0,0x5e8,0x5f0,0x5f8,0x280,0x288,0x290,0x298,0x2a0,0x2a8,0x2b0,0x2b8,0x2c0,0x2c8,0x2d0,0x2d8,0x2e0,0x2e8,0x2f0,0x2f8,0x7c0,0x7c8,0x7d0,0x7d8,0x7e0,0x7e8,0x7f0,0x7f8};
static inline __attribute__((always_inline)) void cellput(u16 dst,u16 code) { cellq[cq_in].dst=dst; cellq[cq_in].code=code; cq_in=(cq_in+1)&511; }
static u16 tvram[NT][8];        /* what each unit's 8 tiles hold, or will once the queue is done */
static inline __attribute__((always_inline)) void tile_put(u16 t,u16 k,u16 w) { if(tvram[t][k]==w) return; tvram[t][k]=w; cellput((tplace[t]+k)<<5,w?w&0xfff:0xffff); }
static __attribute__((noinline)) void unit_fill(u16 u,u16 c) {
    u16 t=tslot[u][c]-1;
    for(u16 x=0;x<4;x++) for(u16 y=0;y<2;y++) { s16 r=u*2-1+y; u16 w=(r<0||r>27)?0:tcell[r][c*4+x]; tile_put(t,(x<<1)|y,w); }
}
/* framed screens: the text around the picture goes to the window. Equal cells share a tile, held in the text units' places */
COLD static u16 fcode[256]; COLD static u8 fuse[256]; static u16 fblack;
static u16 ftile(u16 i) { return tplace[i>>3]+(i&7); }
static void wincell(u16 r,u16 c,u16 old,u16 w) {
    if(r>=ftop && r<ftop+19 && c<34) return;
    if(old && old!=fblack) for(u16 k=0,i=(old^(old>>9))&255;k<16;k++,i=(i+1)&255) if(fcode[i]==old) { if(fuse[i]) fuse[i]--; break; }
    u16 v=BLACKT;
    if(w && w!=fblack) {
        u16 i=(w^(w>>9))&255,k,e=0xffff;
        for(k=0;k<16;k++,i=(i+1)&255) { if(fcode[i]==w) break; if(e==0xffff && !fuse[i]) e=i; }
        if(k==16) { if(e==0xffff) return; i=e; fcode[i]=w; cellput(ftile(i)<<5,w&0xfff); }
        fuse[i]++; v=0x8000|((u16)line[0]<<13)|ftile(i);
    }
    cellput((WINDOW+(r<<7)+(c<<1))|1,v);
}
static u8 text_all,tlist; static u16 later[ROOM],nlater;        /* letters that joined a unit already in sight: queued after the new units, so that a word comes whole */
static void text(void) {
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; u32 m=((u32)b<<16)|a;
    if(text_all) m=0xfffffff;
    if(m&0xfffffff) for(u16 r=0;r<28;r++) if(m>>r&1) {
        const u16 *s=(const u16 *)TEXTRAM+(r<<6)+24,*s0=s+40; u16 *raw=traw[r],*t=tcell[r],u=(r+1)>>1;
        while(s<s0) {
            if(*s++==*raw++ && !text_all) continue;
            u16 w=s[-1],c=raw-traw[r]-1; raw[-1]=w; if(!(w&0x1ff) || ((w&0x7fff)==0x201 && (c<2 || c>=38))) w=0; else { u16 real=bank0|(w&0x1ff); if(BLANK[real>>3]&(0x80>>(real&7))) w=0; else w|=0x8000; }
            if(w==t[c]) continue;
            u16 q=c>>2; u8 n=tcount[u][q];
            if(t[c]) n--;
            if(w) n++;
            if(framed) wincell(r,c,t[c],w);
            u8 grew=!t[c]; t[c]=w;
            if(!tcount[u][q]) tunits++;
            if(!n) tunits--;
            if(!n || !tcount[u][q]) tlist=1;
            tcount[u][q]=n;
            if(tslot[u][q]) { if(!n) { tused[tslot[u][q]-1]=0; tslot[u][q]=0; } else if(grew && nlater<ROOM) later[nlater++]=(r<<6)|c; else tile_put(tslot[u][q]-1,((c&3)<<1)|((r+1)&1),w); }
        }
    }
    u8 fr=tunits>NT && tcount[1][4]==8 && tcount[6][1]==4 && !tcount[6][4] && !tcount[4][2] && !tcount[11][4],mode=tunits>NT && !fr;
    if(fr!=framed || (fr && text_all)) {
        framed=fr; ftop=tcell[4][20]?5:4; win_new=1; valid=0; newkeys=1; view_new=1;
        cq_in=cq_out;        /* what is still queued was for the old layout */
        if(fr) { fblack=tcell[0][1]; for(u16 i=0;i<256;i++) { fcode[i]=0; fuse[i]=0; } for(u16 r=0;r<28;r++) for(u16 c=0;c<40;c++) if(tcell[r][c]!=fblack) wincell(r,c,0,tcell[r][c]); }
        for(u16 i=0;i<NT;i++) for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe;
        if(textmode) mode=2;
    }
    if(mode!=textmode) { if(mode==2) mode=0; textmode=mode; if(mode || fr) { for(u16 i=0;i<NT;i++) tused[i]=0; for(u16 u=0;u<15;u++) for(u16 c=0;c<10;c++) tslot[u][c]=0; } }
    if(text_all) tlist=1;
    text_all=0;
}
static u8 twas[NT]; /* where each place was used last, + 1 */
static u16 tsat[NT][4],ntsat;       /* the units as console sprites, remade only when the set of units changes */
/* New text waits until all its tiles are certain to be there: what is still queued ahead of it must fit the next vertical blanking */
static u8 tfresh[NT] __attribute__((aligned(4))),twait; static u16 nfresh; static u16 tmark;
static u8 text_ready(void) { u16 all=(cq_in-cq_out)&511,after=(cq_in-tmark)&511; return (after>=all?0:all-after)+nlater<=ROOM || bigjob || !shown; }
static __attribute__((noinline)) void letters(void) { while(nlater) { u16 a=later[--nlater],r=a>>6,c=a&63,t=tslot[(r+1)>>1][c>>2]; if(t) tile_put(t-1,((c&3)<<1)|((r+1)&1),tcell[r][c]); } }
static __attribute__((noinline)) u8 unit_new(u16 u,u16 c) {      /* the place it had last, else one never used, else any */
    u16 k=u*10+c+1,i,never=NT,any=NT;
    for(i=0;i<NT;i++) if(!tused[i]) { if(twas[i]==k) break; if(any==NT) any=i; if(!twas[i] && never==NT) never=i; }
    if(i==NT) i=never;
    if(i==NT) i=any;
    if(i==NT) return 0;
    tused[i]=1; twas[i]=k; tslot[u][c]=i+1; unit_fill(u,c); tmark=cq_in; tfresh[i]=1; twait=1; return 1;
}
static void text_sprites(void) {
    if(textmode || framed) { nlater=0; return; }
    if(tlist) {
        /* nearly all units are empty: this loop decides what a change of text costs */
        u8 *n=tcount[0],*t=tslot[0]; u16 (*up)[4]=tsat,(*down)[4]=tsat+NT,y=128-8,attr=0x8000|((u16)line[0]<<13); tlist=0;
        for(u16 u=0;u<15;u++,y+=16) for(u16 c=0;c<10;c++,t++) if(*n++) {
            if(!*t && !unit_new(u,c)) { tlist=1; continue; }
            u16 k=*t-1,*q=tfresh[k]?*--down:*up++;       /* those that wait stand at the other end of the list */
            q[0]=y; q[1]=0x0d00; q[2]=attr|tplace[k]; q[3]=128+(c<<5);
        }
        ntsat=up-tsat; nfresh=tsat+NT-down;
    }
    if(twait && text_ready()) {
        twait=0; for(u32 *f=(u32 *)tfresh,*e=f+NT/4;f<e;) *f++=0;
        for(u16 i=NT-nfresh;i<NT;i++) { u32 *a=(u32 *)tsat[i],*b=(u32 *)tsat[ntsat++]; u32 x=a[0],y=a[1]; b[0]=x; b[1]=y; }
        nfresh=0;
    }
    if(nlater && !twait) letters();
    const u32 *t=(const u32 *)tsat; u32 *s=(u32 *)sat[nsat]; u16 n=nsat;
    for(u16 i=ntsat;i && n<80;i--) { *s++=*t++|(u16)++n; *s++=*t++; }
    nsat=n;
}

/* ---- the arcade's objects */
struct ent { u16 g,next,tile; u8 pal,used,done,units; u16 unit; };     /* art held in video memory. crt.S knows this layout */
#define NE 63
#define EP(v) ((struct ent *)(0xffff0000UL|(v)))
#define GP(v) ((const struct gfx *)((const u8 *)GFX+(v)))       /* graphics are named by the offset of their record */
struct ent ent[NE+1]; static u16 owner[SPRUNITS]; u16 head[860]; static u16 entdone[NE+1]; u8 now;
u16 sline[64];                  /* palette bits for each arcade sprite palette */
struct vis { u16 g,x,y,flags; u8 pal,flip; u16 e; };                    /* one graphic on screen */
struct vis vis[92],*visat;
struct obs { u16 first,n,o,id; u8 top,wait; } obs[66]; u16 nobs;
s16 scr[4]; u8 scrsel,waiting; u16 last[64];    /* last: the pose each object showed before, + 1 */
void place(const u16 *order,u16 n);     /* crt.S: fills vis and obs, keeps each object's in-sight flag. */
u16 pose(u16 o,u16 id);                 /* crt.S: one object, added at visat. 1 when any art is missing */
void emit(u16 top);                     /* crt.S: writes the console sprites */

static void kill(struct ent *p) {
    u16 e=(u16)(u32)p,*q=&head[p->g>>4]; while(*q && *q!=e) q=&EP(*q)->next;
    if(*q) *q=p->next;
    for(u16 i=0;i<p->units;i++) owner[p->unit+i]=0;
    p->units=0;
}
static void forget_sprites(void) { for(u16 e=1;e<=NE;e++) ent[e].units=0; for(u16 i=0;i<860;i++) head[i]=0; for(u16 i=0;i<SPRUNITS;i++) owner[i]=0; for(u16 i=0;i<64;i++) last[i]=0; }
static u16 find(u16 g,u8 pal) { u16 e=head[g>>4]; while(e && EP(e)->pal!=pal) e=EP(e)->next; return e; }
static u16 make(u16 g,u8 pal) {
    u16 need=(GP(g)->nt+7)>>3,i,run=0,left=SPRUNITS+need,best=0xffff; static u16 at; struct ent *p;
    i=at; if(i>=SPRUNITS) i=0;
    while(i && i<SPRUNITS && owner[i] && owner[i]==owner[i-1]) i++;     /* begin at the edge of a held block */
    if(i==SPRUNITS) i=0;
    for(;;) {           /* first run of places free or held by art nobody shows now */
        u16 o=owner[i],n=1;
        if(o) { n=EP(o)->units; if(EP(o)->used==now) run=0; else run+=n; } else run++;
        i+=n; if(run>=need) { best=i-run; break; }
        if(left<=n) break;
        left-=n; if(i>=SPRUNITS) { i=0; run=0; }
    }
    if(best==0xffff) { stat_alloc++; ALLOCLOG; return 0; }
    for(i=best;i<best+need;i++) if(owner[i]) kill(EP(owner[i]));
    for(p=ent+1;p<=ent+NE && p->units;p++){}
    if(p>ent+NE) { for(p=ent+1;p<=ent+NE;p++) if(p->used!=now) break; if(p>ent+NE) return 0; kill(p); }
    at=best+need; u16 e=(u16)(u32)p;
    for(i=best;i<best+need;i++) owner[i]=e;
    p->g=g; p->pal=pal; p->unit=best; p->units=need; p->tile=SPR0+(best<<3); p->used=now; p->done=0; p->next=head[g>>4]; head[g>>4]=e; entdone[p-ent]=0;
    return e;
}
static u16 budget;
static u8 load(struct ent *p) {         /* copy as much as fits. 1 when the art is complete */
    if(p->done) return 1;
    const struct gfx *g=GP(p->g); u16 *dn=&entdone[p-ent],left=g->nt-*dn; if(left>budget) left=budget;
    if(left) {
        struct dma *j=&jobs[njobs++]; j->src=SPRW+((u32)g->src<<1)+((u32)*dn<<5); j->words=left<<4; j->dst=(p->tile+*dn)<<5; j->art=(g->bank<<6)|p->pal;
        *dn+=left; budget-=left;
    }
    if(*dn==g->nt) { p->done=1; return 1; }
    return 0;
}
static u8 screen_was,paused;      /* paused: the menu goes in front of everything */
/* The console draws 320 dots of sprites on a line, in the order of its list. In the picture stories what stands apart
   from everything else goes first, so that what is lost is a part of something that others cover: tools/build.py puts such a part last */
static void apart_first(void) {
    struct obs t; s16 a[8],b[8]; u16 n=nobs; if(n<2 || n>8) return;
    for(u16 i=0;i<n;i++) {
        s16 l=999,r=-999; const struct vis *v=(const struct vis *)EP(obs[i].first);
        for(u16 q=obs[i].n;q;q--,v++) { s16 x=v->x; if(x<l) l=x; x+=GP(v->g)->w; if(x>r) r=x; }
        a[i]=l; b[i]=r;
    }
    for(u16 i=0;i<n-1;i++) if(a[n-1]<b[i] && a[i]<b[n-1]) return;
    t=obs[n-1]; for(u16 i=n-1;i;i--) obs[i]=obs[i-1];
    obs[0]=t;
}
static void masks(void) {       /* black sprites for the parts of a frame that neither the blank column nor the window can hide */
    u16 n=0;
    if(framed) for(u16 y=0;y<5;y++) for(u16 x=0;x<2;x++) { sat[n][0]=128+(ftop<<3)+(y<<5); sat[n][1]=(x?0x0300:0x0f00)|(n+1); sat[n][2]=BLACKT; sat[n][3]=136+(x?32:0); n++; }     /* from 8: the blank column hides what is left of that */
    nsat=n;
}
void new_palettes(void);
/* The arcade's list goes from the back to the front. The console draws the first sprite in front. */
static void build2(const u16 *order);
static void pause(const u16 *order);
void build(const u16 *order) { MARK(2); build2(order); MARK(0x82); if(start_new) pause(order); }
static void build2(const u16 *order) {
    u16 n=G16(0xced2); u16 on=G8(0xedac)&0x20;
    if(blend!=blend_now) { blend_now=blend; new_palettes(); }
    now++; nsat=0; njobs=0;
    if(!on) { screen_was=0; valid=0; view_new=1; }
    else {
        static u8 b0,b1; u8 x=G8(0xedaa),y=G8(0xedab); if((u8)~x!=b0||(u8)~y!=b1) { b0=~x; b1=~y; R8(0x220001)=x; R8(0x220003)=y; newkeys=1; valid=0; text_all=1; }
        bank0=(u16)x<<12; bank1=(u16)y<<12; u8 ff=(G8(0xced0)&0xc0)==0x40;     /* the characters go behind the front layer */ if(ff!=fg_front) { fg_front=ff; valid=0; }
        if(!screen_was) { screen_was=1; valid=0; text_all=1; }
        MARK(3); text(); MARK(0x83); background();
    }
    MARK(5);
    scr[0]=G16(0xedc2); scr[1]=G16(0xedba); scr[2]=G16(0xedc6); scr[3]=G16(0xedbe); scrsel=G8(0xced0);
    visat=vis; place(order,n);
    MARK(0x85); if(!on) { nobs=0; return; } MARK(4); background_done(); MARK(0x84); MARK(6);
    if(waiting) {
        u16 b=0; for(u16 i=0;i<njobs;i++) b+=jobs[i].words>>4;
        for(u16 l=0;l<2;l++) for(u32 m=rowdirty[l];m;m&=m-1) b+=4;
        budget=bigjob?1200:(b>150?40:190-b);
        static u8 turn; turn++; u16 k=turn&63; while(k>=nobs) k-=nobs;
        {   /* new art that fits this frame replaces the old pose at once. Where it does not, the old one must stay */
            struct obs *o=&obs[k]; u16 est=budget,j=k;
            for(u16 i=nobs;i;i--,o++) {
                if(j++==nobs) { j=1; o=obs; }
                if(!o->wait) continue;
                u16 t=0; const struct vis *v=(const struct vis *)EP(o->first); for(u16 q=o->n;q;q--,v++) if(!v->e || !EP(v->e)->done) t+=GP(v->g)->nt;
                if(t<=est) { est-=t; continue; }
                est=0; u16 q=last[o->o>>2]; if(q) { struct vis *s=visat; pose(o->o,q-1); visat=s; }
            }
        }
        struct obs *o=&obs[k];
        for(u16 i=nobs;i;i--,o++) {
            if(k++==nobs) { k=1; o=obs; }
            if(o->wait) {
                u8 w=0; struct vis *v=(struct vis *)EP(o->first);
                for(u16 q=o->n;q;q--,v++) {
                    if(!v->e) { v->e=find(v->g,v->pal); if(v->e) EP(v->e)->used=now; else if(njobs<890) v->e=make(v->g,v->pal); }
                    if(!v->e || !load(EP(v->e))) w=1;
                }
                o->wait=w;
                if(w) { stat_defer++; u16 q=last[o->o>>2]; if(q) { struct vis *f=visat; pose(o->o,q-1); if(visat>f) { o->first=(u16)(u32)f; o->n=visat-f; } } }
            }
        }
    }
    MARK(0x86); MARK(7);
    if(framed) apart_first();
    masks(); if(paused) text_sprites(); emit(1); MARK(8); if(!paused) text_sprites(); MARK(0x88); emit(0);
    /* The console's blank column hides the first 8 dots. These do so too where a line has dots to spare. Being last, they take none from the picture */
    if(framed) {        /* what lies wholly behind the frame costs dots for nothing */
        u16 m=10; for(u16 i=10;i<nsat;i++) {
            u16 x=sat[i][3],w=((sat[i][1]>>10)&3)*8+8; if(x+w<=128+48 || x>=128+272) continue;
            sat[m][0]=sat[i][0]; sat[m][1]=(sat[i][1]&0xff00)|(m+1); sat[m][2]=sat[i][2]; sat[m][3]=x; m++;
        }
        nsat=m;
    }
    if(framed) for(u16 y=0;y<5 && nsat<80;y++) { sat[nsat][0]=128+(ftop<<3)+(y<<5); sat[nsat][1]=0x0300|(nsat+1); sat[nsat][2]=BLACKT; sat[nsat][3]=128; nsat++; }
    u16 nvis=visat-vis;
    COUNTS; MARK(0x87); if(nsat) sat[nsat-1][1]&=0xff00; else { sat[0][0]=0; sat[0][1]=0; sat[0][2]=0; sat[0][3]=0; }
}

/* ---- palettes */
static void put_lut(u16 at,const u8 *s,u16 n) { u16 v=at<<4; while(n--) { u8 c=*s++; F_LUT=v|(c&15); F_LUT2=v|(c>>4); v+=16; } }
static u8 swapped[64];
static void setline(u16 i,u8 l) { line[128+i]=l; sline[i]=(u16)l<<13; }
void new_palettes(void) {
    volatile u16 *p=PALRAM; u16 h=0xffff; const struct fit *f=blend_now?FITS:FITS1,*b=0; u8 sc=G8(0xeceb); u16 best=0;
    for(u16 i=0;i<1024;i++) { u16 w=*p++; if(i>=856 && i<880) continue; h=(h<<1)|(h>>15); h^=w; }
    for(u16 i=0;i<NFIT;i++,f++) { u16 s=0; if(f->hash==h) s=f->scene==sc?4:f->scene==255?3:2; if(s>best || !b) { best=s; b=f; } }
    if(b==fit) return;
    fit=b; for(u16 i=0;i<128;i++) line[i]=b->line[i];
    for(u16 i=0;i<64;i++) setline(i,b->line[128+i]);
    for(u16 i=0;i<64;i++) cram[i]=b->cram[i];
    cram_new=1; put_lut(0,b->lut,2048);
    newkeys=1; valid=0; text_all=1; for(u16 u=0;u<15;u++) for(u16 c=0;c<10;c++) { tslot[u][c]=0; } for(u16 i=0;i<NT;i++) { tused[i]=0; for(u16 k=0;k<8;k++) tvram[i][k]=0xffff; } forget_sprites();
    for(u16 i=0;i<64;i++) if(swapped[i]) { u8 k=swapped[i]-1; swapped[i]=0; if(k<64) { setline(i,b->line[128+k]); put_lut(1024+i*16,b->lut+1024+k*16,16); } else { setline(i,b->xline[k-64]); put_lut(1024+i*16,b->xlut+(k-64)*16,16); } swapped[i]=k+1; }
}
void swap_sprite_palette(u32 d0,u32 d1) {
    u16 slot=d1&255,k=d0&255; if(!(d0&0x8000) || slot>63 || k>68 || !fit) return;
    swapped[slot]=k==slot?0:k+1;
    if(k<64) { setline(slot,fit->line[128+k]); put_lut(1024+slot*16,fit->lut+1024+k*16,16); } else { setline(slot,fit->xline[k-64]); put_lut(1024+slot*16,fit->xlut+(k-64)*16,16); }
    for(u16 e=1;e<=NE;e++) if(ent[e].units && ent[e].pal==slot) kill(&ent[e]);
}
void setup(void) {
    static const u16 regs[]={0x8004,0x8134,0x8238,0x8334,0x8406,0x8578,0x8700,0x8aff,0x8b00,0x8c81,0x8d3d,0x8f02,0x9001,0x9100,0x9200};
    R16(0xa11100)=0x100;
    for(u16 i=0;i<15;i++) VREG=regs[i];
    CTRL=VRAMCMD(0); for(u16 i=0;i<16384;i++) DATAL=0;
    CTRL=VRAMCMD((BLACKT&0x7ff)<<5); for(u16 i=0;i<128;i++) DATAL=0x11111111;       /* colour 1 of the first line is black in every fit */
    CTRL=0xc0000000; for(u16 i=0;i<32;i++) DATAL=0;
    CTRL=0x40000010; for(u16 i=0;i<20;i++) DATAL=0;
    R8(0xa10009)=0x40; R8(0xa1000b)=0x40;
    blend=blend_now=1; dip=0x06; R8(0x282001)=~dip; R8(0x282003)=0x00;       /* switches as they left the factory, but free play */
    R8(0x281001)=0xff; R8(0x281003)=0xff; R8(0x281007)=0xff;
    forget_sprites(); newkeys=1; text_all=1; win_new=1; view_new=1;
    VREG=0x8134;
}

#define SND_MOVE 0x22
#define SND_SET 0x20
/* ---- options, in place of the arcade's test menu: its high score screen's skyline and lettering, and its own switches */
void arcade(u32 routine,u32 d0,u32 d1);
struct option { const char *name; u8 shift,n; const char *v[4]; };     /* v: in the order the switches count */
static const struct option opts[]={
    {"DIFFICULTY",6,2,{"NORMAL","HARD"}},
    {"LIVES",2,4,{"2","3","4","1"}},
    {"BONUS LIFE",4,4,{"NORMAL","EASY","HARD","HARDEST"}},
    {"DEMO SOUND",1,2,{"OFF","ON"}},
    {"DITHERING",8,2,{"OFF","ON"}},
    {"EXIT",9,0,{0}},
};
#define NOPT 6
static const u8 steps[3][4]={{3,0,1,2},{1,0,2,3},{0,1,2,3}};    /* the order to go through lives and bonus life in */
static void big(u16 row,u16 col,u16 pal,const char *s,u16 n) {  /* the arcade's 16 dot letters: 5 bytes each at 0xeb8e */
    volatile u16 *t=TEXTRAM+row*64+24+col;
    for(;n;n--,t+=2) {
        const u8 *g=(const u8 *)0xeb8e; if(*s) { u16 i=(*s++-32)&63; g+=(i<<2)+i; }
        u16 w=(pal<<9)|((u16)g[0]<<8); t[0]=w|g[1]; t[1]=w|g[2]; t[64]=w|g[3]; t[65]=w|g[4];
    }
}
static u16 opt_value(u16 i) { const struct option *o=&opts[i]; return o->shift==8?blend:(dip>>o->shift)&(o->n-1); }
static void opt_draw(u16 i,u8 on) {
    const struct option *o=&opts[i]; u16 r=i==NOPT-1?23:7+3*i;
    if(!o->n) { big(r,16,on?2:3,o->name,4); return; }
    big(r,3,on?2:3,o->name,10); big(r,24,on?4:1,o->v[opt_value(i)],7);
}
static void opt_change(u16 i,s16 d) {
    const struct option *o=&opts[i]; u16 v=opt_value(i);
    if(o->shift==8) { blend^=1; return; }
    if(o->n==2) v^=1; else { const u8 *s=steps[i==1?0:1]; u16 k=0; while(s[k]!=v) k++; v=s[(k+d)&3]; }
    dip=(dip&~((o->n-1)<<o->shift))|(v<<o->shift);
}
static void beep(u8 n) { arcade(0x41c,n,0); }
void options(void) {
    u16 at=0;
    beep(0xff); arcade(0x44e,0,0); arcade(0x472,0,0);
    big(3,13,2,"OPTIONS",7); for(u16 i=0;i<NOPT;i++) opt_draw(i,i==at);
    G8(0xedab)=3; arcade(0x3154,10,0xffff); arcade(0x391e,0xa1,0); arcade(0x45c,0,0);
    arcade(0x9c2,0,0); arcade(0x9dc,0,0);
    for(;;) {
        arcade(0x1c0,0,0); arcade(0x9c2,0,0); arcade(0x9dc,0,0);
        u8 p=G8(0xedb3)|G8(0xedb5); u16 was=at;
        if((G8(0xedb0)&0x30) || (at==NOPT-1 && (p&7))) break;
        if(p&0x20) at=at?at-1:NOPT-1; else if(p&0x10) at=at==NOPT-1?0:at+1;
        if(at!=was) { opt_draw(was,0); opt_draw(at,1); beep(SND_MOVE); }
        else if(at<NOPT-1 && (p&0xc7)) { opt_change(at,p&0x80?-1:1); opt_draw(at,1); beep(SND_SET); }
    }
    beep(SND_SET); for(u16 i=0;i<20;i++) arcade(0x1c0,0,0);
    R8(0x282001)=~dip; G8(0xedae)=dip; arcade(0x1f14,0,0);
    arcade(0x44e,0,0);
}

/* ---- pause: the game waits inside its own frame, so all its clocks stand still. The lettering is that of the player's name */
#define P_ROW 9
#define P_ROWS 5
static void small(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; while(*t) *d++=0x8000|(pal<<9)|(u8)*t++; }
static void pause_draw(u16 at) {
    small(P_ROW,17,4,"PAUSE"); small(P_ROW+2,17,at==0?2:0,"RESUME");
    small(P_ROW+4,13,at==1?2:0,"DITHERING"); small(P_ROW+4,23,at==1?2:0,blend?"ON ":"OFF");
}
static void pause(const u16 *order) {
    u8 st=start_new; start_new=0; u16 at=0; static u16 save[P_ROWS][40]; volatile u16 *t=TEXTRAM+P_ROW*64+24;
    /* only for someone who is playing: anyone else's Start is the arcade's, to join in */
    if(G8(0xecea)!=1 || !in_room || !(G8(0xedac)&0x20) || textmode) return;
    if(!((st&1) && (G8(0xf00e)&1)) && !((st&2) && (G8(0xf03a)&1))) return;
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) { save[r][c]=t[r*64+c]; if(c>=2 && c<38) t[r*64+c]=0; }
    pad_new=0; paused=1; beep(SND_SET); pause_draw(at);
    for(;;) {
        G8(0xece0)=0; G8(0xecdf)=0x80; while(*(volatile u8 *)0xffffecdf){}      /* show what was built before building again, as the arcade's own wait at 0x3c0 does */
        u8 p=pad_new; pad_new=0;
        if(start_new || (at==0 && (p&7))) break;
        if(p&0x30) { at^=1; beep(SND_MOVE); }
        else if(at==1 && (p&0xc7)) { blend^=1; beep(SND_SET); }
        pause_draw(at); build2(order);
    }
    paused=0; beep(SND_SET);
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) t[r*64+c]=save[r][c];
    start_new=0; G8(0xedb0)=0; G8(0xedb2)=~R8(0x281003); G8(0xedb4)=~R8(0x281007);      /* what closed the menu is no move in the game */
    build2(order);
}
