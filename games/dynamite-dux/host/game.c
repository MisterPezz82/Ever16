/* SPDX-License-Identifier: GPL-3.0-or-later
   Dynamite Dux on the Mega Drive. The arcade program runs on a 68000 of its own inside the FPGA, at the arcade's 10 MHz, with the
   arcade's tile, text, palette and sprite memory beside it. The console's 68000 runs this: it passes the pads on, tells the arcade
   when a picture ends, and draws what the arcade's memory says with the console's own video chip. */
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
#include "zoom.h"
#define F_ART R16(0x3e0010)     /* which set of colours the window on the scaler's pictures uses, ZART(set) */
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
#define F_ROWS(l) R32(0x3e0060+4*(l))
#define F_EDGES R16(0x3e0068)   /* 1 left, 2 right column of the front layer changed, 4 and 8 the back layer's */
#define F_USED ((volatile u16 *)0x3e0100)       /* places in view, 16 a word, first is bit 0 */
/* the arcade's 68000 */
#define A_RUN R16(0x3e0038)     /* 1 runs, 0 holds it in reset */
#define A_VBL R16(0x3e003a)     /* write: a picture has ended */
#define A_STATE R16(0x3e003c)   /* 8000 it has done what it does at the end of a picture, low byte: its outputs, 20 shows the picture */
#define A_PAD(n) R16(0x3e0040+2*(n))    /* 0 coins and starts, 1 and 3 the players, 4 and 5 the switches */
#define A_SOUND R16(0x3e0050)   /* a command to the sound board, as the arcade program gives them */
/* where the arcade program puts the board's memories, for the FPGA's decoder (rtl/arcade68.sv). Written before the arcade runs */
#define A_MAP7(i) R16(0x3e0054+2*(i))
#define SPRLIST ((const volatile u16 *)0x2f0000)
#define SEEN(a) R16(0x2f0800+((a)&0x1fe)+((a)>=0xfa00?0x200:0))       /* a copy of what the arcade program keeps at ffd400-ffd5ff and fffa00-fffbff */
#define MAPW 0x3c0000UL         /* the console's map, ready to copy: layer<<12 | row<<7 | column<<1. Reading marks it as sent */
#define MISSING ((const volatile u16 *)0x2d0000)
#define TILEW 0x300000UL
#define TEXTW 0x380000UL
#define TEXTRAM ((volatile u16 *)0x2b0000)
#define PALRAM ((volatile u16 *)0x260000)
#define SLOTOF ((volatile u16 *)0x2c0000)
#define VRAMCMD(a) (0x40000000UL|((u32)((a)&0x3fff)<<16)|((a)>>14))
/* video memory, in tiles: 0 empty, from 1 the background, as much as a place needs, then sprites up to 1511, 1512-1535 text, 1536 back layer's map,
   1664-1791 text, 1792 front layer's map, 1920 sprite list, 1944 one full tile, 1952 scroll, 1960-1983 text, 1984-2047 text */
#define PLANE_A 0xe000
#define PLANE_B 0xc000
#define SATV 0xf000
#define HSCR 0xf400
#define BGN ZSPR0            /* at most 341 different tiles were seen at once */
#define TEXT2 30             /* text units with a place of their own */
#define SPRUNITS ZUNITS         /* of 8 tiles, from tile ZSPR0 */
#define SPRLESS (ZUNITS-40)     /* where pages of text borrow the rest */
/* tables made by tools/build.py */
struct fit { const u16 *states; const u8 *line,*lut,*map; const u16 *ref; const u32 *lutw; const u8 *cline; const u16 *live,*follow; const u8 *card; u16 nst,nsig,sig[12],ncard,main,nclouds; };
/* one fit for each place, the screen's kind. states: nst times {what the nsig colours sig[] are, 12 words, the console's 64 colours}. live: pairs of arcade colour and place in
   the console's palette. follow: the arcade colours that differ between the states.
   card: a picture before a stage, ncard tiles and behind them 28x40 words of map (tools/cards.py) */
struct tables { const u8 *dots; const struct fit *fits; const u16 *colour; const u16 (*known)[2]; const u8 *fitof; u32 nfit; const u16 *menu; };      /* menu: the ranking's background, a page of tiles, 8 text palettes and the colours of its tiles */
#define TB ((const struct tables *)0x10000)
#define TILEBANK ((const volatile u16 *)0xfe00)         /* where the file has each of the arcade's tile banks */
#define COLD __attribute__((section(".cold")))      /* the 32 KB the 68000 cannot reach with a short address */
#define AS16 __attribute__((always_inline)) static inline

/* what the arcade program is doing */
#define SB(a) ((u8)((a)&1?SEEN(a):SEEN(a)>>8))
#define STATE (SEEN(0xd402)&~1)  /* 0 demo, 2 ranking, 4 title, 6 waits for Start, 8 story, 10 game, 12 ending. The odd number after each: it runs, the even one: it is set up */
#define STEP SEEN(0xd40c)        /* in the game: 2 the picture before a stage, 3 and 4 set-up, 5 play, 6 and 7 bonus game, 8 stage over, 11 game over */
#define LEVEL SEEN(0xd430)       /* 0-5 */
#define FLAGS SB(0xd400)         /* 2 the first player is in, 4 the second */
#define CREDITS SB(0xfa22)
#define SHOWS (A_STATE&0x20)
static volatile u8 held;                 /* the arcade stands still: a menu is open */

/* ---- work for the next picture, handed to the interrupt */
#define NT (TEXT2+40)           /* text units. The last 40 borrow from the sprites */
struct dma { u8 k93,len0,k94,len1,k95,s0,k96,s1,k97,s2; u16 art,to,go; };      /* a copy, as the words the video chip wants, so that little is left to do when it is made */
#define NJOBS 340
#define DRAWN 145
#define ONCE 140               /* tiles, with 4 for each row of the maps, that one blanking has time for */
COLD static struct dma jobs[NJOBS]; static u16 njobs,jobtiles; static u32 jsrc; static u16 jdst,jlen;     /* jobtiles: tiles in all. jsrc.. where the last copy ends */
u16 sat[80][4]; u16 nsat;
static u32 rowdirty[2];
static s16 hs[2],vs[2];
static u8 bigjob,on_next,shown,want_now; static u8 cram_new; static volatile u8 ready,vbls;
static u16 cram[64],cramout[64];
struct cellup { u16 dst,code; };        /* code 0xffff: clear */
#define CELLS 32               /* tiles of text a blanking has time for */
static struct cellup cellq[1024]; static volatile u16 cq_in,cq_out; static u8 cq_full;
u16 stat_late,stat_alloc,stat_defer,stat_big,stat_frames,stat_bgfail,stat_norec,stat_recol,stat_skip,stat_units;
#ifdef TIMED
#define MARK(n) (R16(0x2f1000)=(n))
#define VLOG { u16 w=jobtiles<<4,r=0; for(u16 i=0;i<32;i++) r+=((rowdirty[0]>>i)&1)+((rowdirty[1]>>i)&1); if(ready) { R16(0x2f1020)=w>>4; R16(0x2f1022)=njobs; R16(0x2f1024)=r+maps*100; R16(0x2f1026)=edges; } }
#define COUNTS (R16(0x2f1002)=nzcopy,R16(0x2f1004)=zst_pieces,R16(0x2f1006)=nsat)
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
static u8 maps;
static u16 slide,slide_y; static u8 slides,slide_on,wiped; static u32 wipe;      /* the ranking: rows 22-24 of the screen slide out to the right, so many dots. wipe: rows of the front layer's map that show nothing */
static u16 edges; static s16 colx[2],rowy[2];   /* maps: 1 rows and edges to send, 2 all */

AS16 void dma_go(u32 src,u16 words,u32 cmd) {
    src>>=1;
    CTRL=((0x9300UL|(words&255))<<16)|0x9400|(words>>8);
    CTRL=((0x9500UL|(src&255))<<16)|0x9600|((src>>8)&255);
    VREG=0x9700|((src>>16)&127);
    CTRL=cmd|0x80;
}
AS16 void map_go(u16 at,u16 words,u32 cmd) { F_FIRST=at; dma_go(MAPW+((u32)at<<1),words,cmd); }      /* at: layer<<11 | row<<6 | column */
static u16 amap[35][64]; static u16 amap_at; static u8 amap_new;     /* see over() */
static u16 amap_rows; static u8 tun,tun_new;        /* the cloud tunnel's two maps are in amap, 28x40 cells each */
static u8 mute,menu; static u8 start_t; static volatile u8 start_new,pad_new;     /* what was pressed since the last look, on either pad */
static volatile u8 blend; static u8 blend_now,dip;       /* blend: close colours take turns dot by dot. dip: the arcade's second row of switches, as it reads them */
/* Free play in the arcade program would leave out its title, demo and ranking. So it is left at one coin a game, and Start puts the coin in by itself where a press is of use:
   nobody plays, or this player is not in. 1-4 the coin, then until the credit is there and the program waits for Start, then Start for six pictures */
static u8 coin_at[2],coin_was;
static void coins(void) {
    u8 out=0,ed=start_t&~coin_was; coin_was=start_t; const u16 st=STATE; const u8 in=FLAGS;
    for(u16 i=0;i<2;i++) {
        u8 c=coin_at[i];
        if(!c) { if((ed>>i&1) && (st<8 || (st==10 && !(in&(2<<i))))) c=CREDITS?10:1; }
        else if(c<5) { out|=1<<i; c++; }
        else if(c<10) c++;
        else if(c<100) { if(CREDITS && (st==6 || (st==10 && STEP>=5 && STEP<8))) c=100; else c++; }        /* waited long enough: tried all the same */
        else if(c<106) { out|=0x10<<i; c++; }
        else c=0;
        coin_at[i]=c;
    }
    A_PAD(0)=(u8)~out;
}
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
        if((b&0x10) || (a&0x10)) v|=2;     /* A and B strike, C jumps */
        if(a&0x20) v|=4;
        out[i]=v; if(b&0x20) start_t|=1<<i; else start_t&=~(1<<i);
    }
    static u8 start_was,pad_was; u8 k=out[0]|out[1]; start_new|=start_t&~start_was; start_was=start_t; pad_new|=k&~pad_was; pad_was=k;
    mute&=k; out[0]&=~mute; out[1]&=~mute;
    if(held) return;
    A_PAD(1)=(u8)~(out[0]&0xf7); A_PAD(3)=(u8)~(out[1]&0xf7);
    coins();
}
/* called at the start of vertical blanking */
static void picture2(void);
/* a stage is being played */
#define PLAYING (STATE==10 && (STEP==5 || STEP==7) && (FLAGS&6))
#ifdef JUMPS
static void jumping(void);
#else
#define jumping()
#endif
void picture(void) { VLOG; MARK(1); pads(); picture2(); if(!held) { jumping(); A_VBL=0; } MARK(0x81); }
#ifdef PROBE
#define PV(x) { R16(0x2f1008)=(x); R16(0x2f100a)=R8(0xc00008); R16(0x2f100c)=owed; }
#else
#define PV(x)
#endif
/* the rows and edges of one layer that differ from what the console has */
static void send_rows(u16 l,u8 off) {
    u32 m=rowdirty[l]; u16 e=edges>>(l*2);
    for(u16 k=1;k<3;k<<=1) if(e&k) {
        u16 c=(colx[l]+(k==2?40:0))&63; const volatile u16 *s=(const volatile u16 *)(MAPW+((u32)l<<12)+(c<<1)); u16 d=(l?PLANE_B:PLANE_A)+(c<<1);
        VREG=0x8f80; CTRL=VRAMCMD(d); for(u16 i=0;i<8;i++) { DATA=s[0]; DATA=s[64]; DATA=s[128]; DATA=s[192]; s+=256; } VREG=0x8f02;
    }
    for(u16 r=0;m;) {
        if(!(m&1)) { r++; m>>=1; continue; }
        u16 n=0,r0=r; while(m&1) { n++; r++; m>>=1; }
        u16 d=(l?PLANE_B:PLANE_A)+(r0<<7); map_go((l<<11)|(r0<<6),n<<6,VRAMCMD(d)); stall(n<<7,off); PV(0x1000*(l+1)+(r0<<6)+n);
    }
}
static void picture2(void) {
    VREG=0x8f02; vbls++;
    if(on_next) { on_next=0; if(want_now) VREG=0x8174; }       /* at the top of a picture, also when the next one is late: never half way down */
    if(!ready) { stat_late++; return; }        /* the game is still working on the next picture */
    u8 want=want_now,off=!want || bigjob || !shown;
    PV(1);
    stat_frames++;
    if(bigjob || !want) { VREG=0x8134; shown=0; }
    { u32 a=(u32)sat>>1; u16 n=nsat*4; if(!n) { n=4; }
      CTRL=((0x9300UL|(n&255))<<16)|0x9400|(n>>8); CTRL=((0x9500UL|(a&255))<<16)|0x9600|((a>>8)&255); VREG=0x9700|((a>>16)&127); CTRL=VRAMCMD(SATV)|0x80; stall(n*2,off); }
    CTRL=0x40000010; DATA=vs[0]; DATA=vs[1]; CTRL=VRAMCMD(HSCR); DATA=hs[0]; DATA=hs[1];
    if(slides) { if(!slide_on) { slide_on=1; VREG=0x8b02; } VREG=0x8f20; CTRL=VRAMCMD(HSCR); for(u16 r=0;r<28;r++) DATA=hs[0]+(r>=22 && r<25?slide:0); CTRL=VRAMCMD(HSCR+2); for(u16 r=0;r<28;r++) DATA=hs[1]; VREG=0x8f02; }
    else if(slide_on) { slide_on=0; VREG=0x8b00; }
    if(cram_new) { cram_new=0; CTRL=0xc0000000; const u32 *c=(const u32 *)cramout; for(u16 i=0;i<32;i++) DATAL=*c++; }
    const struct dma *j=jobs;
    for(u16 n=njobs;n;n--,j++) { const u32 *w=(const u32 *)j; if(j->art!=0xffff) F_ART=j->art; CTRL=w[0]; CTRL=w[1]; VREG=(u16)(w[2]>>16); { u32 c=w[3]; CTRL=c; } JOBSTALL((j->len1<<8)|j->len0); }
    PV(2);
    for(u16 i=0;i<nzcopy;i++) { const struct zcopy *z=zcopy+i; F_ART=z->art; dma_go(z->src,z->tiles<<4,VRAMCMD(z->to<<5)); JOBSTALL(z->tiles<<4); }
    nzcopy=0;
    njobs=0; jobtiles=0; jsrc=0;
    if(maps) {
        if(maps==2) { maps=1; map_go(0,2048,VRAMCMD(PLANE_A)); stall(4096,off); map_go(0x800,2048,VRAMCMD(PLANE_B)); stall(4096,off); }
        else { send_rows(1,off); send_rows(0,off); }        /* the back layer first: what moves there from the front is then never gone */
        maps=0;
    }
    if(tun_new) {       /* row by row: 4,480 bytes, all in one blanking */
        tun_new=0; u32 a=((u32)amap&0xffffff)>>1; VREG=0x9400; VREG=0x9700|((a>>16)&127);
        for(u16 l=0;l<2;l++) { u32 to=VRAMCMD(l?PLANE_B:PLANE_A)|0x80; for(u16 r=28;r;r--) { VREG=0x9328; VREG=0x9500|(u8)a; VREG=0x9600|(u8)((u16)a>>8); CTRL=to; a+=40; to+=0x800000UL; } }
        stall(4480,off);
    }
    if(wiped) { wiped=0; for(u16 r=0;r<32;r++) if(wipe>>r&1) { u16 to=PLANE_A+(r<<7); CTRL=VRAMCMD(to); for(u16 i=0;i<32;i++) DATAL=0; } }
    if(amap_new) { amap_new=0; u16 at=amap_at,n=amap_rows; const u16 *q=amap[0]; while(n) { u16 k=at+n>32?32-at:n,to=PLANE_A+(at<<7); dma_go((u32)q,k<<6,VRAMCMD(to)); stall(k<<7,off); n-=k; at=0; q+=k<<6; } }
    PV(3);
    u16 room=off?512:CELLS;
    while(cq_out!=cq_in && room--) {
        struct cellup *c=&cellq[cq_out]; CTRL=VRAMCMD(c->dst);
        if(c->code==0xffff) for(u16 k=0;k<8;k++) DATAL=0;
        else { const volatile u32 *s=(const volatile u32 *)(TEXTW+((u32)c->code<<5)); DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s; }
        cq_out=(cq_out+1)&1023;
    }
    PV(4);
    if(!bigjob && want && !shown) { shown=1; if(R8(0xc00008)>=224 || R8(0xc00008)<4) VREG=0x8174; else on_next=1; }
    if(!want) on_next=0;
    bigjob=0; ready=0;
}

/* ---- colours. A fit is the choice of console colours for one of the game's palette sets */
static const struct fit *fit; static u8 line[192]; static u8 fit_now;
u8 fit_want;     /* which choice of colours: tools/keys.py */
COLD static u16 cur[2048];      /* the arcade's palette as this knows it */
static u8 lutnow[2048];    /* each arcade colour's pair of console colours */
static u16 livemask[128]; static u8 recol[192],nrecol; static u8 text_recol,text_dots[8];      /* which text palettes have changed, and which dots of each */
static u8 pal_all;              /* compare every colour */
AS16 u8 pair(u8 l,u16 c) { u16 i=(l<<12)|(c&0xfff); if(blend_now) return fit->map[i]; u8 v=fit->map[i>>1]; v=i&1?v&15:v>>4; return v|(v<<4); }
AS16 void put_lut(u16 e,u8 c) { lutnow[e]=c; e<<=4; F_LUT=e|(c&15); F_LUT2=e|(c>>4); }
static struct { const u16 *from; u16 *to; } lives[17];          /* one arcade colour for each place that follows one, those in a place always change together */
static u16 state_now;
static void state_pick(void) {  /* which of the place's sets of background colours the arcade has */
    const struct fit *f=fit; const u16 *s=f->states; u16 ns=f->nsig,v[12],best=99,at=0; if(f->nst<2) return;
    for(u16 k=0;k<ns;k++) v[k]=cur[f->sig[k]];
    for(u16 i=0;i<f->nst;i++,s+=76) { u16 d=0; const u16 *q=s,*w=v; for(u16 k=ns;k;k--) if(*q++!=*w++) d++; if(d<best) { best=d; at=i; if(!d) break; } }     /* the nearest, when none is right: a set nobody recorded */
    if(at==state_now) return;
    state_now=at; s=f->states+76*at; const u32 *p=(const u32 *)(s+12); u32 *q=(u32 *)cram; u16 z=cram[0]; for(u16 i=8;i;i--) { *q++=*p++; *q++=*p++; *q++=*p++; *q++=*p++; } cram[0]=z; cram_new=1;
}
static void live_colours(void) { const u16 *t=TB->colour; if(!lives[0].to) return; for(u16 i=0;lives[i].to;i++) *lives[i].to=t[*lives[i].from&0xfff]; cram_new=1; }
/* the game puts a sprite palette into any free place. So the line of console colours for it goes by what is in it, which tools/fit.py looked up for all there are */
static u8 setting;       /* no copy in these colours can be there yet */
static void sprite_palette(u16 r) {
    u16 *c=cur+(r<<4),h=0; const u16 *q=c+1; for(u16 i=0;i<14;i++) h=(u16)((h<<3)|(h>>13))+*q++;
    const u16 (*t)[2]=TB->known; u16 i=h&1023,k=64+r; while(t[i][1] && t[i][0]!=h) i=(i+1)&1023;
    const u8 *w=0; u8 l; if(t[i][1]) { w=fit->cline+((u16)((t[i][1]-1)<<4)); l=*w++; if(l!=line[k]) { line[k]=l; zline[r-64]=l<<5; } } else l=line[k];
    u16 e=(r<<4)+1; u8 any=0; c++; for(i=14;i;i--,e++,c++) { u8 v=w?*w++:pair(l,*c); if(v!=lutnow[e]) { put_lut(e,v); any=1; } }
    if(any && !setting) zoom_drop(r-64);
}
/* after a change of choice: the sets of the sprites in view at once, the others four a picture */
u8 spend[64]; static u8 spends;
static void sprite_set(u16 s) { u32 *b=(u32 *)(cur+1024+(s<<4)); const volatile u32 *a=(const volatile u32 *)(PALRAM+1024+(s<<4)); for(u16 i=8;i;i--) *b++=*a++; spend[s]=0; spends--; for(u16 i=1;i<15;i++) lutnow[1024+(s<<4)+i]=0; setting=1; sprite_palette(64+s); setting=0; }
static void sprite_sets(void) {
    if(!spends) return;
    const volatile u16 *s=SPRLIST; for(u16 n=ZENTS;n;n--,s+=8) { if(s[2]&0x8000) break; u16 c=s[4]&63; if(spend[c]) sprite_set(c); }
    u16 k=2; for(u16 i=0;i<63 && k;i++) if(spend[i]) { sprite_set(i); k--; }
}
static void palettes(void) {
    u8 live=0; nrecol=0;
    for(u16 w=0;w<8;w++) {
        u16 m=F_PALDIRTY[w],r=w<<4; if(pal_all) m=0xffff;
        for(;m;m>>=1,r++) {
            if(!(m&1)) continue;
            u16 e=r<<4,lm=livemask[r]; const volatile u16 *p=PALRAM+e; u16 *c=cur+e;
            if(r>=64 && r<127) {
                if(spend[r-64]) continue;
                u32 *b=(u32 *)c; const volatile u32 *a=(const volatile u32 *)p; u8 ch=0; for(u16 i=0;i<8;i++) { u32 x=*a++; if(x!=*b) { *b=x; ch=1; } b++; }
                if(ch) { sprite_palette(r); }
                continue;
            }
            if(r>=4) {              /* the background's: they move from one of the place's known sets to another. Others show nowhere */
                if(lm) { u32 *b=(u32 *)c; const volatile u32 *a=(const volatile u32 *)p; *b++=*a++; *b++=*a++; *b++=*a++; *b++=*a++; *b++=*a++; *b++=*a++; *b++=*a++; *b=*a; live=1; }
                continue;
            }
            for(u16 i=0;i<16;i++,e++,p++,c++) {
                if(!(i&1) && *(const volatile u32 *)p==*(u32 *)c) { i++; e++; p++; c++; continue; }
                u16 x=*p; if(x==*c) continue;
                *c=x;
                if(!e) { cram[0]=TB->colour[x&0xfff]; cram_new=1; continue; }       /* what lies behind everything */
                if(lm>>i&1) { live=1; continue; }
                if(r>=64) continue;
                u16 k=e>>3;
                u8 v=x==fit->ref[e]?fit->lut[e]:pair(line[k],x);
                if(v!=lutnow[e]) { put_lut(e,v); recol[k]|=1<<(i&7); nrecol=1; }
            }
        }
    }
    pal_all=0; if(live) { state_pick(); live_colours(); }
    sprite_sets();
}

static u16 banks; static u8 bank_set; static const u8 *dots[2];      /* the arcade's two tile bank switches, and what is in the tiles there */
static u8 newbank(void) {
    u16 b=F_BANKS; if(bank_set && b==banks) return 0; banks=b; bank_set=1;
    for(u16 h=0;h<2;h++) { u16 k=(h?b>>8:b)&7,f=TILEBANK[k]; if(f==0xffff) { f=TILEBANK[0]; k=0; } R16(0x220000+2*h)=f; dots[h]=TB->dots+(k<<12); }
    return 1;
}
/* ---- background tiles: a cell shows one of 847 places in video memory, shared between equal cells.
   The place table, SLOTOF[key]: 0 not in video memory, negative nothing to draw, otherwise place and palette.
   key: code, + 0x2000 back layer, 0x4000 text. In some places nothing is on the front layer, and it shows the text */
COLD static u16 slkey[BGN];     /* what each place holds, 0xffff nothing */
static u8 sldots[BGN]; static u16 slnext[BGN],slprev[BGN],plhead[128];  /* the places of each palette, in a chain */
COLD static u8 slold[BGN]; COLD static u16 oldq[512]; static u16 oq_in,oq_out;     /* places whose colours have changed since they were copied. slold: 1 in the queue, 2 in it but no longer meant */
static void unplace(u16 s) { u16 k=slkey[s]; if(k==0xffff) return; u16 n=slnext[s],p=slprev[s]; if(p) slnext[p]=n; else plhead[k&0x4000?(k>>9)&7:(k>>6)&127]=n; if(n) slprev[n]=p; SLOTOF[k]=0; slkey[s]=0xffff; if(slold[s]) slold[s]=2; }
static u8 text_all,tlist; static u8 valid,fg_front,newkeys;


static u16 bgn;     /* places the background has here */
static void unplace(u16 s);
/* the end, behind the balls: the back layer's cells stand before the balls, but show nothing except palette 8's colour 0, and that hides no sprite on the arcade. So there
   the console leaves those cells out, and has that colour behind everything */
static u8 sky;     /* that palette, 0 elsewhere */
static u16 free_place(void) {   /* the next place nothing in view shows. The FPGA knows which */
    static u16 at=0; u16 s=at,n=bgn;
    do { if(++s>=bgn) s=1; if(!(s&15) && n>16 && s+16<bgn && F_USED[s>>4]==0xffff) { s+=15; n-=15; continue; } if(!(F_USED[s>>4]>>(s&15)&1)) { at=s; return s; } } while(--n);
    return 0;
}
static u8 empty;
#define DOTS(real) (dots[(real)>>12&1][(real)&0xfff])    /* which of the 8 colours a tile has, a bit each */
AS16 u8 blank(u16 real) { return !(DOTS(real)&0xfe); }
AS16 u16 realof(u16 key) { return key&0x4000?key&0x1ff:key&0x1fff; }
#define SWAB(x) ({ u16 v_=(x); __asm__("rol.w #8,%0":"+d"(v_)::"cc"); v_; })
AS16 void job(u32 src,u16 words,u16 dst,u16 art) {      /* the bytes between, 93 to 97, are always there */
    struct dma *j=&jobs[njobs++]; u32 v=((u32)SWAB(words)<<16)|SWAB((u16)(src>>1));
    __asm__ volatile("movep.l %0,1(%1)"::"d"(v),"a"(j):"memory"); j->s2=((u16)(src>>16)>>1)&127;
    j->art=art; j->to=0x4000|(dst&0x3fff); j->go=0x80|((dst>>14)&3); jobtiles+=words>>4;
}
static void tile_job(u16 key,u16 s) {
    u32 src=key&0x4000?TEXTW+((u32)(key&0xfff)<<5):(key&0x2000?TILEW+0x40000UL:TILEW)+((u32)(key&0x1fff)<<5); u16 dst=s<<5;
    if(jsrc==src && jdst==dst && (src&0x1ffff)) { jlen+=16; struct dma *j=&jobs[njobs-1]; j->len0=jlen; j->len1=jlen>>8; jobtiles++; }
    else { job(src,16,dst,0xffff); jlen=16; }
    jsrc=src+32; jdst=dst+32;
}
static void miss(u16 key) {
    u16 s,p=key&0x4000?(key>>9)&7:(key>>6)&127;
    if((!(key&0x2000) || !p || p==sky) && blank(realof(key))) { SLOTOF[key]=0x8000; return; }     /* colour 0 of palette 0 is what lies behind everything. */
    if(njobs>=NJOBS-140 || !(s=free_place())) { stat_bgfail++; SLOTOF[key]=0; return; }
    unplace(s); { u16 n=plhead[p]; slnext[s]=n; slprev[s]=0; if(n) slprev[n]=s; plhead[p]=s; }
    sldots[s]=key&0x2000?DOTS(realof(key)):DOTS(realof(key))&0xfe; slkey[s]=key; SLOTOF[key]=((u16)line[p]<<13)|s;
    tile_job(key,s);
}
/* the same for a whole new picture, when every place is empty */
static u16 all_new(u16 n,const volatile u16 *k) {
    u16 s=1; struct dma *const lim=jobs+NJOBS-20; struct dma *j=jobs+njobs; const u8 *const d0=dots[0],*const d1=dots[1]-4096; volatile u16 *const so=SLOTOF;
    u32 want=0; u16 len=0,tiles=0; const u8 *const ln=line;
    #define SHUT { u16 w=len<<4; j[-1].len0=w; j[-1].len1=w>>8; }
    for(;n;n--) {
        u16 key=*k++,real=key; if(key&0x4000) break;
        u16 p=(key>>6)&127; u8 d; if(key&0x2000) { real&=0x1fff; d=real&0x1000?d1[real]:d0[real]; if(!p || p==sky) d&=0xfe; } else d=(real&0x1000?d1[real]:d0[real])&0xfe;
        if(!d) { so[key]=0x8000; continue; }
        if(s>=bgn) break;
        u32 src=(key&0x2000?(TILEW+0x40000UL)>>5:TILEW>>5)+real;
        if(src==want && len && (src&0xfff)) len++;
        else {
            if(j>=lim) break;
            if(len) SHUT
            u32 a=src<<4; u16 dst=s<<5; j->s0=a; j->s1=(u16)a>>8; j->s2=(u16)(a>>16)&127; j->art=0xffff; j->to=0x4000|(dst&0x3fff); j->go=0x80|((dst>>14)&3); j++; len=1;
        }
        want=src+1; tiles++;
        u16 q=plhead[p]; slnext[s]=q; slprev[s]=0; if(q) slprev[q]=s; plhead[p]=s;
        sldots[s]=d; slkey[s]=key; so[key]=((u16)ln[p]<<13)|s; s++;
    }
    if(len) SHUT
    njobs=j-jobs; jobtiles+=tiles; jsrc=0; return n;
}
static void background(void) {
    u16 how=1;
    for(u16 l=0;l<2;l++) {
        u16 s=TEXTRAM[0x74c+l],x,y=TEXTRAM[0x748+l]&0x1ff,pg=TEXTRAM[0x740+l]; if(!l) { slides=s>>15; if(s&0x8000) { s=TEXTRAM[0x7c0]; slide=TEXTRAM[0x7d6]-s; slide_y=y>>3; } } x=(0xc0-s)&0x3ff;
        F_PAGES(l)=pg; colx[l]=x>>3; rowy[l]=y>>3; F_POS(l)=(rowy[l]<<8)|colx[l]; hs[l]=-(s16)x; vs[l]=y&255;
    }
    if(fg_front) how|=4;
    if(newkeys) { newkeys=0; empty=1; how|=8; for(u16 i=0;i<BGN;i++) { slkey[i]=0xffff; slold[i]=0; } for(u16 i=0;i<128;i++) plhead[i]=0; oq_in=oq_out=0; }
    F_SCAN=how;
}
static void background_done(void) {     /* the scan ran while other things were looked at */
    while(F_SCAN&1){}
    u16 n=F_MISSES; const volatile u16 *k=MISSING;
    if(n>(sky?60:300) || !valid) {       /* behind the balls of the ending the arcade changes the stage in the open, one picture half done: not here */ bigjob=1; stat_big++; maps=2; valid=1; } else maps=1;
    if(empty) { empty=0; u16 m=all_new(n,k); k+=n-m; n=m; }
    while(n--) miss(*k++);
    rowdirty[0]=F_ROWS(0); rowdirty[1]=F_ROWS(1); edges=F_EDGES;
    { u32 w=0; if(slides && slide>=230) for(u16 r=22;r<25;r++) w|=1UL<<((slide_y+r)&31);      /* the console's map is 512 dots wide: what has slid far enough would come in again on the left */
      if(w!=wipe) { rowdirty[0]|=wipe&~w; wipe=w; } if(w) { rowdirty[0]&=~w; wiped=1; } }
}
/* tiles whose colours changed are copied again: those in view as room allows, the others when they come into view */
static u16 room_left(void) { u16 b=jobtiles+(njobs<<2); for(u16 l=0;l<2;l++) for(u32 m=rowdirty[l];m;m&=m-1) b+=4; return bigjob?1200:b>150?25:175-b; }
static void recolour(void) {
    if(nrecol) for(u16 k=0;k<128;k++) if(recol[k]) { u8 c=recol[k]; for(u16 s=plhead[k],n;s;s=n) {
        n=slnext[s]; if(!(sldots[s]&c) || slold[s]==1) continue;     /* it has none of the colours that changed */
        if(!(F_USED[s>>4]>>(s&15)&1)) unplace(s);
        else { if(!slold[s]) { oldq[oq_in]=s; oq_in=(oq_in+1)&511; } slold[s]=1; }
    } }
    if(oq_in==oq_out) return;
    u16 room=room_left(); if(!bigjob) room-=room>>2;
    while(oq_out!=oq_in && room && njobs<NJOBS-100) {
        u16 at=oldq[oq_out]; oq_out=(oq_out+1)&511; u8 o=slold[at]; slold[at]=0;
        if(o==1) { u16 was=njobs; tile_job(slkey[at],at); u16 cost=njobs!=was?5:1; room=room>cost?room-cost:0; stat_recol++; }
    }
}

/* ---- text: small sprites of up to 4x2 cells over everything, laid where the letters are */
static u16 tcell[28][40]; static u16 traw[28][40]; static u16 tspot[28][40];  /* tspot: which tile of which unit shows a cell, + 1 */
static u8 trow[28]; static u8 sprunits,textmany;
static void cellput(u16 dst,u16 code) { u16 n=(cq_in+1)&1023; if(n==cq_out) { cq_full=1; return; } cellq[cq_in].dst=dst; cellq[cq_in].code=code; cq_in=n; }
static u16 tvram[NT][8];   /* what each unit's 8 tiles hold, or will once the queue is done */
static u16 tplace(u16 t) { return t<16?1664+(t<<3):t<19?1488-128+(t<<3):t<27?1960-128+(t<<3):t<TEXT2?1512-27*8+(t<<3):ZSPR0+(SPRLESS-TEXT2)*8+(t<<3); }     /* 1952-1979 hold the scroll of each row */
struct unit { u16 *cell; u16 y,x; u8 w,h,place,pad; };
static struct unit held_by[NT];         /* the unit in each place, cell 0: none */
static u8 tsp[NT],twait[NT]; static u16 tneed[NT];     /* the place of each entry of tsat, and whether its tiles are still to be copied, up to where in the queue */
static u8 tpals[NT];             /* the palettes a unit's tiles have been in since it was laid, a bit each */
static u8 tdead[NT];             /* a unit not in use whose tiles are to be taken for unknown */
static void tile_put(u16 t,u16 k,u16 w) { if(tvram[t][k]==w) return; tvram[t][k]=w; if(w) tpals[t]|=1<<((w>>9)&7); cellput((tplace(t)+k)<<5,w?w&0xfff:0xffff); }
/* A change of scene: the arcade lays black text cells round a smaller and smaller, or bigger and bigger, picture. That is up to 1120 cells, so they go on the
   front layer's map, which is then made here in amap: what the FPGA has there, with these cells over it */
#define OVT 1944                /* its tile, black */
static const u8 ovof[512]={0};      /* this game never does it */
u16 ovn; static u8 ov_on,ov_new; static u16 ovcol,ovrow; static u16 ovv[5]; static u16 ovtile[16];     /* ovv: the map words */
AS16 u16 ov_word(u16 v,u8 n) { if(n) { if(n==1 || !(v&0x7ff)) v=ovv[n]; else if(n==2) v=ovv[1]; } return v; }      /* over something of the front layer: all or nothing */
static void ov_row(u16 r,u16 q) {       /* the text's row r on the map's row q below the first */
    u16 *d=amap[(q+ovrow)&31]; const u16 *w=traw[r]; u16 c=ovcol,m=64-c; const u16 v=ovv[1]; u16 *p=d+c; if(m>40) m=40;
    #define OVC if(*w++==1) *p=v; p++;
    u16 a=m; for(;a>=4;a-=4) { OVC OVC OVC OVC } for(;a;a--) { OVC }
    p=m<64-c?p:d; for(a=40-m;a;a--) { OVC }
    if(w[-1]==1) d[(c+40)&63]=v;
}
/* the usual step of a change of scene: cells of it, or empty ones, that turn into others of the two. 2: there are others, for text(). 1: the map has changed */
#define OVWORK 200             /* cells a picture has time for. Rows that are left have their turn in the next one */
static u16 ovwork; static u32 tpend; static u8 kind[512];            /* of a text code: 0 to be seen, 0x40 empty, 0x81-0x84 one of the change's */
u32 ov_cells(const volatile u16 *t,u16 *raw,u16 *am,const volatile u16 *mp,u32 col,const u8 *kind,const u16 *ovv);        /* crt.S. Its low word: cells done, high: there are others */
static u8 ov_steps(u16 r,u8 on) {
    static u16 none[64]; u16 q=(r+ovrow)&31;
    u32 n=on?ov_cells(TEXTRAM+(r<<6)+24,traw[r],amap[q],(const volatile u16 *)(MAPW+(q<<7)),ovcol<<1,kind,ovv):ov_cells(TEXTRAM+(r<<6)+24,traw[r],none,none,0,kind,ovv);
    ovwork+=(u16)n; return (n>>16?2:0)|(on && (u16)n?1:0);
}
static void ov_copy(u16 q) { u16 r=(q+ovrow)&31; const volatile u32 *s=(const volatile u32 *)(MAPW+(r<<7)); u32 *d=(u32 *)amap[r]; for(u16 k=4;k;k--) { *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; } }
static void unit_drop(u16 p);
static void text(void) {
    static u8 once; if(!once) { once=1; for(u16 i=0;i<512;i++) kind[i]=ovof[i]?0x80|ovof[i]:!i || blank(i)?0x40:0; }
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; u32 m=(((u32)b<<16)|a|tpend)&0xfffffff; static u8 from; tpend=0; ovwork=0;
    if(text_all) { m=0xfffffff; tlist=1; ovn=0; ov_on=0;
        { u32 *q=(u32 *)traw; for(u16 i=140;i;i--) { *q++=0; *q++=0; *q++=0; *q++=0; } q=(u32 *)tcell; for(u16 i=140;i;i--) { *q++=0; *q++=0; *q++=0; *q++=0; } }
        for(u16 i=0;i<28;i++) trow[i]=0;
        for(u16 i=0;i<NT;i++) unit_drop(i);
    }
    /* the cells of a palette that has changed are copied again: here some palettes flash all the time, so only those */
    static u8 left,at,m8; if(text_recol) { m8|=text_recol; text_recol=0; left=NT; }
    if(left) {      /* a quarter of the units a picture: the score's colours glide every fourth */
        u16 g=text_all?NT:(NT+3)/4; if(g>left) g=left; left-=g;
        for(;g;g--) {
            u16 i=at; if(++at==NT) at=0; struct unit *q=held_by+i;
            u16 *v=tvram[i];
            if(!q->cell) { if(!tdead[i]) { tdead[i]=1; tpals[i]=0; for(u16 k=0;k<8;k++) v[k]=0xfffe; } continue; }
            for(u16 k=(u16)q->w*q->h;k<8;k++) v[k]=0xfffe;      /* tiles a bigger unit left in this place: not copied again below, so no longer known */
            if(!(tpals[i]&m8)) continue;
            const u8 *const d0=dots[0]; const u16 *z=v; u16 dst=tplace(i)<<5,in=cq_in;
            for(u16 k=q->h==2?q->w<<1:q->w;k;k--,dst+=32) { u16 w=*z++; if(!w || w==0xfffe || !(text_dots[(w>>9)&7]&d0[w&0x1ff])) continue; u16 n=(in+1)&1023; if(n==cq_out) { cq_full=1; break; } struct cellup *c=&cellq[in]; c->dst=dst; c->code=w&0xfff; in=n; }
            cq_in=in;
        }
        if(!left) { m8=0; for(u16 i=0;i<8;i++) text_dots[i]=0; }
    }
    if(m) for(u16 z=0,r=from;z<28;z++,r=r>=17?r-17:r+11) if(m>>r&1) {
        if(ovwork>=OVWORK && !text_all) { tpend=m; from=r; break; }
        m&=~(1UL<<r);
        const volatile u16 *s=TEXTRAM+(r<<6)+24,*s0=s+40; u16 *raw=traw[r],*t=tcell[r]; u8 on=ov_on==1,any=text_all?2:ov_steps(r,on); if(!any) continue; if(!(any&2)) s=s0; any&=1;
        u16 *am=amap[(r+ovrow)&31]; const volatile u16 *mp=(const volatile u16 *)((u8 *)MAPW+(((r+ovrow)&31)<<7));
        for(u16 c=0;s<s0;raw++,t++,c++) {
            u16 w=*s++; if(w==*raw) continue;
            { u8 o=ovof[*raw&0x1ff],n=ovof[w&0x1ff]; *raw=w; if(o!=n) { if(n) { if(!o) ovn++; } else ovn--; if(on) { u16 k=(c+ovcol)&63; am[k]=ov_word(mp[k],n); any=1; } } if(n) w=0; }
            if(!(w&0x1ff) || blank(w&0x1ff)) w=0; else w|=0x8000;
            if(w==*t) continue;
            if(!w) { trow[r]--; tlist=1; } else if(!*t) { trow[r]++; tlist=1; }
            { u16 q=tspot[r][c]; if(q) { q--; tile_put(q>>3,q&7,w); } }
            *t=w;
        }
        if(any) { amap_new=1; { u8 n=ovof[traw[r][39]&0x1ff]; u16 k=(40+ovcol)&63; am[k]=ov_word(mp[k],n); } if(r==27) { ov_copy(28); ov_row(27,28); } }
    }
    text_all=0;
}
static u16 tsat[NT][4]; static u16 ntsat;       /* the units as console sprites, remade only when their shapes change */
#define SPOT(c) ((u16 *)((u8 *)(c)+((u8 *)tspot-(u8 *)tcell)))
static void unit_drop(u16 p) {
    struct unit *q=&held_by[p]; if(!q->cell) return;
    u16 *z=SPOT(q->cell); for(u16 x=q->w;x;x--,z++) { z[0]=0; if(q->h==2) z[40]=0; }
    q->cell=0;
}
static void text_lay(void) {
    static struct unit un[NT]; static u8 keep[NT+4] __attribute__((aligned(4))),done[29*40] __attribute__((aligned(4))); u16 n=0,nt=sprunits==SPRUNITS || tun?TEXT2:NT; struct unit *q=un;
    tlist=0;
    u16 *t=tcell[0]; u8 *d=done; u16 y=128;
    for(u16 r=0;r<28;r++,t+=40,d+=40,y+=8) if(trow[r]) {
        u16 *u=r<27 && trow[r+1]?t+40:0; { u32 *z=(u32 *)d; if(!r || !trow[r-1]) for(u16 i=10;i;i--) *z++=0; else z+=10; for(u16 i=10;i;i--) *z++=0; }
        u16 *p=t,*end=t+40; u8 *e=d;
        while(p<end) {
            if(!*(u32 *)p && p+1<end) { p+=2; e+=2; continue; }
            if(!*p || *e) { p++; e++; continue; }
            u16 w=end-p,h=1; if(w>4) w=4;
            for(u16 x=1;x<w;x++) if(e[x]) w=x;       /* never over cells a unit from the row above has: when one of the two goes, the other's tspot would go with it */
            if(u) { u16 *v=p+40; for(u16 x=w;x;x--) if(*v++) { h=2; break; } }
            while(!(p[w-1] && !e[w-1]) && !(h==2 && p[w+39])) w--;
            if(n<NT) { n++; q->cell=p; q->y=y; q->x=128+((u16)(p-t)<<3); q->w=w; q->h=h; q++; }
            p+=w; if(h==2) { u8 *f=e+40; for(u16 x=w;x;x--) *f++=1; } e+=w;
        }
    }
    stat_units=n; textmany=n>TEXT2;
    /* a unit that is still there keeps its place, and its tiles are right already */
    { u32 *z=(u32 *)keep; for(u16 i=NT/4+1;i;i--) *z++=0; }
    q=un; for(u16 i=n;i;i--,q++) {
        u16 p=*SPOT(q->cell); q->place=0xff; if(!p || ((p-1)&7)) continue;
        p=(p-1)>>3; struct unit *o=&held_by[p]; if(p<nt && !keep[p] && o->cell==q->cell && *(u16 *)&o->w==*(u16 *)&q->w) { keep[p]=1; q->place=p; }
    }
    for(u16 p=0;p<nt;p++) if(!keep[p] && held_by[p].cell) unit_drop(p);
    ntsat=0; u16 j=0,(*o)[4]=tsat,attr=0x8000|((u16)line[0]<<13); q=un;
    for(u16 i=n;i;i--,q++) {
        u16 p=q->place,w=q->w,h=q->h;
        if(p==0xff) {
            while(j<nt && held_by[j].cell) j++;
            if(j==nt) continue;
            p=j; tdead[p]=0; held_by[p]=*q; u16 *c=q->cell,*z=SPOT(c),k=p<<3;
            for(u16 x=w;x;x--,z++,c++) { z[0]=k+1; tile_put(p,k&7,c[0]); k++; if(h==2) { z[40]=k+1; tile_put(p,k&7,c[40]); k++; } }
            twait[p]=1; tneed[p]=cq_in;
        }
        (*o)[0]=q->y; (*o)[1]=((w-1)<<10)|((h-1)<<8); (*o)[2]=attr|tplace(p); (*o)[3]=q->x; o++; tsp[ntsat++]=p;
    }
}
/* a unit is shown with the picture in whose blanking the last of its tiles is copied, not before: what was in their place before is something else's */
static void text_sprites(void) {
    if(tlist) text_lay();
    if(cq_full && cq_in==cq_out) { cq_full=0; for(u16 i=0;i<NT;i++) for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; for(u16 i=0;i<NT;i++) unit_drop(i); tlist=1; }        /* more changed than there was room to note */
    const u32 *t=(const u32 *)tsat; u32 *s=(u32 *)sat[nsat]; u16 n=nsat;
    const u8 *w=tsp; u16 pend=(cq_in-cq_out)&1023;
    for(u16 i=ntsat;i && n<80;i--) { u16 p=*w++; if(twait[p]) { u16 h=(tneed[p]-cq_out)&1023; if(cq_full || (h>CELLS && h<=pend)) { t+=2; continue; } if(!h || h>pend) twait[p]=0; } *s++=*t++|(u16)++n; *s++=*t++; }
    nsat=n;
}/* ---- scenes */
static u8 screen_was,card_new;
/* pages of text borrow room from the sprites */
static void text_room(u8 su) {
    if(su==sprunits) return;
    sprunits=su; zunits=su; zoom_clear(); tlist=1;
    for(u16 i=TEXT2;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
}
static void fit_lines(const struct fit *f) {
    for(u16 i=0;i<192;i++) line[i]=f->line[i];
    for(u16 i=0;i<64;i++) zline[i]=line[128+i]<<5;
    { const u32 *p=(const u32 *)(f->states+76*f->main+12); u32 *q=(u32 *)cram; for(u16 i=32;i;i--) *q++=*p++; } state_now=f->main;
    for(u16 i=0;i<128;i++) livemask[i]=0;
    const u16 *l=f->follow; for(;*l!=0xffff;l++) livemask[*l>>4]|=1<<(*l&15);
    u16 n=0; l=f->live; for(;*l!=0xffff;l+=2) { livemask[l[0]>>4]|=1<<(l[0]&15); u16 *c=&cram[l[1]]; u16 i=0; while(i<n && lives[i].to!=c) i++; if(i==n && n<16) { lives[n].from=&cur[l[0]]; lives[n++].to=c; } } lives[n].to=0;
}
static void new_fit(void) {
    fit_now=fit_want; blend_now=blend; const struct fit *f=fit=&TB->fits[fit_now+(blend_now?0:TB->nfit)]; u16 i; bgn=BGN; card_new=f->ncard!=0;
    fit_lines(f);
    { u32 *d=(u32 *)cur; const u32 *s=(const u32 *)f->ref; for(i=128;i;i--) { *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; }
      d=(u32 *)lutnow; s=(const u32 *)f->lut; for(i=64;i;i--) { *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; }
      s=f->lutw; volatile u32 *p=(volatile u32 *)0x3e0012; for(i=128;i;i--) { *p=*s++; *p=*s++; *p=*s++; *p=*s++; *p=*s++; *p=*s++; *p=*s++; *p=*s++; } }      /* both tables of the background and text at once */
    for(i=0;i<63;i++) spend[i]=1;
    spends=63;
    zline[63]=line[191]<<5; for(i=2032;i<2048;i++) put_lut(i,f->lut[i]);          /* shadows */
    cram[0]=TB->colour[cur[0]&0xfff]; ov_new=1; ov_on=0; cram_new=1; pal_all=1; newkeys=1; valid=0; text_all=1; zoom_clear();
    for(i=0;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
    cq_in=cq_out;
}
/* the console colour nearest to one of the arcade's: line<<4 | place */
static u8 nearest(u16 arc) {
    u16 w=TB->colour[arc&0xfff],best=99; u8 r=1;
    for(u16 i=0;i<56;i++) { if(!(i&15)) continue; u16 c=cram[i],d=0; for(u16 k=1;k<12;k+=4) { s16 x=(s16)((c>>k)&7)-(s16)((w>>k)&7); d+=x<0?-x:x; } if(d<best) { best=d; r=i; } }
    return r;
}
/* the picture before a stage: 40x28 cells of the console's own, made beforehand */
static void card(void) {
    hs[0]=hs[1]=0; vs[0]=vs[1]=0; slides=0; rowdirty[0]=rowdirty[1]=0; edges=0; if(!card_new) return;
    card_new=0; bigjob=1; const u16 n=fit->ncard; const u16 *m=(const u16 *)(fit->card+((u32)n<<5)); u32 s=(u32)fit->card; u16 at=1;
    for(u16 k=n;k;) { u16 w=k>128?128:k; u16 room=(0x20000-(s&0x1ffff))>>5; if(w>room && room) w=room; job(s,w<<4,at<<5,0xffff); s+=(u32)w<<5; at+=w; k-=w; }
    for(u16 r=0;r<28;r++) { u16 *d=amap[r]; for(u16 c=0;c<40;c++) *d++=*m+++1; for(u16 c=40;c<64;c++) *d++=0; }
    amap_at=0; amap_rows=28; amap_new=1; valid=0;
}
/* the cloud tunnel before the boxing matches: up to 76 sprites of one picture, drawn as background. The art is tools/clouds.py's: 7 sizes at 4 places inside a cell. What lies in front
   goes to the front layer, what is under it to the back one, a third is left out */
static u8 clouds(void) {
    if(!fit->nclouds) return 0;
    const volatile u16 *s=SPRLIST; u16 n=0; for(u16 i=0;i<8 && !(s[2]&0x8000);i++,s+=8) if((s[2]&255)==16 && (u16)(s[3]-0x317c)<768) n++;
    return n>=3;
}
AS16 void tunnel(void) {
    const u16 nt=fit->nclouds; const u8 *d=fit->card+((u32)nt<<5); const u16 *of=(const u16 *)(d+32);
    if(card_new) {
        card_new=0; bigjob=1; u32 s=(u32)fit->card; u16 at=1;
        for(u16 k=nt;k;) { u16 w=k>128?128:k; const u16 room=(0x20000-(s&0x1ffff))>>5; if(w>room && room) w=room; if(at<400 && w>400-at) w=400-at; job(s,w<<4,at<<5,0xffff); s+=(u32)w<<5; at+=w; if(at==400) at=1168; k-=w; }
    }
    hs[0]=hs[1]=0; vs[0]=vs[1]=0; slides=0; rowdirty[0]=rowdirty[1]=0; edges=0; valid=0; tun_new=1;
    { const u16 *c=of+28; u16 *q=cram+*c++; for(u16 i=15;i;i--) *++q=*c++; cram_new=1; }        /* a line nothing else here uses */
    u16 *const A=amap[0]; { u32 *q=(u32 *)A; for(u16 i=140;i;i--) { *q++=0; *q++=0; *q++=0; *q++=0; *q++=0; *q++=0; *q++=0; *q++=0; } }
    const volatile u16 *s=SPRLIST;
    for(u16 i=80;i;i--,s+=8) {
        const u16 w2=s[2]; if(w2&0x8000) break;
        if(w2&0x4000 || (w2&255)!=16 || (u16)(s[3]-0x317c)>=768) continue;
        const u16 w0=s[0]; const s16 bot=w0>>8; s16 y=(u8)w0; if(bot<=y || y>=224) continue;
        const u16 z=(u16)d[(s[5]&0x3ff)>>5]<<2; const s16 *b=(const s16 *)(d+of[z]);
        if(bot<224) y=bot-b[3];
        s16 x=(s16)(s[1]&511)-0xb8+b[2]; y=(y+2)&~3; x=(x+2)&~3;
        b=(const s16 *)(d+of[z+((y>>1)&2)+((x>>2)&1)]); s16 r=y>>3,c=x>>3; u16 H=b[0]; const u16 W=b[1]; const u16 *m=(const u16 *)(b+4);
        if(c>=40 || c<=-(s16)W) continue;
        if(r<0) { if(H<=(u16)-r) continue; m+=(u16)-r*W; H+=r; r=0; }
        if(r+H>28) { if(r>=28) continue; H=28-r; }
        u16 l=0,n=W; if(c<0) { l=-c; n-=l; c=0; } if(c+n>40) n=40-c;
        u16 *p=A+(u16)r*40+c; const u16 mm=W-n,pp=40-n; m+=l;
        { const s16 m2=mm*2,p2=pp*2; u16 k,v; H--;       /* each cell: into the front map if that is free, else into the back one */
          __asm__ volatile("1: move.w %7,%2\n2: move.w (%0)+,%3\n beq.s 4f\n tst.w (%1)+\n bne.s 3f\n move.w %3,-2(%1)\n dbra %2,2b\n bra.s 6f\n"
            "3: tst.w 2238(%1)\n bne.s 5f\n move.w %3,2238(%1)\n dbra %2,2b\n bra.s 6f\n"
            "4: addq.l #2,%1\n5: dbra %2,2b\n6: adda.w %5,%0\n adda.w %6,%1\n dbra %4,1b\n"
            :"+a"(m),"+a"(p),"=&d"(k),"=&d"(v),"+d"(H):"d"(m2),"d"(p2),"d"((u16)(n-1)):"cc","memory"); }
    }
}
/* where the arcade is. The same rules as place() in tools/keys.py */
#define PAGE(l) TEXTRAM[0x740+(l)]
static u8 place(void) {
    u16 st=STATE,p=PAGE(0),l=LEVEL; if(l>5) l=5;
    if(st==2) return 1;
    if(st==4) return 0;
    if(st==6) return 2;
    if(st==8) return 3;
    if(st==12) return 17;
    if(p==0x1111) return 4+l;
    if(p==0x0002) return 16;
    return 10+l;
}
/* pictures the arcade shows while it sets a scene up: half made there, and here they would stand longer */
static u8 unmade(void) { u16 a=SEEN(0xd402); return (a&1)==0 || (a==11 && (STEP<2 || STEP==3)); }
static void out_colours(void) { if(!cram_new) return; const u32 *a=(const u32 *)cram; u32 *b=(u32 *)cramout; for(u16 i=8;i;i--) { *b++=*a++; *b++=*a++; *b++=*a++; *b++=*a++; } }
static void build2(void) {
    u8 on=held || (SHOWS && !unmade()); nsat=0; nzcopy=0; njobs=0; jobtiles=0; jsrc=0; want_now=on;
    if(!on) { if(sky) { sky=0; newkeys=1; cram[0]=0; cram_new=1; } out_colours(); screen_was=0; valid=0; slides=0; return; }
    if(!held) fit_want=TB->fitof[place()];
    if(!fit || fit_want!=fit_now || blend!=blend_now) { textmany=0; tun=0; new_fit(); }
    { const u8 c=clouds(); if(c!=tun) { tun=c; card_new=c; valid=0; newkeys=1; sprunits=0; if(c) textmany=0; else new_fit(); } }
    text_room(tun?96:textmany?SPRLESS:SPRUNITS); zoom_skip=fit->nclouds!=0 && clouds();
    { const u8 c=fit_now==TB->fitof[17] && PAGE(0)==0x0200; if(c!=(sky!=0)) { sky=c?8:0; valid=0; newkeys=1; if(!c) { cram[0]=TB->colour[cur[0]&0xfff]; cram_new=1; } } }
    if(newbank()) { valid=0; newkeys=1; }
    if(!screen_was) { screen_was=1; valid=0; text_all=1; card_new=fit->ncard!=0 || tun; }
    const u8 cd=fit->ncard && !held; fg_front=fit_now==TB->fitof[17];
    MARK(3); palettes(); if(nrecol) for(u16 i=0;i<8;i++) if(recol[i]) { text_recol|=1<<i; text_dots[i]|=recol[i]; }
    if(newkeys && nrecol) { nrecol=0; for(u16 i=0;i<192;i++) recol[i]=0; }     /* everything is fetched anew anyway */
    if(sky) { u16 v=TB->colour[cur[64]&0xfff]; if(cram[0]!=v) { cram[0]=v; cram_new=1; } }
    MARK(0x83); const u8 spr=!menu && !cd; if(spr) { MARK(9); zoom_look(SPRLIST); MARK(0x89); }
    MARK(4); if(!cd && !tun) { MARK(11); background(); MARK(0x8b); } MARK(12); text(); MARK(0x8c); MARK(13); text_sprites(); MARK(0x8d); MARK(0x84);
    MARK(5); amap_new=0; if(cd) card(); else if(tun) tunnel(); else { background_done(); recolour(); } MARK(0x85);
    if(nrecol) for(u16 i=0;i<192;i++) recol[i]=0;
    if(spr) { MARK(6); zoom_take(room_left()); MARK(0x86); MARK(7); nsat=zoom_emit(sat,nsat,fg_front?2:3); MARK(0x87); }
    out_colours(); COUNTS;
    if(nsat) sat[nsat-1][1]&=0xff00; else { sat[0][0]=0; sat[0][1]=0; sat[0][2]=0; sat[0][3]=0; }
}
static void build(void) { MARK(2); build2(); MARK(0x82); }
static void show(void) { MARK(10); ready=1; while(ready){} MARK(0x8a); }

/* ---- the menus, in the game's own letters */
#define SND_MOVE 0xb6
#define SND_SET 0xd2            /* the coin */
static void beep(u8 n) { A_SOUND=n; }
/* the game has a plain set of letters, and big round ones of 2x2 cells */
static void small(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; for(;*t;t++) { u8 c=*t; *d++=0x8000|(pal<<9)|(c>='A' && c<='Z'?c-'A'+0x195:c>='0' && c<='9'?c:c=='>'?0x1b6:0); } }
static void big(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; for(;*t;t++,d+=2) { u16 c=0x8104+((*t-'A')<<2)+(pal<<9); d[0]=c; d[1]=c+1; d[64]=c+2; d[65]=c+3; } }
struct option { const char *name; u8 shift,n; const char *v[4]; };     /* v: in the order the switches count */
static const struct option opts[]={
    {"LIVES",3,4,{"5","4","2","3"}},
    {"DIFFICULTY",1,4,{"HARDEST","HARD   ","EASY   ","NORMAL "}},
    {"EXTRA LIFE AT",5,4,{"400000","300000","150000","200000"}},
    {"DEMO SOUND",0,2,{"ON ","OFF"}},
    {"DITHERING",8,2,{"OFF","ON "}},
#ifdef JUMPS
    {"START AT",9,4,{0}},
    {"INVULNERABLE",10,2,{"OFF","ON "}},
#endif
    {"EXIT",15,0,{0}},
};
#define NOPT (sizeof opts/sizeof *opts)
#define OROW(i) (9+2*(i))
static const u8 steps[4]={2,3,1,0};      /* the order to go through the first three in */
#ifdef JUMPS
static u8 jump,safe; static const char *const jumps[]={"STAGE 1 ","STAGE 2 ","STAGE 3 ","STAGE 4 ","STAGE 5 ","STAGE 6 ","BONUS 1 ","BONUS 2 ","ENDING  "};
#define NJUMP 9
/* a version for trying the stages. The arcade program gets a small addition for it, tools/jump.S, and is told what to do through two rows of switches it does not have */
static void jumping(void) { A_PAD(6)=jump; A_PAD(7)=0xfe|safe; }
#define SAFE(o) (o)->shift==10?safe:
#else
#define SAFE(o)
#endif
static u16 opt_value(u16 i) { const struct option *o=&opts[i]; return o->shift==8?blend:SAFE(o) (dip>>o->shift)&(o->n-1); }
static void opt_draw(u16 i,u8 on) {
    const u16 pal=on?4:3; small(OROW(i),6,pal,on?">":" "); small(OROW(i),8,pal,opts[i].name); if(!opts[i].n) return;
#ifdef JUMPS
    if(opts[i].shift==9) { small(OROW(i),25,pal,jumps[jump]); return; }
#endif
    small(OROW(i),25,pal,opts[i].v[opt_value(i)]);
}
static void opt_change(u16 i,s16 d) {
    const struct option *o=&opts[i];
#ifdef JUMPS
    if(o->shift==9) { jump=d>0?(jump==NJUMP-1?0:jump+1):jump?jump-1:NJUMP-1; return; }
    if(o->shift==10) { safe^=1; return; }
#endif
    if(o->shift==8) { blend^=1; return; }
    u16 v=opt_value(i); if(o->n==2) v^=1; else { const u8 *s=steps; u16 k=0; while(s[k]!=v) k++; v=s[(k+d)&3]; }
    dip=(dip&~((o->n-1)<<o->shift))|(v<<o->shift);
}
static void options(void) {
    u16 at=0; held=menu=1; A_RUN=0; fit_want=TB->fitof[1];
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    { const u16 *m=TB->menu; volatile u16 *d=(volatile u16 *)0x2a0000; for(u16 i=0;i<2048;i++) d[i]=*m++; for(u16 i=2048;i<4096;i++) d[i]=0; for(u16 i=0;i<1024;i++) PALRAM[i]=*m++; }
    PAGE(0)=0x1111; PAGE(1)=0; TEXTRAM[0x748]=TEXTRAM[0x749]=0; TEXTRAM[0x74c]=TEXTRAM[0x74d]=0;
    big(5,13,1,"OPTIONS"); for(u16 i=0;i<NOPT;i++) opt_draw(i,i==at);
    pad_new=start_new=0;
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; u16 was=at;
        if(start_new || (at==NOPT-1 && (p&7))) break;
        if(p&0x20) at=at?at-1:NOPT-1; else if(p&0x10) at=at==NOPT-1?0:at+1;
        if(at!=was) { opt_draw(was,0); opt_draw(at,1); beep(SND_MOVE); }
        else if(at<NOPT-1 && (p&0xc7)) { opt_change(at,p&0x80?-1:1); opt_draw(at,1); beep(SND_MOVE); }
    }
    beep(SND_SET); for(u16 i=0;i<20;i++) { build(); show(); }
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    menu=held=0; start_new=pad_new=0; mute=7; A_PAD(4)=dip; build(); show(); build(); show(); A_RUN=1;       /* the arcade starts anew and reads its switches */
}
/* pause: the arcade is told of no more pictures, so it waits at the end of its step and all its clocks stand still */
#define P_ROW 9
#define P_ROWS 8
static void pause_draw(u16 at) {
    big(P_ROW,15,0,"PAUSE"); small(P_ROW+4,15,at==0?7:0,"RESUME");
    small(P_ROW+6,13,at==1?7:0,"DITHERING"); small(P_ROW+6,23,at==1?7:0,blend?"ON ":"OFF");
}
static void pause(void) {
    u8 st=start_new; u16 at=0; COLD static u16 save[P_ROWS][40]; volatile u16 *t=TEXTRAM+P_ROW*64+24; start_new=0;
    if(!PLAYING || !SHOWS) return;
    if(!(st<<1&FLAGS)) return;       /* only for someone who is playing: anyone else's Start is the arcade's, to join in */
    held=1; build(); show(); build(); show();       /* the arcade ends the step it is in */
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) { save[r][c]=t[r*64+c]; t[r*64+c]=0; }
    pad_new=start_new=0; beep(SND_SET); pause_draw(at);
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0;
        if(start_new || (at==0 && (p&7))) break;
        if(p&0x30) { at^=1; beep(SND_MOVE); }
        else if(at==1 && (p&0xc7)) { blend^=1; beep(SND_MOVE); }
        pause_draw(at);
    }
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) t[r*64+c]=save[r][c];
    start_new=pad_new=0; mute=7; held=0;
}

void setup(void) {
    static const u16 regs[]={0x8004,0x8134,0x8238,0x8334,0x8406,0x8578,0x8700,0x8aff,0x8b00,0x8c81,0x8d3d,0x8f02,0x9001,0x9100,0x9200};
    R16(0xa11100)=0x100;
    for(u16 i=0;i<15;i++) VREG=regs[i];
    CTRL=VRAMCMD(0); for(u16 i=0;i<16384;i++) DATAL=0;
    CTRL=0xc0000000; for(u16 i=0;i<32;i++) DATAL=0;
    CTRL=0x40000010; for(u16 i=0;i<20;i++) DATAL=0;
    R8(0xa10009)=0x40; R8(0xa1000b)=0x40;
    blend=blend_now=1; dip=0xfe;       /* switches as they left the factory */
#ifdef JUMPS
    safe=1;
#endif
    for(u16 i=0;i<8;i++) A_PAD(i)=0xff;
    A_PAD(4)=dip; A_PAD(5)=0xff;
    { static const u16 map[7]={0xff40,0x8444,0xc4fe,0xc400,0x3001,0x1d0a,0x3f01}; for(u16 i=0;i<7;i++) A_MAP7(i)=map[i]; }      /* work, tiles; colours, sprites; pads, sound; the access that ends the picture's work: page, address and 1 for a write; the two 512-byte parts of work memory in SEEN; the switches of tile banks and the sprite list */
    for(u16 i=0;i<NJOBS;i++) { jobs[i].k93=0x93; jobs[i].k94=0x94; jobs[i].k95=0x95; jobs[i].k96=0x96; jobs[i].k97=0x97; }
    bgn=BGN; sprunits=zunits=SPRUNITS; zoom_clear(); newkeys=1; text_all=1;
}
void run(void) {
    __asm__ volatile("move.w #0x2000,%sr"); A_RUN=1;
    for(;;) {
        /* once the arcade has done what it does at the end of a picture, its memory says what the next one shows */
        for(u16 n=2500;n && !(A_STATE&0x8000);n--){}
        build(); ready=1; while(ready){}
        if(pad_new) { u8 p=pad_new; pad_new=0; if((p&4) && STATE<8) options();       /* C */ }
        /* only once play has gone on for a while: the press that starts a game is not meant for the menu */
        /* each pad for itself: Start of somebody who joins, or goes on while the count runs (bits 3, 4), is the arcade's */
        { static u8 steady[2]; for(u16 i=0;i<2;i++) { if(PLAYING && (FLAGS&(2<<i))) { if(steady[i]<30) steady[i]++; } else steady[i]=0; if(steady[i]<30) start_new&=~(1<<i); } }
        if(start_new) pause();
    }
}
