/* SPDX-License-Identifier: GPL-3.0-or-later
   Wonder Boy III: Monster Lair on the Mega Drive. The arcade program runs on a 68000 of its own inside the FPGA, at the arcade's 10 MHz, with the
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
#define SEEN(a) R16(0x2f0800+((a)&0x800?0x200:0)+((a)&0x1fe))       /* a copy of what the arcade program keeps at ffc000-ffc1ff and ffc800-ffc9ff */
#define MAPW 0x3c0000UL         /* the console's map, ready to copy: layer<<12 | row<<7 | column<<1. Reading marks it as sent */
#define MISSING ((const volatile u16 *)0x2d0000)
#define TILEW 0x300000UL
#define TEXTW 0x380000UL
#define SPRW 0x3a0000UL
#define TEXTRAM ((volatile u16 *)0x2b0000)
#define PALRAM ((volatile u16 *)0x260000)
#define SLOTOF ((volatile u16 *)0x2c0000)
#define VRAMCMD(a) (0x40000000UL|((u32)((a)&0x3fff)<<16)|((a)>>14))
/* video memory, in tiles: 0 empty, 1-751 background, 752-799 text, 800-1535 sprites, 1536 back layer's map, 1664 the score panel's map with its letters
   in the places the map leaves free, 1792 front layer's map, 1920 sprite list, 1944-1951 the panel's letters too, 1952-1979 sideways scroll, 1984-2047 text */
#define PLANE_A 0xe000
#define PLANE_B 0xc000
#define PLANE_W 0xd000
#define SATV 0xf000
#define HSCR 0xf400
#define BGN 752
#define TEXT1 8               /* text units behind the tables */
#define TEXT2 (TEXT1+6)      /* and these, between background and sprites */
#define BARU (TEXT2-1)       /* the last of them is the black bar */
#define SPR0 800
#define SPRUNITS 92             /* of 8 tiles */
#define SPRLESS 52              /* where pages of text borrow the rest */
/* tables made by tools/build.py */
struct gfx { u16 w,h,nt,np; const struct piece *p; u16 bank,src; };
struct piece { s16 y; u16 size,ofs; s16 x; };           /* np of these for each of the four ways round */
struct fit { const u16 *cram; const u8 *line,*lut,*map; const u16 *live,*ref; const u8 *cline; };        /* live: pairs of arcade colour and place in the console's palette */
struct rowof { u16 g; u8 row,pitch,h,more; u16 at; };   /* a row of a picture, by where it begins in the sprite memory */
struct tables { const struct gfx *gfx; const u16 *look; const struct rowof *rows; const u8 *dots; const struct fit *fits; const u16 *colour; u32 nfit; const u16 (*known)[2]; };
#define TB ((const struct tables *)0x10000)
#define COLD __attribute__((section(".cold")))      /* the 32 KB the 68000 cannot reach with a short address */
#define AS16 __attribute__((always_inline)) static inline

/* what the arcade program is doing */
#define ROUND (SEEN(0xc912)>>8) /* 0-13, 14 the ending */
#define PART (SEEN(0xc910)>>8)  /* 80 the flying part, 40 its boss */
#define GAME (SEEN(0xc90e)&0xff)        /* 1 a game is on, 2 someone is asked to join or to go on, 40 the round may be chosen */
#define ALIVE (SEEN(0xc03e)>>8) /* 4 the first player, 8 the second */
#define TITLE 0
#define SELECT 29
#define ENDING 30
#define SHOWS (A_STATE&0x20)
static volatile u8 held;                 /* the arcade stands still: a menu is open */

/* ---- work for the next picture, handed to the interrupt */
#define NT (TEXT2+40)           /* text units. The last 40 borrow from the sprites */
struct dma { u8 k93,len0,k94,len1,k95,s0,k96,s1,k97,s2; u16 art,to,go; };      /* a copy, as the words the video chip wants, so that little is left to do when it is made */
#define NJOBS 760
COLD static struct dma jobs[NJOBS]; static u16 njobs,jobtiles; static u32 jsrc; static u16 jdst,jlen;     /* jobtiles: tiles in all. jsrc.. where the last copy ends */
u16 sat[80][4]; u16 nsat;
static u32 rowdirty[2];
static s16 hs[2],vs[2];
static u8 bigjob,on_next,shown,want_now; static u8 cram_new; static volatile u8 ready;
static u16 cram[64];
struct cellup { u16 dst,code; };        /* code 0xffff: clear */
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
static u8 maps;
static u16 edges; static s16 colx[2],rowy[2];   /* maps: 1 rows and edges to send, 2 all */

AS16 void dma_go(u32 src,u16 words,u32 cmd) {
    src>>=1;
    CTRL=((0x9300UL|(words&255))<<16)|0x9400|(words>>8);
    CTRL=((0x9500UL|(src&255))<<16)|0x9600|((src>>8)&255);
    VREG=0x9700|((src>>16)&127);
    CTRL=cmd|0x80;
}
AS16 void map_go(u16 at,u16 words,u32 cmd) { F_FIRST=at; dma_go(MAPW+((u32)at<<1),words,cmd); }      /* at: layer<<11 | row<<6 | column */
/* The score panel: rows 0-5 of the arcade's text, and the black bar at the right, go on the console's window, which takes the place of the front layer there.
   Where the panel leaves gaps, the back layer shows the front layer's cells in its first six rows (zone), scrolled as those are */
#define HUDP 96
static u16 wmap[6][40]; static u8 wdirty; static u8 win,win_now,bars,wbar_new; static u16 wbar;
static u16 hudat[HUDP],hudkey[HUDP]; static u8 huduse[HUDP],hudcell[6][40]; 
static u8 zone,zone_n,zone_send,zone_y0,zone_y1; static u32 zone_rows;
COLD static struct { u32 to; u16 w; } gap[98]; static u16 ngap,gap_f,gap_d; static u8 gap_send;     /* where the front layer is empty beside the panel: the back layer's own cell from about the same spot */
static u8 mute,menu; static u8 start_t; static volatile u8 start_new,pad_new;     /* what was pressed since the last look, on either pad */
static volatile u8 blend; static u8 blend_now,dip;       /* blend: close colours take turns dot by dot. dip: the arcade's second row of switches, as it reads them */
static u8 autofire;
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
        if(a&0x10) v|=2;        /* B: fire */
        if((b&0x10) || (a&0x20)) v|=4;  /* A or C: jump */
        if(a&0x20) v|=1;        /* C, for the menus. The arcade does not look here */
        out[i]=v; if(b&0x20) start_t|=1<<i; else start_t&=~(1<<i);
    }
    static u8 start_was,pad_was; u8 k=out[0]|out[1]; start_new|=start_t&~start_was; start_was=start_t; pad_new|=k&~pad_was; pad_was=k;
    mute&=k; out[0]&=~mute; out[1]&=~mute;
    if(held) return;
    A_PAD(1)=(u8)~((out[0]&0xf6)|autofire); A_PAD(3)=(u8)~(out[1]&0xf6);
    A_PAD(0)=(u8)~((start_t&1?0x10:0)|(start_t&2?0x20:0));
}
/* called at the start of vertical blanking */
static void picture2(void);
/* in a round: the word at the bottom is ROUND, and the picture is shown */
#define INROUND ((TEXTRAM[27*64+24+16]&0x1ff)==0x92)
#define PLAYING ((GAME&1) && INROUND && ROUND<14 && (ALIVE&12))
void picture(void) { VLOG; MARK(1); pads(); picture2(); if(!held) A_VBL=0; MARK(0x81); }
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
    VREG=0x8f02;
    if(!ready) { stat_late++; return; }        /* the game is still working on the next picture */
    u8 want=want_now,off=!want || bigjob || !shown;
    PV(1);
    stat_frames++;
    if(bigjob || !want) { VREG=0x8134; shown=0; }
    { u32 a=(u32)sat>>1; u16 n=nsat*4; if(!n) { n=4; }
      CTRL=((0x9300UL|(n&255))<<16)|0x9400|(n>>8); CTRL=((0x9500UL|(a&255))<<16)|0x9600|((a>>8)&255); VREG=0x9700|((a>>16)&127); CTRL=VRAMCMD(SATV)|0x80; stall(n*2,off); }
    CTRL=0x40000010; DATA=vs[0]; DATA=vs[1];
    { u32 h=((u32)(u16)hs[0]<<16)|(u16)hs[0],b=((u32)(u16)hs[1]<<16)|(u16)hs[1]; VREG=0x8f20; CTRL=VRAMCMD(HSCR); for(u16 i=14;i;i--) DATAL=h;
      CTRL=VRAMCMD(HSCR+2); if(!zone) h=b; for(u16 i=3;i;i--) DATAL=h; for(u16 i=11;i;i--) DATAL=b; VREG=0x8f02; }
    if(win!=win_now) { win_now=win; VREG=win&1?0x9206:0x9200; VREG=win&2?0x9193:0x9100; }
    if(cram_new) { cram_new=0; CTRL=0xc0000000; const u32 *c=(const u32 *)cram; for(u16 i=0;i<32;i++) DATAL=*c++; }
    const struct dma *j=jobs;
    for(u16 n=njobs;n;n--,j++) { const u32 *w=(const u32 *)j; if(j->art!=0xffff) F_ART=j->art; CTRL=w[0]; CTRL=w[1]; VREG=(u16)(w[2]>>16); { u32 c=w[3]; CTRL=c; } JOBSTALL((j->len1<<8)|j->len0); }
    PV(2);
    njobs=0; jobtiles=0; jsrc=0;
    if(maps) {
        if(maps==2) { maps=1; map_go(0,2048,VRAMCMD(PLANE_A)); stall(4096,off); map_go(0x800,2048,VRAMCMD(PLANE_B)); stall(4096,off); }
        else { send_rows(1,off); send_rows(0,off); }        /* the back layer first: what moves there from the front is then never gone */
        maps=0;
        if(zone_send) { zone_send=0; for(u16 i=0;i<zone_n;i++) map_go(((zone_y0+i)&31)<<6,64,VRAMCMD(PLANE_B+(((zone_y1+i)&31)<<7))); stall((u16)zone_n<<7,off); }
        if(gap_send) { gap_send=0; for(u16 i=0;i<ngap;i++) { CTRL=gap[i].to; DATA=gap[i].w; } }
    }
    PV(3);
    u16 room=off?512:32;
    while(cq_out!=cq_in && room--) {
        struct cellup *c=&cellq[cq_out]; CTRL=VRAMCMD(c->dst);
        if(c->code==0xffff) for(u16 k=0;k<8;k++) DATAL=0;
        else { const volatile u32 *s=(const volatile u32 *)(TEXTW+((u32)c->code<<5)); DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s++; DATAL=*s; }
        cq_out=(cq_out+1)&1023;
    }
    PV(4);
    if(cq_out==cq_in) {         /* the panel's map, once the letters it names are there */
        for(u16 r=0;wdirty;r++) if(wdirty>>r&1) { wdirty&=~(1<<r); const u32 *q=(const u32 *)wmap[r]; CTRL=VRAMCMD(PLANE_W+(r<<7)); for(u16 i=20;i;i--) DATAL=*q++; }
        if(wbar_new) { wbar_new=0; u32 v=((u32)wbar<<16)|wbar; for(u16 r=6,d=PLANE_W+6*128+76;r<28;r++,d+=128) { CTRL=VRAMCMD(d); DATAL=v; } }
    }
    if(!bigjob && want && !shown) { shown=1; if(R8(0xc00008)>=224 || R8(0xc00008)<4) VREG=0x8174; else on_next=1; }
    else if(on_next) { on_next=0; VREG=0x8174; }
    if(!want) on_next=0;
    bigjob=0; ready=0;
}

/* ---- colours. A fit is the choice of console colours for one of the game's palette sets */
static const struct fit *fit; static u8 line[192]; static u8 fit_now;
u8 fit_want;     /* 0 title, 1-14 the rounds, 15-28 their flying parts, 29 choosing the players, ranking and names, 30 the ending: tools/keys.py */
u16 sline[64];
COLD static u16 cur[2048];      /* the arcade's palette as this knows it */
COLD static u8 lutnow[2048];    /* each arcade colour's pair of console colours */
static u16 livemask[128]; static u8 recol[192],nrecol; static u8 text_recol;
static u8 pal_all;              /* compare every colour */
AS16 u8 pair(u8 l,u16 c) { u16 i=(l<<12)|(c&0xfff); if(blend_now) return fit->map[i]; u8 v=fit->map[i>>1]; v=i&1?v&15:v>>4; return v|(v<<4); }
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

static u16 free_place(void) {   /* the next place nothing in view shows. The FPGA knows which */
    static u16 at=0; u16 s=at,n=BGN;
    do { if(++s>=BGN) s=1; if(!(F_USED[s>>4]>>(s&15)&1)) { at=s; return s; } } while(--n);
    return 0;
}
static u8 textplane;
#define DOTS(real) (TB->dots[real])    /* which of the 8 colours a tile has, a bit each */
AS16 u8 blank(u16 real) { return !(DOTS(real)&0xfe); }
AS16 u16 realof(u16 key) { return key&0x4000?key&0x1ff:key&0x1fff; }
#define SWAB(x) ({ u16 v_=(x); __asm__("rol.w #8,%0":"+d"(v_)::"cc"); v_; })
AS16 void job(u32 src,u16 words,u16 dst,u16 art) {      /* the bytes between, 93 to 97, are always there */
    struct dma *j=&jobs[njobs++]; u32 v=((u32)SWAB(words)<<16)|SWAB((u16)(src>>1));
    __asm__ volatile("movep.l %0,1(%1)"::"d"(v),"a"(j):"memory"); j->s2=(u16)(src>>16)>>1;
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
    if(!(key&0x2000) && blank(realof(key))) { SLOTOF[key]=0x8000; return; }     /* the back layer's colour 0 is what lies behind everything, and that is a colour like any other */
    if(njobs>=NJOBS-140 || !(s=free_place())) { stat_bgfail++; SLOTOF[key]=0; return; }
    unplace(s); { u16 n=plhead[p]; slnext[s]=n; slprev[s]=0; if(n) slprev[n]=s; plhead[p]=s; }
    sldots[s]=key&0x2000?DOTS(realof(key)):DOTS(realof(key))&0xfe; slkey[s]=key; SLOTOF[key]=((u16)line[p]<<13)|s;
    tile_job(key,s);
}
/* The arcade covers 16 dots at each side. What lies there is right, except where a platform part ends: there the next one's first columns stand at the right.
   So the picture moves over as the end comes near, up to 16 dots, and ends where the arcade's does */
u16 over;
static void move_over(void) {
    over=0; if(bars || fit_now<1 || fit_now>14) return;
    u16 end=SEEN(0xc05c); if(end<1000 || (u16)(end+8-SEEN(0xc01a))>48) return;        /* c05c: where the part ends, c01a: how far it is */
    u16 left=(end-((0xc0-TEXTRAM[0x74c])&0x3ff))&0x3ff; if(left<16) over=16-left; else if(left>0x3f0) over=16;
}
static void background(void) {
    u16 how=1;
    for(u16 l=0;l<2;l++) {
        u16 x=(0xc0-TEXTRAM[0x74c+l]-over)&0x3ff,y=TEXTRAM[0x748+l]&0x1ff,pg=TEXTRAM[0x740+l]; if(!l && textplane) x=y=0;
        F_PAGES(l)=pg; colx[l]=x>>3; rowy[l]=y>>3; F_POS(l)=(rowy[l]<<8)|colx[l]; hs[l]=-(s16)x; vs[l]=y&255;
    }
    if(textplane) how|=2;
    if(fg_front) how|=4;
    if(newkeys) { newkeys=0; how|=8; for(u16 i=0;i<BGN;i++) { slkey[i]=0xffff; slold[i]=0; } for(u16 i=0;i<128;i++) plhead[i]=0; oq_in=oq_out=0; }
    F_SCAN=how;
}
static void gaps(void) {       /* also when either layer has moved by a column: the FPGA tells of columns only where they differ */
    static const u8 cols[]={0,1,2,3,4,19,20,21,22,23,37,38,39,40}; u16 f=-(u16)hs[0],b=-(u16)hs[1],d=b-(f&7)+4; if(!zone_send && f>>3==gap_f && d>>3==gap_d) return;
    gap_f=f>>3; gap_d=d>>3; ngap=0; gap_send=1;
    for(u16 i=0;i<zone_n;i++) {
        const volatile u16 *p=(const volatile u16 *)(MAPW+(((zone_y0+i)&31)<<7)),*q=(const volatile u16 *)(MAPW+0x1000+(((zone_y1+i)&31)<<7)); u16 to=PLANE_B+(((zone_y1+i)&31)<<7);
        for(u16 k=0;k<sizeof cols;k++) { u16 c=((f>>3)+cols[k])&63; if(p[c]&0x7ff) continue; u16 w=q[((d>>3)+cols[k])&63]; gap[ngap].to=VRAMCMD(to+(c<<1)); gap[ngap++].w=w; }
    }
}
static void background_done(void) {     /* the scan ran while other things were looked at */
    while(F_SCAN&1){}
    u16 n=F_MISSES; const volatile u16 *k=MISSING;
    if(n>300 || !valid) { bigjob=1; stat_big++; maps=2; valid=1; } else maps=1;
    while(n--) miss(*k++);
    rowdirty[0]=F_ROWS(0); rowdirty[1]=F_ROWS(1); edges=F_EDGES;
    { u8 y0=rowy[0]&31,y1=rowy[1]&31; u32 z=0,a=0;
      zone_n=6; if(zone && (vs[1]&7)) {      /* scrolled up or down by part of a cell: a seventh row shows at the panel's lower edge. Taken over too when the front layer covers all of it below the panel */
        const volatile u16 *p=(const volatile u16 *)(MAPW+(((y0+6)&31)<<7)); u16 c=colx[0]&63,i=41; while(i && (p[c]&0x7ff)) { c=(c+1)&63; i--; } if(!i) zone_n=7; }
      if(zone) for(u16 i=0;i<zone_n;i++) { z|=1UL<<((y1+i)&31); a|=1UL<<((y0+i)&31); }
      if(z && (maps==2 || edges || ((rowdirty[0]&a)|(rowdirty[1]&z)) || z!=zone_rows || y0!=zone_y0)) zone_send=1;
      rowdirty[1]=(rowdirty[1]|(zone_rows&~z))&~z; zone_rows=z; zone_y0=y0; zone_y1=y1; if(z) gaps(); }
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
static u16 tplace(u16 t) { return t<TEXT1?1984+(t<<3):t<TEXT2?BGN-TEXT1*8+(t<<3):SPR0+(SPRLESS-TEXT2)*8+(t<<3); }
static void tile_put(u16 t,u16 k,u16 w) { if(tvram[t][k]==w) return; tvram[t][k]=w; cellput((tplace(t)+k)<<5,w?w&0xfff:0xffff); }
/* one cell of the panel. Equal letters share a place; one that has come free is taken again as late as can be, as the picture on the screen may still show it */
static u16 hud_place(u16 w) {
    static u8 at; u16 k=w&0xfff; u8 p=0; static u8 was; if(hudkey[was]==k) p=was+1; else { const u16 *q=hudkey; for(u16 i=HUDP;i;i--) if(*q++==k) { p=q-hudkey; break; } }
    if(!p) {
        u16 n=HUDP; do { if(++at>=HUDP) at=0; if(!huduse[at]) break; } while(--n);
        if(!n) { stat_bgfail++; return 0; }
        hudkey[at]=k; p=at+1; cellput(hudat[at]<<5,k);
    }
    was=p-1; huduse[was]++; return p;
}
#define BARCODE 0xd3    /* the arcade's black cell */
static void hud_row(u16 r,const volatile u16 *s) {
    u16 *raw=traw[r],*o=wmap[r]; u8 *h=hudcell[r];
    for(u16 c=0;c<40;c++,s++,raw++,o++,h++) {
        u16 w=*s; if(c<2 || c>37) w=bars?BARCODE:0;
        if(w==*raw && !text_all) continue;
        *raw=w; if(!(w&0x1ff) || blank(w&0x1ff)) w=0;
        u16 p=w?hud_place(w):0; if(*h) huduse[*h-1]--;
        *h=p; w=p?0x8000|((u16)line[0]<<13)|hudat[p-1]:0; if(w!=*o || text_all) { *o=w; wdirty|=1<<r; }
    }
}
static void hud_new(void) { for(u16 i=0;i<HUDP;i++) { hudkey[i]=0xffff; huduse[i]=0; } for(u16 r=0;r<6;r++) for(u16 c=0;c<40;c++) hudcell[r][c]=0; }
static void text(void) {
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; u32 m=((u32)b<<16)|a;
    if(text_all) { m=0xfffffff; tlist=1; }
    if(text_recol) { text_recol=0; for(u16 i=0;i<NT;i++) for(u16 k=0;k<8;k++) { u16 w=tvram[i][k]; tvram[i][k]=0xfffe; if(w && w!=0xfffe) tile_put(i,k,w); } for(u16 i=0;i<HUDP;i++) if(hudkey[i]!=0xffff) cellput(hudat[i]<<5,hudkey[i]); }
    if(text_all && win) {
        hud_new(); if(bars) { u16 p=hud_place(BARCODE); wbar=0x8000|((u16)line[0]<<13)|hudat[p-1]; wbar_new=1; for(u16 k=0;k<8;k++) tile_put(BARU,k,0x8000|BARCODE); }
    }
    if(m&0xfffffff) for(u16 r=0;r<28;r++) if(m>>r&1) {
        const volatile u16 *s=TEXTRAM+(r<<6)+24; u16 *raw=traw[r],*t=tcell[r];
        if(win && r<6) { hud_row(r,s); if(text_all) { for(u16 c=0;c<40;c++) { t[c]=0; tspot[r][c]=0; } trow[r]=0; } continue; }
        s+=2; raw+=2; t+=2;
        for(u16 c=2;c<38;raw++,t++,c++) {       /* the bars at the sides are not letters */
            u16 w=*s++; if(w==*raw && !text_all) continue;
            *raw=w; if(!(w&0x1ff) || blank(w&0x1ff)) w=0; else w|=0x8000;
            if(w==*t) continue;
            if(!w) { trow[r]--; tlist=1; } else if(!*t) { trow[r]++; tlist=1; }
            { u16 q=tspot[r][c]; if(q) { q--; tile_put(q>>3,q&7,w); } }
            *t=w;
        }
    }
    text_all=0;
}
/* where the front layer shows the text itself, the bars at the sides are taken out of the arcade's memory or put back */
static void side_cells(void) {
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; u32 m=((u32)b<<16)|a; if(text_all) { m=0xfffffff; text_all=0; } if(menu) return;
    u16 from=bars?0:BARCODE,to=bars?BARCODE:0;
    if(m&0xfffffff) for(u16 r=0;r<28;r++) if(m>>r&1) { static const u8 at[4]={0,1,38,39}; volatile u16 *s=TEXTRAM+(r<<6)+24; for(u16 i=0;i<4;i++) if(s[at[i]]==from) s[at[i]]=to; }
}
/* many new letters at once, as when a box comes up, take several pictures to copy, 32 each. A unit is not shown before its own are there: tend is where the queue has to be by then */
#define PERPIC 32
static u16 tend[NT]; static u8 tunit[NT],tpend;
static u8 coming(u16 p) { if(cq_full) return 1; u16 o=cq_out,d=(tend[p]-o)&1023; return d>PERPIC && d<=((cq_in-o)&1023); }
static u16 tsat[NT][4]; static u16 ntsat;       /* the units as console sprites, remade only when their shapes change */
struct unit { u16 *cell; u16 y,x; u8 w,h,place,pad; };
static struct unit held_by[NT];         /* the unit in each place, cell 0: none */
#define SPOT(c) ((u16 *)((u8 *)(c)+((u8 *)tspot-(u8 *)tcell)))
static void unit_drop(u16 p) {
    struct unit *q=&held_by[p]; if(!q->cell || p==BARU) return;
    u16 *z=SPOT(q->cell); for(u16 x=q->w;x;x--,z++) { z[0]=0; if(q->h==2) z[40]=0; }
    q->cell=0;
}
static void text_lay(void) {
    static struct unit un[NT]; static u8 keep[NT+4] __attribute__((aligned(4))),done[29*40] __attribute__((aligned(4))); u16 n=0,nt=sprunits==SPRUNITS?BARU:NT; struct unit *q=un;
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
    stat_units=n; textmany=n>=TEXT2;
    /* a unit that is still there keeps its place, and its tiles are right already */
    { u32 *z=(u32 *)keep; for(u16 i=NT/4+1;i;i--) *z++=0; }
    q=un; for(u16 i=n;i;i--,q++) {
        u16 p=*SPOT(q->cell); q->place=0xff; if(!p || ((p-1)&7)) continue;
        p=(p-1)>>3; struct unit *o=&held_by[p]; if(p<nt && !keep[p] && o->cell==q->cell && *(u16 *)&o->w==*(u16 *)&q->w) { keep[p]=1; q->place=p; }
    }
    for(u16 p=0;p<nt;p++) if(!keep[p] && held_by[p].cell) unit_drop(p);
    held_by[BARU].cell=(u16 *)tcell;       /* never free */
    ntsat=0; u16 j=0,(*o)[4]=tsat,attr=0x8000|((u16)line[0]<<13); q=un;
    for(u16 i=n;i;i--,q++) {
        u16 p=q->place,w=q->w,h=q->h;
        if(p==0xff) {
            while(j<nt && held_by[j].cell) j++;
            if(j==nt) continue;
            p=j; held_by[p]=*q; u16 *c=q->cell,*z=SPOT(c),k=p<<3;
            for(u16 x=w;x;x--,z++,c++) { z[0]=k+1; tile_put(p,k&7,c[0]); k++; if(h==2) { z[40]=k+1; tile_put(p,k&7,c[40]); k++; } }
            tend[p]=cq_in; tpend=1;
        }
        tunit[ntsat]=p;
        (*o)[0]=q->y; (*o)[1]=((w-1)<<10)|((h-1)<<8); (*o)[2]=attr|tplace(p); (*o)[3]=q->x; o++; ntsat++;
    }
}
static void text_sprites(void) {
    if(tlist) text_lay();
    const u32 *t=(const u32 *)tsat; u32 *s=(u32 *)sat[nsat]; u16 n=nsat;
    if(win && bars) for(u16 y=128+48;y<128+224 && n<80;y+=32) { u16 *q=(u16 *)s; q[0]=y; q[1]=(y<128+208?0x700:0x500)|++n; q[2]=0x8000|((u16)line[0]<<13)|tplace(BARU); q[3]=128; s+=2; }
    if(tpend) { tpend=0; for(u16 i=0;i<ntsat && n<80;i++,t+=2) { if(coming(tunit[i])) { tpend=1; continue; } *s++=t[0]|(u16)++n; *s++=t[1]; } }
    else for(u16 i=ntsat;i && n<80;i--) { *s++=*t++|(u16)++n; *s++=*t++; }
    nsat=n;
}
/* ---- the arcade's sprites */
struct ent { u16 g,next,tile; u8 pal,used,done,units; u16 unit; };     /* art held in video memory. done: 1 complete, 2 complete in colours that have changed since */
#define NE 63
#define NG 810         /* pictures and one */
#define EP(v) ((struct ent *)(0xffff0000UL|(v)))
#define GP(v) ((const struct gfx *)((const u8 *)TB->gfx+(v)))   /* pictures are named by the offset of their record. The first stands for none */
struct ent ent[NE+1]; static u16 owner[SPRUNITS]; COLD u16 head[NG]; static u16 entdone[NE+1]; u8 now;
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
static void forget_sprites(void) { for(u16 e=1;e<=NE;e++) ent[e].units=0; for(u16 i=0;i<NG;i++) head[i]=0; for(u16 i=0;i<SPRUNITS;i++) owner[i]=0; for(u16 i=0;i<64;i++) last[i].g=0; }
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
AS16 struct old *oldof(const struct ob *o) { return (struct old *)((u8 *)last+o->o); }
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
static u8 screen_was;
/* pages of text borrow room from the sprites */
static void text_room(u8 su) {
    if(su==sprunits) return;
    sprunits=su; forget_sprites(); tlist=1;
    for(u16 i=TEXT2;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
}
/* more letters changed than there was room to note: once the queue is empty all are asked for again, the panel's too */
static void cells_again(void) { cq_full=0; for(u16 i=0;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; } text_all=1; tpend=1; }
static void new_fit(void) {
    fit_now=fit_want; blend_now=blend; const struct fit *f=fit=&TB->fits[fit_now+(blend_now?0:TB->nfit)]; u16 i;
    for(i=0;i<192;i++) line[i]=f->line[i];
    for(i=0;i<64;i++) { sline[i]=(u16)line[128+i]<<13; cram[i]=f->cram[i]; }
    for(i=0;i<2048;i++) { cur[i]=f->ref[i]; put_lut(i,f->lut[i]); }
    for(i=0;i<128;i++) livemask[i]=0;
    for(const u16 *p=f->live;*p!=0xffff;p+=2) livemask[p[0]>>4]|=1<<(p[0]&15);
    { u16 n=0; for(const u16 *p=f->live;*p!=0xffff;p+=2) { u16 *c=&cram[p[1]]; i=0; while(i<n && lives[i].to!=c) i++; if(i==n && n<16) { lives[n].from=&cur[p[0]]; lives[n++].to=c; } } lives[n].to=0; }
    cram_new=1; pal_all=1; newkeys=1; valid=0; text_all=1; forget_sprites();
    for(i=0;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
    cq_in=cq_out; cq_full=0;
}
static u8 scene(void) {         /* which choice of colours, as tools/keys.py says it */
    u16 p=PALRAM[0]&0x7fff; if(p==0xfa0) return TITLE;
    u8 r=ROUND; if(r==14) return ENDING;
    if((TEXTRAM[7*64+24+20]&0x1ff)==0xc3) return SELECT;     /* the ranking table's box, which after a game comes with the round still on record */
    if(INROUND && r<14) return (PART&0x80?15:1)+r;
    return p?fit_want:SELECT;
}
/* the players are the first in the arcade's list, so behind everything. Where a line has more sprites than the console draws, those behind are the ones that go
   missing, so in the flying parts, with their large bosses, the players come before the rest */
u16 em_at,em_n;
static void emit_some(u16 from,u16 to) { em_at=(u16)(u32)(obs+from); em_n=to-from; if(to>from) emit(3); }
struct box { s16 x0,y0,x1,y1; };
/* the players are at the start of the arcade's list, behind the rest, and would be the first to go missing on a full line. In the air they go right after what covers them, or covers that */
static void emit_all(void) {
    u16 k=0,n=nobs; if(fit_now>=15 && fit_now<=28) while(k<n && k<8 && (obs[k].pal<3 || obs[k].pal==28 || obs[k].pal==29)) k++;
    if(!k) { emit_some(0,n); return; }
    static u8 front[NOB]; static struct box set[NOB]; struct box all={32767,32767,-32767,-32767},*end=set; u8 *fr=front; const struct ob *o=obs;
    for(u16 j=0;j<n;j++,o++) {
        const s16 *g=(const s16 *)(gfxbase+(s16)o->g); s16 x0=o->x,y0=o->y,x1=x0+g[0],y1=y0+g[1]; *fr=0;
        if(j>=k) {
            if(x0>=all.x1 || y0>=all.y1 || x1<=all.x0 || y1<=all.y0) { fr++; continue; }        /* near nothing that matters */
            const struct box *q=set; while(q<end && (x0>=q->x1 || y0>=q->y1 || x1<=q->x0 || y1<=q->y0)) q++;
            if(q==end) { fr++; continue; }
        }
        *fr++=1; end->x0=x0; end->y0=y0; end->x1=x1; end->y1=y1; end++;
        if(x0<all.x0) all.x0=x0;
        if(y0<all.y0) all.y0=y0;
        if(x1>all.x1) all.x1=x1;
        if(y1>all.y1) all.y1=y1;
    }
    for(u8 f=2;f--;) { u16 j=n; while(j>k) { u16 e=j; while(j>k && front[j-1]==f) j--; emit_some(j,e); while(j>k && front[j-1]!=f) j--; } if(f) emit_some(0,k); }
}
/* the small letters have holes: something black behind them in the pause menu */
#define P_ROW 9
#define P_ROWS 10
static u8 paused;
static void underlay(void) {
    for(u16 k=0;k<8;k++) tile_put(BARU,k,0x8000|BARCODE);
    u16 n=nsat,attr=((u16)line[0]<<13)|tplace(BARU); if(!textplane) attr|=0x8000;
    for(u16 x=128+12*8;x<128+28*8 && n<78;x+=16) for(u16 k=0;k<2;k++) { u16 *q=sat[n++]; q[0]=128+(P_ROW+4)*8+k*32; q[1]=(k?0x400:0x700)|n; q[2]=attr; q[3]=x; }
    nsat=n;
}
static u8 bars_was;
static void build2(void) {
    u8 on=SHOWS!=0 || held; now++; nsat=0; njobs=0; jobtiles=0; jsrc=0; want_now=on;
    if(!on) { screen_was=0; valid=0; return; }
    if(!held) fit_want=scene();
      if(!fit || fit_want!=fit_now || blend!=blend_now) { textmany=0; new_fit(); }
    text_room(textmany?SPRLESS:SPRUNITS);
    if(!screen_was) { screen_was=1; valid=0; text_all=1; }
    { static const u8 plane[31]={[28]=1,[SELECT]=1},tops[31]={[2]=1,[3]=1,[6]=1,[9]=1,[13]=1,[14]=1,[15 ... 27]=1};     /* where the front layer is empty and shows the text, and where it covers the top (study/tops.py) */
      u8 tp=plane[fit_now],w=tp || fit_now==TITLE?0:bars?3:1; if(tp!=textplane || w!=win || bars!=bars_was) { textplane=tp; win=w; bars_was=bars; valid=0; newkeys=1; text_all=1; } zone=w && tops[fit_now]; }
    move_over(); MARK(9); if(menu) nobs=0; else objects(looks,TB->rows); MARK(0x89);
    MARK(3); palettes(); if(nrecol) for(u16 i=0;i<8;i++) if(recol[i]) text_recol=1;
    MARK(0x83); MARK(4); MARK(11); background(); MARK(0x8b); if(cq_full && cq_in==cq_out) cells_again(); if(!textplane) { MARK(12); text(); MARK(0x8c); MARK(13); text_sprites(); MARK(0x8d); } else side_cells(); if(paused && !tpend) underlay(); MARK(0x84);
    MARK(5); background_done(); recolour(); MARK(0x85); MARK(6); sprites(); MARK(0x86);
    if(nrecol) for(u16 i=0;i<192;i++) recol[i]=0;
    MARK(7); emit_all(); MARK(0x87); COUNTS;
    if(nsat) sat[nsat-1][1]&=0xff00; else { sat[0][0]=0; sat[0][1]=0; sat[0][2]=0; sat[0][3]=0; }
}
static void build(void) { MARK(2); build2(); MARK(0x82); }
static void show(void) { MARK(10); ready=1; while(ready){} MARK(0x8a); }

/* ---- the menus, in the game's own letters and in the box of its ranking */
#define SND_MOVE 0x22
#define SND_SET 0x10
static void beep(u8 n) { A_SOUND=n; }
static void small(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; for(;*t;t++) *d++=*t==' '?0x8d3:(pal<<9)|(*t<'@'?*t+0x20:*t+0x40); }
static void large(u16 row,u16 col,u16 pal,const char *t) {     /* two cells wide, two high. Many letters share a half */
    static const u16 at[26][2]={{0x144,0x154},{0x146,0x156},{0x148,0x158},{0x14a,0x15a},{0x14c,0x15c},{0,0},{0x148,0x15e},{0,0},{0x182,0x192},{0,0},{0,0},{0x188,0x198},{0,0},{0x18c,0x19c},{0x100,0x110},{0x18e,0x19e},{0,0},{0x18e,0x1d0},{0x1c2,0x1d2},{0x1c4,0x192},{0x1c6,0x1d6}};
    volatile u16 *d=TEXTRAM+row*64+24+col; pal<<=9;
    for(;*t;t++,d+=2) { const u16 *c=at[*t-'A']; d[0]=pal|c[0]; d[1]=pal|(c[0]+1); d[64]=pal|c[1]; d[65]=pal|(c[1]+1); }
}
static void box(u16 r0,u16 r1,u16 c0,u16 c1) {
    for(u16 r=r0;r<=r1;r++) { volatile u16 *d=TEXTRAM+r*64+24; for(u16 c=c0;c<=c1;c++) d[c]=r==r0?(c==c0?0x8c2:c==c1?0x8c4:0x8c3):r==r1?(c==c0?0x8c5:c==c1?0x8c7:0x8c6):c==c0?0x8d2:c==c1?0x8d4:0x8d3; }
}
struct option { const char *name; u8 shift,n; const char *v[4]; };     /* v: in the order the switches count */
static const struct option opts[]={
    {"DIFFICULTY",5,2,{"HARD  ","NORMAL"}},
    {"LIVES",2,4,{"2","5","4","3"}},
    {"BONUS LIFE",4,2,{"50K 150K","50K 100K"}},
    {"DEMO SOUND",1,2,{"ON ","OFF"}},
    {"DITHERING",8,2,{"OFF","ON "}},
    {"SIDE BARS",11,2,{"OFF","ON "}},
    {"EXIT",15,0,{0}},
};
#define NOPT (sizeof opts/sizeof *opts)
#define OROW(i) (6+2*(i))
#define C_ON 1
#define C_OFF 2
static u8 *extra(u8 k) {        /* what is not one of the arcade's switches */
    if(k==8) return (u8 *)&blend;
    if(k==11) return &bars;
    return 0;
}
static u16 opt_value(u16 i) { const struct option *o=&opts[i]; u8 *e=extra(o->shift); return e?*e:(dip>>o->shift)&(o->n-1); }
static void opt_draw(u16 i,u8 on) {
    u16 c=on?C_ON:C_OFF; small(OROW(i),i==NOPT-1?18:8,c,opts[i].name); if(!opts[i].n) return;
    small(OROW(i),23,c,opts[i].v[opt_value(i)]);
}
static void opt_change(u16 i,s16 d) {
    const struct option *o=&opts[i]; u8 *e=extra(o->shift); if(e) { *e^=1; return; }
    u16 v=opt_value(i); if(o->n==2) v^=1; else v=(v-d)&3;         /* 2 lives, 5, 4, 3 is how the switches count. More to the right */
    dip=(dip&~((o->n-1)<<o->shift))|(v<<o->shift);
}
static void options(void) {
    u16 at=0; held=menu=1; beep(0xff); A_RUN=0; fit_want=SELECT;
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    PALRAM[0]=0; for(u16 i=2048;i<4096;i++) ((volatile u16 *)0x2a0000)[i-2048]=0;
    TEXTRAM[0x740]=0; TEXTRAM[0x741]=0; TEXTRAM[0x748]=TEXTRAM[0x749]=0; TEXTRAM[0x74c]=TEXTRAM[0x74d]=0xc0;
    box(1,OROW(NOPT-1)+2,4,35); large(3,13,0,"OPTIONS"); for(u16 i=0;i<NOPT;i++) opt_draw(i,i==at);
    pad_new=start_new=0;
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; u16 was=at;
        if(start_new || (at==NOPT-1 && (p&6))) break;
        if(p&0x20) at=at?at-1:NOPT-1; else if(p&0x10) at=at==NOPT-1?0:at+1;
        if(at!=was) { opt_draw(was,0); opt_draw(at,1); beep(SND_MOVE); }
        else if(at<NOPT-1 && (p&0xc6)) { opt_change(at,p&0x80?-1:1); opt_draw(at,1); beep(SND_SET); }
    }
    beep(SND_SET); for(u16 i=0;i<20;i++) { build(); show(); }
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    menu=held=0; start_new=pad_new=0; mute=7; A_PAD(4)=dip; build(); show(); beep(0xff); build(); show(); A_RUN=1;       /* the arcade starts anew and reads its switches */
}

/* pause: the arcade is told of no more pictures, so it waits at the end of its step and all its clocks stand still */
static void pause_draw(u16 at) {
    large(P_ROW+1,15,0,"PAUSE"); small(P_ROW+4,17,at==0?C_ON:C_OFF,"RESUME");
    small(P_ROW+6,13,at==1?C_ON:C_OFF,"DITHERING"); small(P_ROW+6,24,at==1?C_ON:C_OFF,blend?"ON ":"OFF");
    small(P_ROW+8,13,at==2?C_ON:C_OFF,"SIDE BARS"); small(P_ROW+8,24,at==2?C_ON:C_OFF,bars?"ON ":"OFF");
}
static void pause(void) {
    u8 st=start_new; u16 at=0; COLD static u16 save[P_ROWS+1][40]; volatile u16 *t=TEXTRAM+P_ROW*64+24; start_new=0;
    /* only for someone who is playing: anyone else's Start is the arcade's, to continue */
    if(!PLAYING || !SHOWS) return;
    if(!((st&1) && (ALIVE&4)) && !((st&2) && (ALIVE&8))) return;
    held=1; build(); show(); build(); show();       /* the arcade ends the step it is in */
    for(u16 r=0;r<=P_ROWS;r++) for(u16 c=0;c<40;c++) save[r][c]=t[r*64+c];
    u8 fresh=20; pad_new=start_new=0; beep(SND_SET); paused=1; box(P_ROW,P_ROW+P_ROWS,11,28); pause_draw(at);
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; if(fresh) { fresh--; p&=0xf0; }      /* someone who was firing as they paused does not mean RESUME */
        if(start_new || (at==0 && (p&6))) break;
        if(p&0x20) { at=at?at-1:2; beep(SND_MOVE); } else if(p&0x10) { at=at==2?0:at+1; beep(SND_MOVE); }
        else if(at && (p&0xc6)) { if(at==1) blend^=1; else bars^=1; beep(SND_SET); }
        pause_draw(at);
    }
    beep(SND_SET); paused=0;
    for(u16 r=0;r<=P_ROWS;r++) for(u16 c=0;c<40;c++) t[r*64+c]=save[r][c];
    start_new=pad_new=0; mute=7; held=0;
}

void setup(void) {
    static const u16 regs[]={0x8004,0x8134,0x8238,0x8334,0x8406,0x8578,0x8700,0x8aff,0x8b02,0x8c81,0x8d3d,0x8f02,0x9001,0x9100,0x9200};
    R16(0xa11100)=0x100;
    for(u16 i=0;i<15;i++) VREG=regs[i];
    CTRL=VRAMCMD(0); for(u16 i=0;i<16384;i++) DATAL=0;
    CTRL=0xc0000000; for(u16 i=0;i<32;i++) DATAL=0;
    CTRL=0x40000010; for(u16 i=0;i<20;i++) DATAL=0;
    R8(0xa10009)=0x40; R8(0xa1000b)=0x40;
    blend=blend_now=1; bars=0; dip=0xfd;       /* switches as they left the factory, but free play */
    for(u16 i=0;i<8;i++) A_PAD(i)=0xff;
    A_PAD(4)=dip; A_PAD(5)=0;
    { static const u16 map[6]={0xff40,0x8444,0xc4df,0xc400,0x1000,0x0400}; for(u16 i=0;i<6;i++) A_MAP(i)=map[i]; }      /* work, tiles; colours, sprites; pads, sound; the access that ends the picture's work: page, address and 1 for a write; the two 512-byte parts of work memory in SEEN */
    R16(0x220000)=0; R16(0x220002)=1;       /* the arcade's two banks of tiles, which this game never changes */
    for(u16 i=0;i<NJOBS;i++) { jobs[i].k93=0x93; jobs[i].k94=0x94; jobs[i].k95=0x95; jobs[i].k96=0x96; jobs[i].k97=0x97; }
    { static const u8 bank[16]={0,0,1,1,2,2,3,3,0,0,1,1,2,2,3,3}; for(u16 i=0;i<16;i++) looks[i]=TB->look+((u32)bank[i]<<13); }
    { u16 n=0; for(u16 r=0;r<32;r++) for(u16 k=0;k<4;k++) if(r<6?k==3:r>27 || k!=2) hudat[n++]=1664+(r<<2)+k; for(u16 k=0;n<HUDP;k++) hudat[n++]=1944+k; for(n=0;n<HUDP;n++) hudkey[n]=0xffff; }
    gfxbase=(u8 *)TB->gfx; sprunits=SPRUNITS; forget_sprites(); newkeys=1; text_all=1;
}
void run(void) {
    __asm__ volatile("move.w #0x2000,%sr"); A_RUN=1;
    for(;;) {
        /* once the arcade has done what it does at the end of a picture, its memory says what the next one shows */
        for(u16 n=2500;n && !(A_STATE&0x8000);n--){}
        build(); ready=1; while(ready){}
        if(pad_new) { u8 p=pad_new; pad_new=0; if((p&1) && fit_now==TITLE && !(GAME&1) && SHOWS) options(); }
        if(start_new) pause();
    }
}
