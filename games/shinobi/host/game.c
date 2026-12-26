/* SPDX-License-Identifier: GPL-3.0-or-later
   Shinobi on the Mega Drive. The arcade program runs on a 68000 of its own inside the FPGA, at the arcade's 10 MHz, with the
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
#define A_MAP(i) R16(0x3e0054+2*(i))
#define SPRLIST ((const volatile u16 *)0x2f0000)
#define SEEN(a) R16(0x2f0800+((a)&0x3fe))       /* a copy of what the arcade program keeps at fff000-fff1ff and ffd600-ffd7ff */
#define MAPW 0x3c0000UL         /* the console's map, ready to copy: layer<<12 | row<<7 | column<<1. Reading marks it as sent */
#define MISSING ((const volatile u16 *)0x2d0000)
#define TILEW 0x300000UL
#define TEXTW 0x380000UL
#define SPRW 0x3a0000UL
#define TEXTRAM ((volatile u16 *)0x2b0000)
#define PALRAM ((volatile u16 *)0x260000)
#define SLOTOF ((volatile u16 *)0x2c0000)
#define VRAMCMD(a) (0x40000000UL|((u32)((a)&0x3fff)<<16)|((a)>>14))
/* video memory, in tiles: 0 empty, 1-751 background, 752-799 text, 800-1535 sprites, 1536 back layer's map, 1664-1791 text, 1792 front layer's map,
   1920 sprite list, 1944-1951 text, 1984-2047 text. 1944-1951: one full tile and the four of a change of scene, see over() */
#define PLANE_A 0xe000
#define PLANE_B 0xc000
#define SATV 0xf000
#define HSCR 0xf400
#define HELI (BGN-552)       /* in the second boss's scene: 231 tiles of the helicopter's body, 165 of its nose, 151 of its tail */
#define BGN 752
#define TEXT1 24              /* text units with a place of their own among the tables */
#define TEXT2 (TEXT1+6)      /* and these, between background and sprites */
#define SPR0 800
#define SPRUNITS 92             /* of 8 tiles */
#define SPRLESS 52              /* where pages of text borrow the rest */
/* tables made by tools/build.py */
struct gfx { u16 w,h,nt,np; const struct piece *p; u16 bank,src; };
struct piece { s16 y; u16 size,ofs; s16 x; };           /* np of these for each of the four ways round */
struct fit { const u16 *cram; const u8 *line,*lut,*map; const u16 *live,*ref; const u8 *cline; };        /* live: pairs of arcade colour and place in the console's palette */
struct rowof { u16 g; u8 row,pitch,h,more; u16 pad; };  /* a row of a picture, by where it begins in the sprite memory */
struct tables { const struct gfx *gfx; const u16 *look; const struct rowof *rows; const u8 *dots; const struct fit *fits; const u16 *colour; u32 nfit; const u16 (*known)[2]; };
#define TB ((const struct tables *)0x10000)
#define COLD __attribute__((section(".cold")))      /* the 32 KB the 68000 cannot reach with a short address */
#define AS16 __attribute__((always_inline)) static inline

/* what the arcade program is doing */
#define SB(a) ((u8)((a)&1?SEEN(a):SEEN(a)>>8))
#define FLAGS SB(0xf026)        /* 1 no one plays, 2 it is the second player's turn, 4 two players, 8 he died, 10 on his way out, 20 the stage is done */
#define PHASE SB(0xf02f)        /* without players: 0 ranking, 1 title, 2 demo, 3 how the bonus stage is played */
#define MISSION SB(0xd780)
#define STAGE SB(0xd781)        /* 0-3, 4 the boss, 5 the bonus stage */
#define SHOWS (A_STATE&0x20)
static volatile u8 held;                 /* the arcade stands still: a menu is open */

/* ---- work for the next picture, handed to the interrupt */
#define NT (TEXT2+40)           /* text units. The last 40 borrow from the sprites */
struct dma { u8 k93,len0,k94,len1,k95,s0,k96,s1,k97,s2; u16 art,to,go; };      /* a copy, as the words the video chip wants, so that little is left to do when it is made */
#define NJOBS 760
#define DRAWN 145
#define ONCE 140               /* tiles, with 4 for each row of the maps, that one blanking has time for */
COLD static struct dma jobs[NJOBS]; static u16 njobs,jobtiles; static u32 jsrc; static u16 jdst,jlen;     /* jobtiles: tiles in all. jsrc.. where the last copy ends */
u16 sat[80][4]; u16 nsat;
static u32 rowdirty[2];
static s16 hs[2],vs[2];
static u8 bigjob,on_next,shown,want_now; static u8 cram_new; static volatile u8 ready;
static u16 cram[64];
struct cellup { u16 dst,code; };        /* code 0xffff: clear */
#define CELLS 32               /* tiles of text a blanking has time for */
static struct cellup cellq[1024]; static volatile u16 cq_in,cq_out; static u8 cq_full;
u16 stat_late,stat_alloc,stat_defer,stat_big,stat_frames,stat_bgfail,stat_norec,stat_recol,stat_skip,stat_units;
#ifdef TIMED
#define MARK(n) (R16(0x2f1000)=(n))
#define VLOG { u16 w=jobtiles<<4,r=0; for(u16 i=0;i<32;i++) r+=((rowdirty[0]>>i)&1)+((rowdirty[1]>>i)&1); if(ready) { R16(0x2f1020)=w>>4; R16(0x2f1022)=njobs; R16(0x2f1024)=r+maps*100; R16(0x2f1026)=edges; } }
#define COUNTS (R16(0x2f1002)=nobs,R16(0x2f1004)=nobs,R16(0x2f1006)=nsat)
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
static u8 maps; static u8 whole; static u8 waits; static u16 jobat;      /* waits: the arcade waits for this picture, as the maps are read from its memory while they are copied. whole: the title is up, whose pieces must not come apart as they land */
static u16 edges; static s16 colx[2],rowy[2];   /* maps: 1 rows and edges to send, 2 all */

AS16 void dma_go(u32 src,u16 words,u32 cmd) {
    src>>=1;
    CTRL=((0x9300UL|(words&255))<<16)|0x9400|(words>>8);
    CTRL=((0x9500UL|(src&255))<<16)|0x9600|((src>>8)&255);
    VREG=0x9700|((src>>16)&127);
    CTRL=cmd|0x80;
}
AS16 void map_go(u16 at,u16 words,u32 cmd) { F_FIRST=at; dma_go(MAPW+((u32)at<<1),words,cmd); }      /* at: layer<<11 | row<<6 | column */
u16 amap[32][64]; static u16 amap_at; static u8 amap_new,flash,dark;     /* see over() */
static u16 amap_words; static volatile u8 slow,prep;    /* slow: the arcade waits for a late picture: a change of scene is seen step by step. prep: it stands still while the first step of one is made ready */
static u16 amap_to; static u8 split,split_on; static u16 split_at,split_h; static u8 heli_map;        /* heli_map: amap still holds it */
 volatile u16 split_v;     /* see helicopter() */
static u8 mute,menu; static u8 start_t; static volatile u8 start_new,pad_new;     /* what was pressed since the last look, on either pad */
static volatile u8 blend; static u8 blend_now,dip;       /* blend: close colours take turns dot by dot. dip: the arcade's second row of switches, as it reads them */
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
        if(b&0x10) v|=1;        /* A magic, B shuriken and sword, C jump: the arcade's third, first and second */
        if(a&0x10) v|=2;
        if(a&0x20) v|=4;
        out[i]=v; if(b&0x20) start_t|=1<<i; else start_t&=~(1<<i);
    }
    static u8 start_was,pad_was; u8 k=out[0]|out[1]; start_new|=start_t&~start_was; start_was=start_t; pad_new|=k&~pad_was; pad_was=k;
    mute&=k; out[0]&=~mute; out[1]&=~mute;
    if(held) return;
    A_PAD(1)=(u8)~(out[0]&0xf7); A_PAD(3)=(u8)~(out[1]&0xf7);
    A_PAD(0)=(u8)~((start_t&1?0x10:0)|(start_t&2?0x20:0));
}
/* called at the start of vertical blanking */
static void picture2(void);
/* a stage is being played: someone is, he has a life, and neither the way out nor the count at its end has begun */
#define PLAYING (!(FLAGS&0x39) && SB(0xd750) && STAGE<6 && fit_now>=8)
static volatile u8 vbls;        /* pictures the arcade was told of */
void picture(void) { VLOG; MARK(1); pads(); picture2(); if(!held && !waits && !prep) { vbls++; A_VBL=0; } MARK(0x81); }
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
static u16 rowcost(u16 l) { u16 n=0; for(u32 m=rowdirty[l];m;m&=m-1) n+=4; return n; }
static s16 back_h,back_v;      /* how the back layer was last scrolled */
static void picture2(void) {
    VREG=0x8f02;
#ifdef PROBE
    PV(0x100+ready); R16(0x2f1008)=0x200+(rowcost(0)>>2); R16(0x2f100a)=rowcost(1)>>2; R16(0x2f100c)=jobtiles; R16(0x2f1008)=0x300+whole+(maps<<4); R16(0x2f100a)=edges; R16(0x2f100c)=((hs[1]==back_h)<<1)|(vs[1]==back_v); R16(0x2f1008)=0x400; R16(0x2f100a)=TEXTRAM[0x740]; R16(0x2f100c)=TEXTRAM[0x741];
#endif
    waits=0;
    if(split_on) { CTRL=0x40000010; DATA=split_at; }
    if(!ready) { stat_late++; waits=whole|slow; return; }        /* the game is still working on the next picture */
    u8 want=want_now,off=!want || bigjob || !shown;
    if(!off && whole && maps==1 && jobtiles+rowcost(0)+rowcost(1)>ONCE) {
        /* on the title, more than one blanking has time for. A panel that lands goes from the front layer to the back one, so both change at once.
           First the new tiles, to places the old picture does not show, then the back layer, while the front one still covers it, and the rest last */
        const struct dma *j=jobs+jobat; u16 sent=0; stat_skip++; waits=1;
        while(njobs) { u16 n=((j->len1<<8)|j->len0)>>4; if(sent && sent+n>ONCE) return; const u32 *w=(const u32 *)j; if(j->art!=0xffff) F_ART=j->art; CTRL=w[0]; CTRL=w[1]; VREG=(u16)(w[2]>>16); { u32 c=w[3]; CTRL=c; } JOBSTALL((j->len1<<8)|j->len0); sent+=n; jobtiles-=n; njobs--; jobat++; j++; }
        if((rowdirty[1] || edges&12) && hs[1]==back_h && vs[1]==back_v) {
            if(sent && sent+rowcost(1)>ONCE) return;
            sent+=rowcost(1); send_rows(1,off); rowdirty[1]=0; edges&=3;
        }
        PV(5);
        if(sent) return;
        waits=0;
    }
    PV(1);
    stat_frames++;
    if(bigjob || !want) { VREG=0x8134; shown=0; }
    { u32 a=(u32)sat>>1; u16 n=nsat*4; if(!n) { n=4; }
      CTRL=((0x9300UL|(n&255))<<16)|0x9400|(n>>8); CTRL=((0x9500UL|(a&255))<<16)|0x9600|((a>>8)&255); VREG=0x9700|((a>>16)&127); CTRL=VRAMCMD(SATV)|0x80; stall(n*2,off); }
    VREG=dark?0x8c89:0x8c81;   /* the console's own way to halve the light: of everything but what has priority, and here that is the text alone */
    CTRL=0x40000010; DATA=vs[0]; DATA=vs[1]; back_h=hs[1]; back_v=vs[1];
    split_on=split;
    if(split) {         /* each eight lines have their own place from side to side */
        VREG=0x8b02; VREG=0x8aad; VREG=0x8014; VREG=0x8f20; CTRL=0x40000010; DATA=split_at; CTRL=VRAMCMD(HSCR);
        for(u16 i=22;i;i--) DATA=split_h;
        for(u16 i=6;i;i--) DATA=hs[0];
        CTRL=VRAMCMD(HSCR+2); for(u16 i=28;i;i--) DATA=hs[1];
        VREG=0x8f02;
    } else { VREG=0x8004; VREG=0x8aff; VREG=0x8b00; CTRL=VRAMCMD(HSCR); DATA=hs[0]; DATA=hs[1]; }
    if(cram_new) { cram_new=0; CTRL=0xc0000000; const u32 *c=(const u32 *)cram; for(u16 i=0;i<32;i++) DATAL=*c++; }
    const struct dma *j=jobs+jobat; jobat=0;
    for(u16 n=njobs;n;n--,j++) { const u32 *w=(const u32 *)j; if(j->art!=0xffff) F_ART=j->art; CTRL=w[0]; CTRL=w[1]; VREG=(u16)(w[2]>>16); { u32 c=w[3]; CTRL=c; } JOBSTALL((j->len1<<8)|j->len0); }
    PV(2);
    njobs=0; jobtiles=0; jsrc=0;
    if(maps) {
        if(maps==2) { maps=1; map_go(0,2048,VRAMCMD(PLANE_A)); stall(4096,off); map_go(0x800,2048,VRAMCMD(PLANE_B)); stall(4096,off); }
        else { send_rows(1,off); send_rows(0,off); }        /* the back layer first: what moves there from the front is then never gone */
        maps=0;
    }
    if(amap_new) { amap_new=0; { u16 to=amap_to+(amap_at<<7); dma_go((u32)amap[amap_at],amap_words,VRAMCMD(to)); } stall(amap_words*2,off); }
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
    else if(on_next) { on_next=0; VREG=0x8174; }
    if(!want) on_next=0;
    bigjob=0; ready=0;
}

/* ---- colours. A fit is the choice of console colours for one of the game's palette sets */
static const struct fit *fit; static u8 line[192]; static u8 fit_now;
u8 fit_want;     /* 0 title, 1 ranking and menus, 2 the ending, 3-7 the missions' texts and files, 8 bonus stage, 9-22 the stages, 23-27 the bosses. See study/need.py */
u16 sline[64];
COLD static u16 cur[2048];      /* the arcade's palette as this knows it */
COLD static u8 lutnow[2048];    /* each arcade colour's pair of console colours */
static u16 livemask[128]; static u8 recol[192],nrecol; static u8 text_recol;
static u8 pal_all;              /* compare every colour */
AS16 u8 pair(u8 l,u16 c) { u16 i=(l<<11)|((c>>1)&0x700)|(u8)c; if(blend_now) return fit->map[i]; u8 v=fit->map[i>>1]; v=i&1?v&15:v>>4; return v|(v<<4); }
AS16 void put_lut(u16 e,u8 c) { lutnow[e]=c; e<<=4; F_LUT=e|(c&15); F_LUT2=e|(c>>4); }
static struct { const u16 *from; u16 *to; } lives[17];          /* one arcade colour for each place that follows one, those in a place always change together */
static void live_colours(void) { const u16 *t=TB->colour; for(u16 i=0;lives[i].to;i++) *lives[i].to=t[*lives[i].from&0xfff]; cram_new=1; }
/* the game puts a sprite palette into any free place. So the line of console colours for it goes by what is in it, which tools/fit.py looked up for all there are */
static void sprite_palette(u16 r) {
    u16 *c=cur+(r<<4),h=0; const u16 *q=c+1; for(u16 i=0;i<14;i++) h=(u16)((h<<3)|(h>>13))+*q++;
    const u16 (*t)[2]=TB->known; u16 i=h&511,k=64+r; while(t[i][1] && t[i][0]!=h) i=(i+1)&511;
    if(t[i][1]) { u8 l=fit->cline[t[i][1]-1]; if(l!=line[k]) { line[k]=l; sline[r-64]=(u16)l<<13; } }
    u16 e=(r<<4)+1; c++; u8 l=line[k],any=0; for(i=0;i<14;i++,e++) { u8 v=pair(l,*c++); if(v!=lutnow[e]) { put_lut(e,v); any=1; } }
    if(any) { recol[k]=0xff; nrecol=1; }
}
static void palettes(void) {
    u8 live=0; nrecol=0;
    for(u16 w=0;w<8;w++) {
        u16 m=F_PALDIRTY[w],r=w<<4; if(pal_all) m=0xffff;
        for(;m;m>>=1,r++) {
            if(!(m&1)) continue;
            u16 e=r<<4,lm=livemask[r]; const volatile u16 *p=PALRAM+e; u16 *c=cur+e;
            if(r>=64 && r<127) {
                u32 *b=(u32 *)c; const volatile u32 *a=(const volatile u32 *)p; u8 ch=0; for(u16 i=0;i<8;i++) { u32 x=*a++; if(x!=*b) { *b=x; ch=1; } b++; }
                if(ch) { sprite_palette(r); }
                continue;
            }
            for(u16 i=0;i<16;i++,e++,p++,c++) {
                if(!(i&1) && *(const volatile u32 *)p==*(u32 *)c) { i++; e++; p++; c++; continue; }
                u16 x=*p; if(x==*c) continue;
                *c=x;
                if(!e) { cram[0]=TB->colour[x&0xfff]; cram_new=1; if(fit_now!=1) continue; }       /* what lies behind everything */
                if(lm>>i&1) { live=1; continue; }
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
   key: code, + 0x2000 back layer, 0x4000 text. In some places nothing is on the front layer, and it shows the text */
COLD static u16 slkey[BGN];     /* what each place holds, 0xffff nothing */
static u8 sldots[BGN]; static u16 slnext[BGN],slprev[BGN],plhead[128];  /* the places of each palette, in a chain */
COLD static u8 slold[BGN]; COLD static u16 oldq[1024]; static u16 oq_in,oq_out;     /* places whose colours have changed since they were copied. slold: 1 in the queue, 2 in it but no longer meant */
static void unplace(u16 s) { u16 k=slkey[s]; if(k==0xffff) return; u16 n=slnext[s],p=slprev[s]; if(p) slnext[p]=n; else plhead[k&0x4000?(k>>9)&7:(k>>6)&127]=n; if(n) slprev[n]=p; SLOTOF[k]=0; slkey[s]=0xffff; if(slold[s]) slold[s]=2; }
static u8 text_all,tlist; static u8 valid,fg_front,newkeys;

static u8 tight; static u16 used_was[BGN/16+1];  /* what the picture on the screen shows */
static u16 bgn;                 /* how many there are: fewer where big art lies there */
static u16 free_place(void) {   /* the next place nothing in view shows. The FPGA knows which */
    static u16 at=0; u16 s=at,n=bgn;
    if(!tight) { do { if(++s>=bgn) s=1; if(!(s&15) && n>16 && s+16<bgn && (F_USED[s>>4]|used_was[s>>4])==0xffff) { s+=15; n-=15; continue; } if(!((F_USED[s>>4]|used_was[s>>4])>>(s&15)&1)) { at=s; return s; } } while(--n); tight=1; s=at; n=bgn; }
    do { if(++s>=bgn) s=1; if(!(F_USED[s>>4]>>(s&15)&1)) { at=s; return s; } } while(--n);
    return 0;
}
static u8 textplane;
#define DOTS(real) (TB->dots[real])    /* which of the 8 colours a tile has, a bit each */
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
    if((!(key&0x2000) || (!p && fit_now!=1)) && blank(realof(key))) { SLOTOF[key]=0x8000; return; }     /* colour 0 of palette 0 is what lies behind everything. On the ranking's wall it has to be mixed of two, which only a tile can */
    if(njobs>=NJOBS-140 || !(s=free_place())) { stat_bgfail++; SLOTOF[key]=0; return; }
    unplace(s); { u16 n=plhead[p]; slnext[s]=n; slprev[s]=0; if(n) slprev[n]=s; plhead[p]=s; }
    sldots[s]=key&0x2000?DOTS(realof(key)):DOTS(realof(key))&0xfe; slkey[s]=key; SLOTOF[key]=((u16)line[p]<<13)|s;
    tile_job(key,s);
}
static void background(void) {
    u16 how=1;
    for(u16 l=0;l<2;l++) {
        u16 x=(0xc0-TEXTRAM[0x74c+l])&0x3ff,y=TEXTRAM[0x748+l]&0x1ff,pg=TEXTRAM[0x740+l]; if(!l && textplane) x=y=0;
        F_PAGES(l)=pg; colx[l]=x>>3; rowy[l]=y>>3; F_POS(l)=(rowy[l]<<8)|colx[l]; hs[l]=-(s16)x; vs[l]=y&255;
    }
    if(textplane) how|=2;
    if(fg_front) how|=4;
    if(newkeys) { newkeys=0; how|=8; for(u16 i=0;i<BGN;i++) { slkey[i]=0xffff; slold[i]=0; } for(u16 i=0;i<128;i++) plhead[i]=0; oq_in=oq_out=0; }
    F_SCAN=how;
}
static void background_done(void) {     /* the scan ran while other things were looked at */
    while(F_SCAN&1){}
    u16 n=F_MISSES; const volatile u16 *k=MISSING;
    tight=!whole; if(n>300 || !valid) { tight=1; bigjob=1; stat_big++; maps=2; valid=1; } else maps=1;
    while(n--) miss(*k++);
    if(whole) for(u16 i=0;i<BGN/16+1;i++) used_was[i]=F_USED[i];
    rowdirty[0]=F_ROWS(0); rowdirty[1]=F_ROWS(1); edges=F_EDGES;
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

/* ---- text: small sprites of up to 4x2 cells over everything, laid where the letters are */
static u16 tcell[28][40]; COLD static u16 traw[28][40]; static u16 tspot[28][40];  /* tspot: which tile of which unit shows a cell, + 1 */
static u8 trow[28]; static u8 sprunits,textmany;
static void cellput(u16 dst,u16 code) { u16 n=(cq_in+1)&1023; if(n==cq_out) { cq_full=1; return; } cellq[cq_in].dst=dst; cellq[cq_in].code=code; cq_in=n; }
COLD static u16 tvram[NT][8];   /* what each unit's 8 tiles hold, or will once the queue is done */
static u16 tplace(u16 t) { return t<16?1664+(t<<3):t<24?1984-128+(t<<3):t<TEXT2?BGN-TEXT1*8+(t<<3):SPR0+(SPRLESS-TEXT2)*8+(t<<3); }
struct unit { u16 *cell; u16 y,x; u8 w,h,place,pad; };
static struct unit held_by[NT];         /* the unit in each place, cell 0: none */
static u8 tsp[NT],twait[NT]; static u16 tneed[NT];     /* the place of each entry of tsat, and whether its tiles are still to be copied, up to where in the queue */
static u8 tdead[NT];             /* a unit not in use whose tiles are to be taken for unknown */
static void tile_put(u16 t,u16 k,u16 w) { if(tvram[t][k]==w) return; tvram[t][k]=w; cellput((tplace(t)+k)<<5,w?w&0xfff:0xffff); }
/* A change of scene: the arcade covers the screen with text cells of black, ever more or fewer of their dots. That is 1120 cells, so they go on the
   front layer's map, which is then made here in amap: what the FPGA has there, with these cells over it. The magics' flashes go the same way */
#define OVT 1944                /* its tiles: 0 full, for a flash, 1-3 black with holes, 4-7 black */
static const u8 ovof[512]={[0xea]=1,[0xd1]=2,[0xd3]=3,[0xd4]=4};
#define FLASHDOT 1              /* the dot that rectangle is made of */
u16 ovn; static u8 ov_on,ov_new; u16 ovcol,ovrow; static u16 ovv[6],flattr,flcol; static u16 ovtiles[8][16];     /* ovv: the map words */
/* Three layers are to be seen there, and the console has two. So for as long as it lasts the back layer's plane holds what is seen of both: the front
   layer's tile where that has no holes, or nothing behind it. The other plane has the change's cells alone. A tile with holes and something behind it
   stays on the front plane, and has three more made of it, with the change's black dots in them */
#define NHOLE 400
static struct { u8 u,k; u16 w; } hole[NHOLE]; static u16 holes[30];     /* those cells, row by row: number of the tile, place in the row, map word */
#define NUNDER 63
static struct { u16 w[8]; } under[NUNDER]; static u16 nunder,undone;    /* the map words of such a tile: as it is, black, and with the dots. undone: those before it have been made */
static u8 ov_back; static s16 ov_h[2],ov_v[2];       /* ov_back: 1 the back plane holds both, 2 the front layer is back on its own, now the back one follows. ov_h, ov_v: the scrolls it was made for */
static void ov_holes(u16 r,u16 t) {
    u16 i=holes[r],n=holes[r+1]-i; if(!n) return;
    u16 *d=amap[(r+ovrow)&31],o=ovcol,black=ovv[1]; const u16 *w=traw[t]; const u8 *g=ovof,*h=(const u8 *)&hole[i];
    do {
        u16 u=*h++,k=*h++,v=*(const u16 *)h; h+=2; u16 c=(k+o)&63; if(k>39) k=39;
        u16 q=g[w[k]&0x1ff]; if(u<NUNDER) v=*(const u16 *)((const u8 *)under+(u<<4)+q+q); else if(q==1 || q==2) v=black;
        d[c]=v;
    } while(--n);
}
static u8 kind[512];            /* of a text code: 0 to be seen, 5 empty, 0x81-0x84 one of the change's */
static u16 ovtab[512];         /* a map word for each text code, 0 text */
static void ov_row(u16 r,u16 q) {       /* the text's row r on the map's row q below the first */
    u16 *d0=amap[(q+ovrow)&31],*d=d0+ovcol,v=0,n=64-ovcol,m; const u16 *w=traw[r],*g=ovtab; if(n>40) n=40; m=40-n;
    do { v=g[*w++&0x1ff]; *d++=v; } while(--n);
    if(d==d0+64) d=d0;
    while(m) { v=g[*w++&0x1ff]; *d++=v; m--; }
    *d=v; ov_holes(q,r);
}
/* the usual step of a change of scene: cells of it, or empty ones, that turn into others of the two. 2: there are others, for text(). 1: the map has changed */
u32 ov_cells(const volatile u16 *t,u16 *raw,u16 *am,u32 col,const u8 *kind,const u16 *ovv);        /* crt.S. Its low word: cells done, high: there are others */
void ov_fast(const volatile u16 *t,u16 *raw,const u16 *tab,u32 rows); u16 ov_count(const u16 *raw,const u8 *kind); u16 ov_n; volatile u32 ov_text;
static u8 ov_about;      /* ov_about: ovn is not the number, only that it is neither none nor all */
static u8 ov_steps(u16 r,u8 on) {
    static u16 none[64];
    u32 n=ov_cells(TEXTRAM+(r<<6)+24,traw[r],on?amap[(r+ovrow)&31]:none,ovcol<<1,kind,ovv);
    return (n>>16?2:0)|(on && (u16)n?1:0);
}
/* what of the front layer stays on its plane. to: and the back plane's picture is made in amap */
static void ov_under(u8 two) {
    u16 last=0; u8 lu=NUNDER; nunder=undone=0; u16 n=0,fy=vs[0]&7,y=((vs[1]&255)-fy+4)>>3,x0=-hs[0],x1=-hs[1]; s16 bx=((s16)(x1&1023)-(s16)(x0&7)+4)>>3,b0=colx[1];
    ovcol=colx[0]&63; ovrow=rowy[0]&31; if(two) for(u16 i=0;i<2;i++) { ov_h[i]=hs[i]; ov_v[i]=vs[i]; }
    static u8 ac[41],bc[41]; const u8 *dots=TB->dots; u16 pm=fg_front?0x7fff:0xffff;       /* byte places in a row of the two maps */
    for(u16 k=0;k<41;k++) { ac[k]=((k+ovcol)&63)<<1; s16 a=bx+(s16)k; if(a<b0) a=b0; else if(a>b0+40) a=b0+40; bc[k]=(a&63)<<1; }
    #define AT(p,o) (*(__typeof__(p))((u8 *)(p)+(o)))
    for(u16 i=0;i<29;i++,y++) {
        const volatile u16 *f=(const volatile u16 *)(MAPW+(((i+ovrow)&31)<<7)),*b=(const volatile u16 *)(MAPW+0x1000+((y&31)<<7)); u16 *d=amap[(i+ovrow)&31]; const u8 *a=ac,*e=bc; holes[i]=n;
        for(u16 k=0;k<41;k++) {
            u16 c=*a++,v=AT(f,c),w; if(two) { w=AT(b,(u16)*e); e++; }
            if(v&0x7ff) {
                if(two && (!(w&0x7ff) || !(dots[slkey[v&0x7ff]&0x1fff]&1))) w=v&pm;
                else if(n<NHOLE) {
                    if(two) { v&=pm; if(v!=last) { last=v; for(lu=0;lu<nunder && under[lu].w[0]!=v;) lu++; if(lu==nunder && lu<NUNDER) { nunder++; under[lu].w[0]=v; under[lu].w[1]=ovv[1]; } } }
                    hole[n].u=two?lu:NUNDER; hole[n].k=k; hole[n].w=v; n++;
                }
            }
            if(two) AT(d,c)=w;
        }
    }
    holes[29]=n;
}
static void ov_copy(u16 q) { u16 r=(q+ovrow)&31; const volatile u32 *s=(const volatile u32 *)(MAPW+(r<<7)); u32 *d=(u32 *)amap[r]; for(u16 k=4;k;k--) { *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; *d++=*s++; } }
static void unit_drop(u16 p);
static void text(void) {
    static u8 once; if(!once) { once=1; for(u16 i=0;i<512;i++) kind[i]=ovof[i]?0x80|ovof[i]:!i || blank(i)?5:0; }
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; static u32 tpend; static u8 prepd; u32 m=(((u32)b<<16)|a|tpend)&0xfffffff; tpend=0;
    /* the first step of a change: its cells are left alone until the planes and tiles for it are there, or the characters it covers would go before the rest */
    if(text_all) prep=prepd=0;
    else if(prep) { tpend=m; prepd=1; return; }
    else if(prepd) prepd=0;
    else if((ov_on!=1 || ovn==1120) && (m&0x5555555)==0x5555555) {
        const volatile u16 *s=TEXTRAM+24; for(u16 i=40;i;i--) { u8 g=ovof[*s++&0x1ff]; if(g>1) { prep=slow=prepd=1; tpend=m; return; } }
    }
    if(text_all) { m=0xfffffff; tlist=1; ovn=0; ov_on=0;
        { u32 *q=(u32 *)traw; for(u16 i=140;i;i--) { *q++=0; *q++=0; *q++=0; *q++=0; } q=(u32 *)tcell; for(u16 i=140;i;i--) { *q++=0; *q++=0; *q++=0; *q++=0; } }
        for(u16 i=0;i<28;i++) trow[i]=0;
        for(u16 i=0;i<NT;i++) unit_drop(i);
    }
    /* the cells of a palette that has changed are copied again: here some palettes flash all the time, so only those */
    if(text_recol) {
        u8 m8=text_recol; text_recol=0; struct unit *q=held_by;
        for(u16 i=0;i<NT;i++,q++) {
            u16 *v=tvram[i];
            if(!q->cell) { if(!tdead[i]) { tdead[i]=1; for(u16 k=0;k<8;k++) v[k]=0xfffe; } continue; }
            for(u16 k=0;k<8;k++,v++) { u16 w=*v; if(!w || w==0xfffe || !(m8>>((w>>9)&7)&1)) continue; *v=0xfffe; tile_put(i,k,w); }
        }
    }
    if((ov_on==1 || ov_back==1) && m && !text_all) {
        u32 q=m,b=1; for(u16 r=0;r<28;r++,b<<=1) if(trow[r]) q&=~b;
        ov_text=0; ov_fast(TEXTRAM+24,traw[0],ovtab,q); m=(m&~q)|ov_text;
        if(ov_n) { amap_new=1; for(u16 r=0;r<28;r++) if(holes[r]!=holes[r+1] && (q>>r&1)) ov_holes(r,r); if(vs[0]&7) ov_row(27,28); }
    } else ov_n=0;
    { u16 n=ov_n; if(n && n<400) { ovn=500; ov_about=1; } else if(n || ov_about) { ov_about=0; ovn=ov_count(traw[0],kind); } }
    if(m) for(u16 r=0;m;r++,m>>=1) if(m&1) {
        const volatile u16 *s=TEXTRAM+(r<<6)+24,*s0=s+40; u16 *raw=traw[r],*t=tcell[r]; u8 on=ov_on==1,any=ov_steps(r,on); if(!any) continue; if(!(any&2)) s=s0; any&=1;
        u16 *am=amap[(r+ovrow)&31];
        for(u16 c=0;s<s0;raw++,t++,c++) {
            u16 w=*s++; if(w==*raw) continue;
            { u8 o=ovof[*raw&0x1ff],n=ovof[w&0x1ff]; *raw=w; if(o!=n) { if(n) { if(!o) ovn++; } else ovn--; if(on) { u16 k=(c+ovcol)&63; am[k]=n?ovv[n]:0x8000; any=1; } } if(n) w=0; }
            if(!(w&0x1ff) || blank(w&0x1ff)) w=0; else w|=0x8000;
            if(w==*t) continue;
            if(!w) { trow[r]--; tlist=1; } else if(!*t) { trow[r]++; tlist=1; }
            { u16 q=tspot[r][c]; if(q) { q--; tile_put(q>>3,q&7,w); } }
            *t=w;
        }
        if(any) { amap_new=1; am[(40+ovcol)&63]=ovv[kind[traw[r][39]&0x1ff]&7]; ov_holes(r,r); if(r==27) ov_row(27,28); }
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
    static struct unit un[NT]; static u8 keep[NT+4] __attribute__((aligned(4))),done[29*40] __attribute__((aligned(4))); u16 n=0,nt=sprunits==SPRUNITS?TEXT2:NT; struct unit *q=un;
    tlist=0;
    u16 *t=tcell[0]; u8 *d=done; u16 y=128;
    for(u16 r=0;r<28;r++,t+=40,d+=40,y+=8) if(trow[r]) {
        u16 *u=r<27 && trow[r+1]?t+40:0; { u32 *z=(u32 *)d; if(!r || !trow[r-1]) for(u16 i=10;i;i--) *z++=0; else z+=10; for(u16 i=10;i;i--) *z++=0; }
        u16 *p=t,*end=t+40; u8 *e=d;
        while(p<end) {
            if(!*(u32 *)p && p+1<end) { p+=2; e+=2; continue; }
            if(!*p || *e) { p++; e++; continue; }
            u16 w=end-p,h=1; if(w>4) w=4;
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
}
/* ---- the arcade's sprites */
struct ent { u16 g,next,tile; u8 pal,used,done,units; u16 unit; };     /* art held in video memory. done: 1 complete, 2 complete in colours that have changed since */
#define NE 63
#define EP(v) ((struct ent *)(0xffff0000UL|(v)))
#define GP(v) ((const struct gfx *)((const u8 *)TB->gfx+(v)))   /* pictures are named by the offset of their record. The first stands for none */
struct ent ent[NE+4]; static u16 owner[SPRUNITS+1];     /* the last three: the helicopter's */
 COLD u16 head[1600]; static u16 entdone[NE+4]; u8 now;
struct ob { u16 o,g; s16 x,y; u16 pad[2]; u8 pal,flip,hi,wait; u16 e; };     /* a sprite in sight. o: its place in the arcade's list, times 16 */
#define NOB 64
struct ob obs[NOB]; u16 nobs;
struct old { u16 g; s16 x,y; u8 pal,flip; u16 pad[4]; };        /* what each place in the list showed last, for when its new art has to wait */
struct old last[64];
/* crt.S. known: finds each sprite's art and says whether any has to be fetched. emit: writes the console sprites and notes what was shown */
u32 known(void); void emit(u32 top); u8 *gfxbase;

void objects(const u16 *const *looks,const struct rowof *rows); static const u16 *looks[16];
static void kill(struct ent *p) {
    u16 e=(u16)(u32)p,*q=&head[p->g>>4]; while(*q && *q!=e) q=&EP(*q)->next;
    if(*q) *q=p->next;
    for(u16 i=0;i<p->units;i++) owner[p->unit+i]=0;
    p->units=0;
}
static void forget_sprites(void) { for(u16 e=1;e<NE+4;e++) ent[e].units=0; for(u16 i=0;i<1600;i++) head[i]=0; for(u16 i=0;i<SPRUNITS;i++) owner[i]=0; for(u16 i=0;i<64;i++) last[i].g=0; }
static u16 find(u16 g,u8 pal) { u16 e=head[g>>4]; while(e && EP(e)->pal!=pal) e=EP(e)->next; return e; }
static u16 make(u16 g,u8 pal) {
    if(fit_now==24 && GP(g)->nt>=140) {         /* the helicopter's body, nose and tail have a place of their own among the background's tiles, of which this scene needs few */
        u16 k=GP(g)->w==100?1:GP(g)->w==184?2:0; struct ent *p=ent+NE+1+k; if(p->units) kill(p);
        p->g=g; p->pal=pal; p->unit=SPRUNITS; p->units=1; p->tile=k==2?HELI+400:k?HELI+232:HELI; p->used=now; p->done=0; p->next=head[g>>4]; head[g>>4]=(u16)(u32)p; entdone[p-ent]=0; return (u16)(u32)p;
    }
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
AS16 struct old *oldof(const struct ob *o) { return (struct old *)((u8 *)last+o->o); }
static void sprites(void) {
    u16 n=nobs; static u8 turn; u8 waiting; struct ob *o=obs;
    if(nrecol) for(struct ent *p=ent+1;p<ent+NE+4;p++) if(p->units && recol[128+p->pal]) { if(p->done) p->done=2; entdone[p-ent]=0; }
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
            est=0; struct old *q=oldof(o); if(q->g) { u16 e=find(q->g,q->pal); if(e) EP(e)->used=now; }
        }
        o=&obs[k];
        for(u16 i=n;i;i--,o++) {
            if(k++==n) { k=1; o=obs; }
            if(!o->wait) continue;
            if(!o->e) { o->e=find(o->g,o->pal); if(o->e) EP(o->e)->used=now; else if(njobs<NJOBS-1) o->e=make(o->g,o->pal); }
            if(o->e && load(EP(o->e))) { o->wait=0; continue; }
            stat_defer++; struct old *q=oldof(o); o->e=0;
            if(q->g) { u16 e=find(q->g,q->pal); if(e && EP(e)->done) { EP(e)->used=now; o->e=e; o->x+=(s16)(GP(o->g)->w-GP(q->g)->w)>>1; o->y+=(s16)(GP(o->g)->h-GP(q->g)->h); o->g=q->g; o->pal=q->pal; o->flip=q->flip; } }
        }
    }
}
static u8 screen_was; volatile u8 fullpal; volatile u16 bar_top,bar_low;
/* pages of text borrow room from the sprites */
static void text_room(u8 su) {
    if(su==sprunits) return;
    sprunits=su; forget_sprites(); tlist=1;
    for(u16 i=TEXT2;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
}
static void new_fit(void) {
    slow=1;
    fit_now=fit_want; blend_now=blend; bgn=fit_now==24?HELI:BGN; const struct fit *f=fit=&TB->fits[fit_now+(blend_now?0:TB->nfit)]; u16 i;
    for(i=0;i<192;i++) line[i]=f->line[i];
    for(i=0;i<64;i++) { sline[i]=(u16)line[128+i]<<13; cram[i]=f->cram[i]; }
    for(i=0;i<2048;i++) { cur[i]=f->ref[i]; put_lut(i,f->lut[i]); }
    for(i=0;i<128;i++) livemask[i]=0;
    for(const u16 *p=f->live;*p!=0xffff;p+=2) livemask[p[0]>>4]|=1<<(p[0]&15);
    { u16 n=0; for(const u16 *p=f->live;*p!=0xffff;p+=2) { u16 *c=&cram[p[1]]; i=0; while(i<n && lives[i].to!=c) i++; if(i==n && n<16) { lives[n].from=&cur[p[0]]; lives[n++].to=c; } } lives[n].to=0; }
    cram[0]=TB->colour[cur[0]&0xfff]; ov_new=1; ov_on=0; cram_new=1; pal_all=1; newkeys=1; valid=0; text_all=1; forget_sprites();
    for(i=0;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
    cq_in=cq_out;
}
/* the console colour nearest to one of the arcade's: line<<4 | place */
static u8 nearest(u16 arc) {
    u16 w=TB->colour[arc&0xfff],best=99; u8 r=1;
    for(u16 i=0;i<56;i++) { if(!(i&15)) continue; u16 c=cram[i],d=0; for(u16 k=1;k<12;k+=4) { s16 x=(s16)((c>>k)&7)-(s16)((w>>k)&7); d+=x<0?-x:x; } if(d<best) { best=d; r=i; } }
    return r;
}
/* those tiles, 42 a picture, in amap, to places nothing in view shows */
static void ov_tiles(void) {
    static u32 mask[24]; const u32 *from0=(const u32 *)ovtiles; u32 *q=(u32 *)amap,*from=q; u16 to=0,n=0;
    for(u16 i=0;i<24;i++) { u32 m=from0[8+i]; m|=m>>1; m|=m>>2; mask[i]=(m&0x11111111)*15; }
    for(u16 z=42;z && undone<nunder;z--,undone++) {
        u16 *w=under[undone].w; const u32 *m=mask; const volatile u32 *t=(const volatile u32 *)(TILEW+((u32)(slkey[w[0]&0x7ff]&0x1fff)<<5));
        u16 p=(w[0]>>9)&0x30,b=1; for(u16 i=1;i<16;i++) if(!(cram[p+i]&0xeee)) { b=i; break; }
        u32 black=b*0x11111111UL;
        for(u16 g=2;g<5;g++) {
            u16 s=free_place(); if(!s) { w[g]=g==2?w[1]:w[0]; m+=8; continue; }
            unplace(s); w[g]=(w[0]&0xf800)|s;
            for(u16 y=0;y<8;y++,m++) *q++=(t[y]&~*m)|(black&*m);
            if(n && s==to+n) n++; else { if(n) job((u32)from,n<<4,to<<5,0xffff); from=q-8; to=s; n=1; }
        }
    }
    if(n) job((u32)from,n<<4,to<<5,0xffff);
    jsrc=0;
}
static void ov_fill(u16 *d,const u8 *holes,u8 v) { for(u16 y=0;y<8;y++) { u32 x=0; for(u16 i=0;i<8;i++) x=(x<<4)|(holes[y]>>(7-i)&1?v:0); *(u32 *)d=x; d+=2; } }
/* The end of the last boss: two black bars close in on him from above and below, the arcade's endless rectangle again. Whole rows of them go on the
   front layer, and what is left at their edges is covered by sprites */
extern volatile u16 bar_top,bar_low; static u16 bar_t,bar_b;       /* the lines between which the picture is seen */
static void bar_rows(void) {
    u32 x=((u32)ovv[1]<<16)|ovv[1]; s16 y=-(vs[0]&7);
    for(u16 i=0;i<29;i++,y+=8) if(y+8<=(s16)bar_t || y>=(s16)bar_b) { u32 *q=(u32 *)amap[(i+ovrow)&31]; for(u16 k=8;k;k--) { *q++=x; *q++=x; *q++=x; *q++=x; } }
}
static void bar_edges(void) {
    for(u16 k=0;k<2;k++) {
        u16 y=k?bar_b:bar_t-8; if(k?bar_b>=224:bar_t<8) continue;
        for(u16 x=128;x<448 && nsat<80;x+=32) { u16 *s=sat[nsat]; s[0]=y+128; s[1]=0x0c00|(nsat+1); s[2]=ovv[1]; s[3]=x; nsat++; }
    }
}
#define DARKPRI (1UL<<13|1UL<<21|1UL<<24|1UL<<25)       /* where some of the front layer's cells have priority of their own, which the shadow would leave bright: study/darkpri.py */
static void over(void) {
    static const u8 full[8]={255,255,255,255,255,255,255,255},a[8]={0xba,0xab,0xfc,0x57,0x6a,0x55,0xdb,0xb6},b[8]={0x11,0xb4,0x4a,0x2a,0x95,0x28,0x52,0x4d},d[8]={0x02,0x14,0x50,0x0a,0x40,0x16,0x82,0x29};
    u8 bars=bar_top || bar_low; u16 bt=bar_top>>8,bb=bar_low?bar_low&255:224; u8 want=flash?2:ovn || prep?1:dark && (fg_front || (DARKPRI>>fit_now&1))?3:bars?4:0;
    static u8 dim;      /* amap holds the front layer without priority, and it has not changed since */
    if(textplane || maps==2 || rowdirty[0] || (edges&3) || heli_map || want==1 || want==2 || want==4) dim=0;
    static u32 dkpri,dkrows; u8 heli=heli_map || split; if(want) heli_map=0;       /* rows with priority, and those that were sent without it */
    static u8 again,black; u8 dirty=rowdirty[0] || rowdirty[1] || edges || ovcol!=(colx[0]&63) || ovrow!=(rowy[0]&31) || (ov_back==1 && (hs[0]!=ov_h[0] || hs[1]!=ov_h[1] || vs[0]!=ov_v[0] || vs[1]!=ov_v[1])); amap_to=PLANE_A; if(want==1) slow=1;
    if(maps==2 || textplane) { ov_back=0; again=1; }
    if(want!=1 || maps==2 || textplane || heli) prep=0;
    if(textplane) { ov_on=0; amap_new=0; return; }
    if(ov_back==2) { ov_back=0; rowdirty[1]=~0UL; }
    if(want!=1 && ov_back==1) { ov_back=2; rowdirty[1]=0; edges&=3; hs[1]=hs[0]; vs[1]=vs[0]; }
    if(!want) { if(ov_on) { rowdirty[0]|=ov_on==3?dkrows:~0UL; dkrows=0; ov_on=0; amap_new=0; } return; }      /* the FPGA's own map again. The last step in text() asked for amap, whose rows off the screen are old: a jump would bring them into view */
    if(ov_new) {
        ov_new=0; flcol=0xffff; u8 v=nearest(0); { u16 w=0x8000|((u16)(v>>4)<<13)|OVT; ovv[0]=w; ovv[1]=w+4; for(u16 i=2;i<5;i++) ovv[i]=w+i-1; ovv[5]=0x8000; for(u16 i=0;i<512;i++) ovtab[i]=ovof[i]?ovv[ovof[i]]:kind[i]?0x8000:0; }
        v&=15;
        ov_fill(ovtiles[1],a,v); ov_fill(ovtiles[2],b,v); ov_fill(ovtiles[3],d,v); for(u16 i=4;i<8;i++) ov_fill(ovtiles[i],full,v); job((u32)ovtiles[1],112,(OVT+1)<<5,0xffff); jsrc=0;
    }
    if(want==3) {       /* the front layer without its priority, so that it gets dark */
        if(!dim || ov_on!=3) {
            if(!dim) {
                dkpri=0; ovrow=rowy[0]&31;
                for(u16 i=0;i<29;i++) {
                    ov_copy(i); u16 r=(i+ovrow)&31; u32 any=0,*q=(u32 *)amap[r];
                    for(u16 k=8;k;k--) { any|=*q; *q++&=0x7fff7fff; any|=*q; *q++&=0x7fff7fff; any|=*q; *q++&=0x7fff7fff; any|=*q; *q++&=0x7fff7fff; }
                    if(any&0x80008000) dkpri|=1UL<<r;
                }
            }
            u32 s=dkpri|rowdirty[0]; if((edges&3) || maps==2 || heli || (ov_on && ov_on!=3)) s=~0UL;       /* only these differ from what is there */
            if(s) { u16 lo=0,hi=31; while(!(s>>lo&1)) lo++; while(!(s>>hi&1)) hi--; amap_at=lo; amap_words=(hi-lo+1)<<6; amap_new=1; for(u16 r=lo;r<=hi;r++) dkrows|=1UL<<r; }
        }
        dim=1;
    } else if(want==2) {
        u16 c=cur[1024+((flash-1)<<4)+FLASHDOT];
        if(c!=flcol) { flcol=c; u8 v=nearest(c); flattr=0x8000|((u16)(v>>4)<<13)|OVT; ov_fill(ovtiles[0],full,v&15); job((u32)ovtiles[0],16,OVT<<5,0xffff); jsrc=0; ov_on=0; }
        if(ov_on!=2) { u32 x=((u32)flattr<<16)|flattr,*q=(u32 *)amap; for(u16 i=128;i;i--) { *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; } }
        amap_new=1;
    } else if(want==4) {
        if(ov_on!=4 || bt!=bar_t || bb!=bar_b || maps==2 || rowdirty[0] || (edges&3) || ovcol!=(colx[0]&63) || ovrow!=(rowy[0]&31)) {
            ovcol=colx[0]&63; ovrow=rowy[0]&31; bar_t=bt; bar_b=bb; for(u16 i=0;i<29;i++) ov_copy(i);
            bar_rows(); amap_new=1;
        }
    } else if((ovn<1120 || prep) && maps!=2 && !heli && (ov_back!=1 || dirty)) {        /* first the back plane. What is on the front one covers the same until the next picture */
        ov_under(1); ov_back=1; again=1; amap_to=PLANE_B; amap_new=1; hs[1]=hs[0]; vs[1]=vs[0]; rowdirty[1]=0; edges&=3; if(ov_on==1 || ov_on==4) { rowdirty[0]=0; edges=0; }
        if(!nunder) prep=0;
        return;
    } else if((ovn<1120 || prep) && ov_back==1 && undone<nunder) {
        ov_tiles(); if(undone==nunder) prep=0; again=1; amap_new=0; hs[1]=hs[0]; vs[1]=vs[0]; rowdirty[1]=0; edges&=3; if(ov_on==1 || ov_on==4) { rowdirty[0]=0; edges=0; }
        return;
    } else if(prep) {        /* nothing to do */
        prep=0; amap_new=0; if(ov_back==1) { hs[1]=hs[0]; vs[1]=vs[0]; rowdirty[1]=0; edges&=3; }
        if(ov_on==1 || ov_on==4) { rowdirty[0]=0; edges=0; }
        return;
    } else if(ovn==1120) {
        again=1; if(maps!=2 && ov_on==1 && black) amap_new=0;
        else { u32 x=((u32)ovv[1]<<16)|ovv[1],*q=(u32 *)amap; for(u16 i=128;i;i--) { *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; *q++=x; } black=amap_new=1; }
    } else if(ov_on!=1 || again || maps==2 || (dirty && ov_back!=1)) {
        black=again=0; if(ov_back!=1) ov_under(0);
        for(u16 i=0;i<29;i++) ov_row(i<28?i:27,i);
        amap_new=1;
    }
    if(want==1 && bars) { bar_t=bt; bar_b=bb; bar_rows(); amap_new=1; }     /* the change of scene that follows */
    rowdirty[0]=0; edges&=~3; ov_on=want; if(ov_back) { rowdirty[1]=0; edges=0; hs[1]=hs[0]; vs[1]=vs[0]; }
}
/* The helicopter of the second boss is wider than the console can draw on a line with sprites, the more so with the score there. Above the dock the front
   layer is empty, so its body, nose and tail go there, with a scroll of their own down to line 174, where an interrupt sets that of the dock again.
   tools/cut.py cuts all three on the body's grid: the nose is 96 left of it and 19 down, the tail 124 right and 38 down. The rest stay sprites */
#define DOCK 26                 /* the row of the map it begins in */
static void helicopter(void) {
    static const s16 dx[3]={0,-96,124},dy[3]={0,19,38}; static u16 key[3]; static s16 kr; struct ob *h[3]={0,0,0};
    if(fit_now==24 && !ov_on && !flash && !dark && vs[0]==32) {
        u16 i=nobs; for(struct ob *o=obs;i;i--,o++) { const struct gfx *g=GP(o->g); if(g->nt<140 || !o->e || !EP(o->e)->done || o->wait || o->flip) continue; h[g->w==100?1:g->w==184?2:0]=o; }
    }
    struct ob *a=h[0]?h[0]:h[2]; s16 bx=0,by=0;         /* the tail is still there when the body has left */
    if(a) { bx=a->x; by=a->y; if(!h[0]) { bx-=124; by-=38; } if(by>49 || by<-122) a=0; }
    if(!a) { if(split) { split=0; if(!ov_on) { rowdirty[0]|=0x1ffffff; if(!maps) maps=1; } } return; }     /* over() sends all of it otherwise */
    if(h[1] && (!h[0] || h[1]->x!=bx-96 || h[1]->y!=by+19 || h[1]->x<=-100)) h[1]=0;
    if(h[2] && (h[2]->x!=bx+124 || h[2]->y!=by+38)) h[2]=0;
    s16 r=(by+7)>>3; u16 now3[3]; u8 same=heli_map && kr==r;
    for(u16 k=0;k<3;k++) { struct ob *o=h[k]; now3[k]=o?sline[o->pal]+EP(o->e)->tile:0; if(now3[k]!=key[k]) same=0; }
    split_at=(-by)&7; split_h=bx-96; split_v=vs[0];
    if(!split) { amap_new=1; if(maps!=2) rowdirty[0]&=~0x1ffffffUL; }       /* after a magic's flash the whole map is to be sent again: only the dock and the row above it, which shows for two lines, the rest is covered or out of sight, or it takes longer than the blanking has */
    if(!same) {
        heli_map=1; kr=r; { u32 *q=(u32 *)amap; for(u16 i=23*8;i;i--) { *q++=0; *q++=0; *q++=0; *q++=0; } }
        for(u16 k=0;k<3;k++) {
            key[k]=now3[k]; struct ob *o=h[k]; if(!o) continue;
            const struct gfx *g=GP(o->g); const struct piece *p=g->p; u16 lo=0,hi=64; if(h[0]) { if(k==1) hi=12; if(k==2) lo=28; }     /* the body's edges hold what shows of the others */
            for(u16 i=g->np;i;i--,p++) {
                u16 w=((p->size>>10)&3)+1,ht=((p->size>>8)&3)+1,at=now3[k]+p->ofs,x=(u16)(p->x-128+dx[k]+96)>>3; s16 y=((s16)(p->y-128+dy[k])>>3)+r;
                for(u16 cx=0;cx<w;cx++) for(u16 cy=0;cy<ht;cy++,at++) if((u16)(y+cy)<23 && x+cx>=lo && x+cx<hi) amap[y+cy][x+cx]=at;
            }
        }
        amap_new=1;
    }
    if(maps==2 || (rowdirty[0]&0x7fffff) || (edges&3)) amap_new=1;      /* what the FPGA sends of the front layer goes over it */
    if(amap_new) { amap_words=23*64; amap_at=0; }
    split=1;
    for(u16 k=0;k<3;k++) if(h[k]) { struct ob *o=h[k]; struct old *q=oldof(o); q->g=o->g; q->x=o->x; q->y=o->y; q->pal=o->pal; q->flip=o->flip; o->e=0; }
}
/* The arcade gives it another of four palettes each picture, which differ in a faint shimmer and two small lamps. Its art would be fetched again and
   again for that, so here it keeps one of them */
static void one_palette(void) {
    #define METAL(p) ({ const u16 *c_=cur+1024+((u16)(p)<<4); c_[3]==0x9ba && c_[4]==0x7798 && c_[5]==0x7687; })
    static u8 keep; u8 ok=METAL(keep); struct ob *o=obs;
    for(u16 n=nobs;n;n--,o++) if(METAL(o->pal)) { if(!ok) { keep=o->pal; ok=1; } o->pal=keep; }
}
static u8 seen_hud;
#define PAGE(l) TEXTRAM[0x740+(l)]
static u8 scene(void) {         /* which choice of colours. The same rules as key() in study/need.py */
    static const u8 at[5][6]={{9,0,0,10,23,8},{11,12,0,13,24,8},{14,0,15,16,25,8},{17,18,19,0,26,8},{20,21,22,0,27,8}};
    u16 a=PAGE(0),b=PAGE(1); if(!a) return 1;
    u8 f=FLAGS,m=MISSION,s=STAGE;
    if(f&1) { u8 p=PHASE; if(p<2) return p^1; if(p==3) return 8; m=s=0; }
    if(m>4 || s>5) return fit_now;
    if(m==2 && s==2 && TEXTRAM[64+24+16]&0x1ff) seen_hud=1;     /* this stage is on the pages of the files, but has the score above it */
    u8 end=!m && !s && SB(0xd763)==5;
    if(a==0x1100 && !(m==2 && s==2 && seen_hud)) return end?2:3+m;
    if(end && b==0x6655) return 2;
    u8 r=at[m][s]; return r?r:fit_now;
}
static void build2(void) {
    u8 on=held || (SHOWS && (PAGE(0) || PAGE(1))); now++; nsat=0; njobs=0; jobtiles=0; jsrc=0; want_now=on;
    if(!on) { prep=0; screen_was=0; valid=0; seen_hud=0; return; }
    if(!held) fit_want=scene();
    if(!fit || fit_want!=fit_now || blend!=blend_now) { textmany=0; new_fit(); }
    text_room(fit_now==1 || textmany?SPRLESS:SPRUNITS);
    if(!screen_was) { screen_was=1; valid=0; text_all=1; }
    { u8 ff=(1UL<<9|1UL<<11|1UL<<14|1UL<<16|1UL<<20)>>fit_now&1,tp=fit_now==0;      /* measured with study/need.py: where some characters go behind the front layer, and where that layer is empty and shows the text */
      if(ff!=fg_front || tp!=textplane) { fg_front=ff; textplane=tp; valid=0; newkeys=1; text_all=1; } }
    MARK(9); if(menu) nobs=0;
    else for(u8 again=2;again;again--) {        /* after a copy that took most of a picture the arcade's next list can come while this one is read: then once more */
        u8 v=vbls; u16 miss=stat_norec; fullpal=0; bar_top=bar_low=0; objects(looks,TB->rows); if(v==vbls || again==1) break;
        stat_norec=miss;
        for(u16 n=2500;n && !(A_STATE&0x8000);n--){}
    }
    if(menu) { fullpal=0; bar_top=bar_low=0; } MARK(0x89);
    /* a magic's flash: a sprite over everything but the text, of one colour, or one that halves the light of what is behind it. It covers the others */
    flash=dark=0; if(fullpal) { nobs=0; if(fullpal==64) dark=1; else flash=fullpal; }
    for(struct ob *o=obs,*z=obs+nobs-1;nobs && o<z;o++) if(o->g==o[1].g && o->x==o[1].x && o->y==o[1].y && o->flip==o[1].flip) o->g=0;       /* the same picture again, right over it */

    MARK(3); palettes(); if(nrecol) for(u16 i=0;i<8;i++) if(recol[i]) text_recol|=1<<i;
    if(newkeys && nrecol) { nrecol=0; for(u16 i=0;i<192;i++) recol[i]=0; }     /* everything is fetched anew anyway */
    MARK(0x83); MARK(4); MARK(11); background(); MARK(0x8b); if(!textplane) { MARK(12); text(); MARK(0x8c); MARK(13); text_sprites(); MARK(0x8d); } MARK(0x84);
    MARK(5); amap_words=2048; amap_at=0; background_done(); over(); recolour(); MARK(0x85); MARK(6); if(bar_top || bar_low) bar_edges(); if(fit_now==24) one_palette(); sprites(); MARK(0x86);
    if(nrecol) for(u16 i=0;i<192;i++) recol[i]=0;
    MARK(7); if(split || fit_now==24) helicopter(); emit(ov_on==1 && (ov_back==1 || !fg_front || ovn>560)?4:fg_front?2:3);      /* a change of scene covers the characters too. Where the front layer is before them all, from half of it on */
    slow=ovn || ov_back; MARK(0x87); COUNTS;
    if(nsat) sat[nsat-1][1]&=0xff00; else { sat[0][0]=0; sat[0][1]=0; sat[0][2]=0; sat[0][3]=0; }
}
static void build(void) {
    MARK(2); build2();
    MARK(0x82);
}
static void show(void) { MARK(10); ready=1; while(ready){} MARK(0x8a); }

/* ---- the menus, in the game's own letters, and the options on its ranking's wall between the signs of the three magics */
#define SND_MOVE 0xa0           /* those of entering a name */
#define SND_SET 0xa1
static u8 mute;                 /* buttons that closed a menu are no move in the game */
static u8 menu;                 /* the options are open: nothing of the arcade's is in sight */
static void beep(u8 n) { A_SOUND=n; }
static void small(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; for(;*t;t++) *d++=*t==' '?0:0x8000|(pal<<9)|(*t=='-'?0x28:(u8)*t); }        /* its own hyphen is at 28 */
static void large(u16 row,u16 col,u16 pal,const char *t) {     /* the letters of its title, two high and most two wide. It has only these */
    static const struct { u8 c,top,low; } at[]={{'S',0x80,0x8b},{'H',0x82,0x8d},{'I',0x84,0x8f},{'N',0x85,0x90},{'O',0x87,0x92},{'U',0x95,0x9f},{'T',0x97,0xa1},{'A',0x99,0xa3},{'G',0x9b,0xa5},{'E',0x9d,0xa7},{'B',0x89,0}};
    volatile u16 *d=TEXTRAM+row*64+24+col; pal=0x8000|(pal<<9);
    for(;*t;t++) { u16 i=0; while(at[i].c!=*t) i++; u16 a=at[i].top,b=at[i].low;
        d[0]=pal|a; d[64]=pal|(b?b:0x94); if(*t!='I') { d[1]=pal|(a+1); d[65]=pal|(b?b+1:0x93); d++; } d++; }
}
struct option { const char *name; u8 shift,n; const char *v[4]; };     /* v: in the order the switches count */
static const struct option opts[]={
    {"DIFFICULTY",4,4,{"HARDEST","HARD   ","EASY   ","NORMAL "}},
    {"LIVES",2,4,{"240","5  ","2  ","3  "}},
    {"ENEMY BULLETS",6,2,{"FAST","SLOW"}},
    {"MISSION TEXT",7,2,{"ENGLISH ","JAPANESE"}},
    {"DEMO SOUND",1,2,{"ON ","OFF"}},
    {"DITHERING",8,2,{"OFF","ON "}},
    {"EXIT",15,0,{0}},
};
#define NOPT (sizeof opts/sizeof *opts)
#define OROW(i) (7+2*(i)+((i)==NOPT-1?1:0))
static const u8 steps[2][4]={{2,3,1,0},{2,3,1,0}};      /* the order to go through the first two in */
static u16 opt_value(u16 i) { const struct option *o=&opts[i]; return o->shift==8?blend:(dip>>o->shift)&(o->n-1); }
static void opt_draw(u16 i,u8 on) {
    small(OROW(i),i==NOPT-1?18:8,on?1:0,opts[i].name); if(!opts[i].n) return;
    small(OROW(i),23,on?1:0,opts[i].v[opt_value(i)]);
}
static void opt_change(u16 i,s16 d) {
    const struct option *o=&opts[i];
    if(o->shift==8) { blend^=1; return; }
    u16 v=opt_value(i); if(o->n==2) v^=1; else { const u8 *s=steps[i]; u16 k=0; while(s[k]!=v) k++; v=s[(k+d)&3]; }
    dip=(dip&~((o->n-1)<<o->shift))|(v<<o->shift);
}
static const u16 wall[24]={0xa700,0xa701,0xa702,0xa703,0xa704,0xa705,0xa706,0xa707,0xa708,0xa709,0xa70a,0xa70b,0xa70c,0xa70d,0xa70e,0xa70f,0xa710,0xa711,0xa712,0xa713,0xa714,0xa715,0xa716,0xa717};     /* ARCADE: a hole for the three signs' colours there. tools/holes.py says where the converter finds them */
static u16 mod3(u16 i) { while(i>=3) i-=3; return i; }
static void options(void) {
    u16 at=0; held=menu=1; beep(0); A_RUN=0; fit_want=1;
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    for(u16 i=0;i<2048;i++) ((volatile u16 *)0x2a0000)[i]=0;
    PAGE(0)=PAGE(1)=0; TEXTRAM[0x74c]=TEXTRAM[0x74d]=0xc0;
    PALRAM[0]=0x888; PALRAM[1]=0xfff; for(u16 i=9;i<24;i++) if(i&7) PALRAM[i]=0xf;
    for(u16 i=0;i<24;i++) PALRAM[32+i]=wall[i];
    for(u16 i=0;i<9;i++) { static const u16 sign[3]={0x8ae0,0x8ce2,0x88de}; u16 w=sign[mod3(i)]; volatile u16 *d=TEXTRAM+(1+3*i)*64+24+2; for(u16 k=0;k<2;k++,d+=34) { d[0]=w; d[1]=w+1; d[64]=w+6; d[65]=w+7; } }
    large(2,12,2,"SETTINGS"); for(u16 i=0;i<NOPT;i++) opt_draw(i,i==at);
    pad_new=start_new=0;
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; u16 was=at;
        if(start_new || (at==NOPT-1 && (p&7))) break;
        if(p&0x20) at=at?at-1:NOPT-1; else if(p&0x10) at=at==NOPT-1?0:at+1;
        if(at!=was) { opt_draw(was,0); opt_draw(at,1); beep(SND_MOVE); }
        else if(at<NOPT-1 && (p&0xc7)) { opt_change(at,p&0x80?-1:1); opt_draw(at,1); beep(SND_SET); }
    }
    beep(SND_SET); for(u16 i=0;i<20;i++) { build(); show(); }
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    menu=held=0; start_new=pad_new=0; mute=7; A_PAD(4)=dip; build(); show(); beep(0); build(); show(); A_RUN=1;       /* the arcade starts anew and reads its switches */
}

/* pause: the arcade is told of no more pictures, so it waits at the end of its step and all its clocks stand still */
#define P_ROW 8
#define P_ROWS 9
static void pause_draw(u16 at) {
    large(P_ROW,14,2,"SHINOBI"); small(P_ROW+3,17,0,"PAUSE"); small(P_ROW+6,17,at==0?1:0,"RESUME");
    small(P_ROW+8,13,at==1?1:0,"DITHERING"); small(P_ROW+8,23,at==1?1:0,blend?"ON ":"OFF");
}
static void pause(void) {
    u8 st=start_new; u16 at=0; COLD static u16 save[P_ROWS][40]; volatile u16 *t=TEXTRAM+P_ROW*64+24; start_new=0;
    /* only for someone who is playing: anyone else's Start is the arcade's, to join in */
    if(!PLAYING || !SHOWS) return;
    if(!(st&(FLAGS&4?3:1))) return;
    held=1; build(); show(); build(); show();       /* the arcade ends the step it is in */
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) { save[r][c]=t[r*64+c]; t[r*64+c]=0; }
    u16 white=PALRAM[1]; PALRAM[1]=0xfff; pad_new=start_new=0; beep(SND_SET); pause_draw(at);      /* the arcade keeps changing that colour in play */
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0;
        if(start_new || (at==0 && (p&7))) break;
        if(p&0x30) { at^=1; beep(SND_MOVE); }
        else if(at==1 && (p&0xc7)) { blend^=1; beep(SND_SET); }
        pause_draw(at);
    }
    beep(SND_SET);
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) t[r*64+c]=save[r][c];
    PALRAM[1]=white;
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
    blend=blend_now=1; dip=0x7c;       /* switches as they left the factory, with English text. Free play: A_PAD(5) */
    for(u16 i=0;i<8;i++) A_PAD(i)=0xff;
    A_PAD(4)=dip; A_PAD(5)=0;
    { static const u16 map[6]={0xff40,0x8444,0xc4fe,0xff00,0xff81,0x0b18}; for(u16 i=0;i<6;i++) A_MAP(i)=map[i]; }      /* work, tiles; colours, sprites; pads, sound; the access that ends the picture's work: page, address and 1 for a write; the two 512-byte parts of work memory in SEEN */
    R16(0x220000)=0; R16(0x220002)=1;       /* the arcade's two banks of tiles, which this game never changes */
    for(u16 i=0;i<NJOBS;i++) { jobs[i].k93=0x93; jobs[i].k94=0x94; jobs[i].k95=0x95; jobs[i].k96=0x96; jobs[i].k97=0x97; }
    { static const u8 bank[16]={0,0,0,0,0,0,0,3,0,0,0,2,0,1,0,0}; for(u16 i=0;i<16;i++) looks[i]=TB->look+((u32)bank[i]<<16); }
    gfxbase=(u8 *)TB->gfx; sprunits=SPRUNITS; forget_sprites(); newkeys=1; text_all=1;
}
void run(void) {
    __asm__ volatile("move.w #0x2000,%sr"); A_RUN=1;
    for(;;) {
        /* once the arcade has done what it does at the end of a picture, its memory says what the next one shows */
        for(u16 n=2500;n && !(A_STATE&0x8000);n--){}
        build(); ready=1; while(ready){}
        if(pad_new) { u8 p=pad_new; pad_new=0; if((p&4) && (FLAGS&1)) options(); }
        /* only once play has gone on for a while: the press that starts a game is not meant for the menu */
        { static u8 steady; if(PLAYING && !ovn) { if(steady<30) steady++; } else steady=0; if(steady<30) start_new=0; }
        if(start_new) pause();
    }
}
