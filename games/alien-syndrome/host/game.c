/* SPDX-License-Identifier: GPL-3.0-or-later
   Alien Syndrome on the Mega Drive. The arcade program runs on a 68000 of its own inside the FPGA, at the arcade's 10 MHz, with the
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
#define SPRLIST ((const volatile u16 *)0x2f0000)
#define SEEN(a) R16(0x2f0800+((a)&0x3fe))       /* a copy of what the arcade program keeps at ffc000-ffc3ff */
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
   1920 sprite list, 1944-1951 text, 1984-2047 text */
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
struct fit { const u16 *cram; const u8 *line,*lut,*map; const u16 *live,*ref; const u8 *cline; };        /* live: pairs of arcade colour and place in the console's palette */
struct rowof { u16 g; u8 row,pitch,h,more; u16 pad; };  /* a row of a picture, by where it begins in the sprite memory */
struct tables { const struct gfx *gfx; const u16 *look; const struct rowof *rows; const u8 *dots; const struct fit *fits; const u16 *colour; u32 nfit; const u16 (*known)[2]; };
#define TB ((const struct tables *)0x10000)
#define COLD __attribute__((section(".cold")))      /* the 32 KB the 68000 cannot reach with a short address */
#define AS16 __attribute__((always_inline)) static inline

/* what the arcade program is doing */
#define MODE (SEEN(0xc030)>>8)  /* 1 title, 2 demo, 4 ranking, 8 credits and play */
#define ROUND (SEEN(0xc100)>>8)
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
static u16 bigmap[16][16]; static u8 big_new,big_on;    /* see big_part */
static u16 facemap[24][64]; static u8 face_new;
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
        if((b&0x10) || (a&0x30)) v|=2;       /* the game has one button */
        if(a&0x20) v|=1;        /* C. The arcade does not look here */
        if(b&0x10) v|=4;        /* and which it was, for the menus */
        out[i]=v; if(b&0x20) start_t|=1<<i; else start_t&=~(1<<i);
    }
    static u8 start_was,pad_was; u8 k=out[0]|out[1]; start_new|=start_t&~start_was; start_was=start_t; pad_new|=k&~pad_was; pad_was=k;
    mute&=k; out[0]&=~mute; out[1]&=~mute;
    if(held) return;
    A_PAD(1)=(u8)~(out[0]&0xf2); A_PAD(3)=(u8)~(out[1]&0xf2);
    A_PAD(0)=(u8)~((start_t&1?0x10:0)|(start_t&2?0x20:0));
}
/* called at the start of vertical blanking */
static void picture2(void);
/* in a round: the word TOP is up, and it is not while the characters are chosen, on the map, or between rounds */
#define PLAYING ((SEEN(0xc030)&0x2800)==0x2800 && TEXTRAM[64+24+15]==0x8e18 && !(SEEN(0xc032)&0x100))
void picture(void) { VLOG; MARK(1); pads(); picture2(); if(!held && !waits) A_VBL=0; MARK(0x81); }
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
    if(!ready) { stat_late++; waits=whole; return; }        /* the game is still working on the next picture */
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
    CTRL=0x40000010; DATA=vs[0]; DATA=vs[1]; back_h=hs[1]; back_v=vs[1];
    CTRL=VRAMCMD(HSCR); DATA=hs[0]; DATA=hs[1];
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
    if(face_new) { face_new=0; dma_go((u32)facemap,24*64,VRAMCMD(PLANE_B+4*128)); stall(24*128,off); }
    if(big_new) { big_new=0; const u32 *q=(const u32 *)bigmap; u32 c=VRAMCMD(PLANE_A); for(u16 y=0;y<16;y++,c+=0x800000) { CTRL=c; DATAL=*q++; DATAL=*q++; DATAL=*q++; DATAL=*q++; DATAL=*q++; DATAL=*q++; DATAL=*q++; DATAL=*q++; } }
    PV(3);
    u16 room=off?512:32;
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
u8 fit_want;     /* 0 title and ranking, 1-7 the rounds, 8-14 the rooms of their bosses, 15 the ending, 16 choosing a character */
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

static u8 tight; static u16 used_was[BGN/16+1];  /* what the picture on the screen shows */
static u16 free_place(void) {   /* the next place nothing in view shows. The FPGA knows which */
    static u16 at=0; u16 s=at,n=BGN;
    if(!tight) { do { if(++s>=BGN) s=1; if(!(s&15) && n>16 && s+16<BGN && (F_USED[s>>4]|used_was[s>>4])==0xffff) { s+=15; n-=15; continue; } if(!((F_USED[s>>4]|used_was[s>>4])>>(s&15)&1)) { at=s; return s; } } while(--n); tight=1; s=at; n=BGN; }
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
    if((!(key&0x2000) || !p) && blank(realof(key))) { SLOTOF[key]=0x8000; return; }     /* colour 0 of palette 0 is what lies behind everything */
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
static u16 tplace(u16 t) { return t<16?1664+(t<<3):t<24?1984-128+(t<<3):t==24?1944:t<TEXT2?BGN-TEXT1*8+(t<<3):SPR0+(SPRLESS-TEXT2)*8+(t<<3); }
static void tile_put(u16 t,u16 k,u16 w) { if(tvram[t][k]==w) return; tvram[t][k]=w; cellput((tplace(t)+k)<<5,w?w&0xfff:0xffff); }
/* many new letters at once, as a page of text, take several pictures to copy, 32 each. A unit is not shown before its own are there: tend is where the queue has to be by then */
#define PERPIC 32
static u16 tend[NT]; static u8 twait[NT],tunit[NT],tpend;
static void wait_for(u16 p) { if(!cq_full && ((cq_in-cq_out)&1023)<=PERPIC) return; tend[p]=cq_in; twait[p]=1; tpend=1; }     /* what fits in one picture is there in time */
static u8 coming(u16 p) {
    if(!twait[p]) return 0;
    if(cq_full) return 1;
    u16 o=cq_out,d=(tend[p]-o)&1023; if(d>PERPIC && d<=((cq_in-o)&1023)) return 1;
    twait[p]=0; return 0;
}
/* GO TO THE EXIT: from the last comrade on, the arcade writes it and wipes it again in turn, a picture each, until the round ends. Its letters then stay in
   video memory here, and only its sprites come and go. sign: 1 it is up, in these turns. The arcade may be writing or wiping it at this very moment,
   so its letters are taken from here and not from the arcade's memory */
#define SIGN_ROW 9
#define SIGN(c) TEXTRAM[SIGN_ROW*64+24+9+(c)]
static u8 sign,sign_on,sign_ready,sign_gone; static u16 signrow[2][40];
static u8 other(u16 w,u16 mine) { return (w&0x1ff) && w!=mine; }
static void sign_look(u32 *m) {
    static const u8 at[11][2]={{0,0xa0},{2,0xc0},{5,0xca},{7,0xc0},{10,0xca},{12,0xa2},{14,0x8c},{17,0x8c},{19,0xe2},{21,0xa4},{23,0xca}};
    u16 g=SIGN(0),t=SIGN(6),e=SIGN(23); sign_on=g==0x84a0 && t==0x84cb && e==0x84ca;
    if(sign) {
        if(sign_on) sign_gone=0; else if(other(g,0x84a0) || other(t,0x84cb) || other(e,0x84ca) || ++sign_gone>8) sign=0;      /* something else is there, or nothing for good */
        if(sign) *m&=~(3UL<<SIGN_ROW); else *m|=3UL<<SIGN_ROW;
    } else if(sign_on) {
        sign=1; sign_ready=sign_gone=0; *m|=3UL<<SIGN_ROW;
        for(u16 i=0;i<11;i++) { u16 c=9+at[i][0],w=0x8400|at[i][1]; signrow[0][c]=w; signrow[0][c+1]=w+1; signrow[1][c]=w+16; signrow[1][c+1]=w+17; }
    }
}
static void text(void) {
    u16 a=F_TEXTDIRTY[0],b=F_TEXTDIRTY[1]; u32 m=((u32)b<<16)|a;
    if(text_all) { m=0xfffffff; tlist=1; sign=0; }
    sign_look(&m);
    if(text_recol) { text_recol=0; for(u16 i=0;i<NT;i++) for(u16 k=0;k<8;k++) { u16 w=tvram[i][k]; tvram[i][k]=0xfffe; if(w && w!=0xfffe) tile_put(i,k,w); } }
    if(m&0xfffffff) for(u16 r=0;r<28;r++) if(m>>r&1) {
        const volatile u16 *s=sign && (r==SIGN_ROW || r==SIGN_ROW+1)?signrow[r-SIGN_ROW]:TEXTRAM+(r<<6)+24,*s0=s+40; u16 *raw=traw[r],*t=tcell[r];
        for(u16 c=0;s<s0;raw++,t++,c++) {
            u16 w=*s++; if(w==*raw && !text_all) continue;
            *raw=w; if(!(w&0x1ff) || blank(w&0x1ff)) w=0; else w|=0x8000;
            if(w==*t) continue;
            if(!w) { trow[r]--; tlist=1; } else if(!*t) { trow[r]++; tlist=1; }
            { u16 q=tspot[r][c]; if(q) { q--; tile_put(q>>3,q&7,w); wait_for(q>>3); } }
            *t=w;
        }
    }
    text_all=0;
}
static u16 tsat[NT][4]; static u16 ntsat;       /* the units as console sprites, remade only when their shapes change */
struct unit { u16 *cell; u16 y,x; u8 w,h,place,pad; };
static struct unit held_by[NT];         /* the unit in each place, cell 0: none */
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
            p=j; held_by[p]=*q; u16 *c=q->cell,*z=SPOT(c),k=p<<3;
            for(u16 x=w;x;x--,z++,c++) { z[0]=k+1; tile_put(p,k&7,c[0]); k++; if(h==2) { z[40]=k+1; tile_put(p,k&7,c[40]); k++; } }
            wait_for(p);
        }
        tunit[ntsat]=p;
        (*o)[0]=q->y; (*o)[1]=((w-1)<<10)|((h-1)<<8); (*o)[2]=attr|tplace(p); (*o)[3]=q->x; o++; ntsat++;
    }
}
static void text_sprites(void) {
    if(tlist) text_lay();
    const u32 *t=(const u32 *)tsat; u32 *s=(u32 *)sat[nsat]; u16 n=nsat;
    if(sign && !sign_ready && cq_in==cq_out) sign_ready=1;      /* all its letters have been copied */
    u16 skip=sign && !(sign_on && sign_ready)?128+SIGN_ROW*8:0;
    if(tpend) { tpend=0; for(u16 i=0;i<ntsat && n<80;i++,t+=2) { if(coming(tunit[i])) { tpend=1; continue; } if(*(const u16 *)t==skip) continue; *s++=t[0]|(u16)++n; *s++=t[1]; } }
    else for(u16 i=ntsat;i && n<80;i--) { if(*(const u16 *)t==skip) { t+=2; continue; } *s++=*t++|(u16)++n; *s++=*t++; }
    nsat=n;
}
/* ---- the arcade's sprites */
struct ent { u16 g,next,tile; u8 pal,used,done,units; u16 unit; };     /* art held in video memory. done: 1 complete, 2 complete in colours that have changed since */
#define NE 63
#define EP(v) ((struct ent *)(0xffff0000UL|(v)))
#define GP(v) ((const struct gfx *)((const u8 *)TB->gfx+(v)))   /* pictures are named by the offset of their record. The first stands for none */
struct ent ent[NE+1]; static u16 owner[SPRUNITS]; COLD u16 head[1600]; static u16 entdone[NE+1]; u8 now;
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
static void forget_sprites(void) { for(u16 e=1;e<=NE;e++) ent[e].units=0; for(u16 i=0;i<1600;i++) head[i]=0; for(u16 i=0;i<SPRUNITS;i++) owner[i]=0; for(u16 i=0;i<64;i++) last[i].g=0; }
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
/* more letters changed than there was room to note: once the queue is empty all are asked for again */
static void cells_again(void) { cq_full=0; for(u16 i=0;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; } text_all=1; }
static void new_fit(void) {
    fit_now=fit_want; blend_now=blend; const struct fit *f=fit=&TB->fits[fit_now+(blend_now?0:TB->nfit)]; u16 i;
    for(i=0;i<192;i++) line[i]=f->line[i];
    for(i=0;i<64;i++) { sline[i]=(u16)line[128+i]<<13; cram[i]=f->cram[i]; }
    for(i=0;i<2048;i++) { cur[i]=f->ref[i]; put_lut(i,f->lut[i]); }
    for(i=0;i<128;i++) livemask[i]=0;
    for(const u16 *p=f->live;*p!=0xffff;p+=2) livemask[p[0]>>4]|=1<<(p[0]&15);
    { u16 n=0; for(const u16 *p=f->live;*p!=0xffff;p+=2) { u16 *c=&cram[p[1]]; i=0; while(i<n && lives[i].to!=c) i++; if(i==n && n<16) { lives[n].from=&cur[p[0]]; lives[n++].to=c; } } lives[n].to=0; }
    whole=fit_now==0; cram_new=1; pal_all=1; newkeys=1; valid=0; text_all=1; forget_sprites();
    for(i=0;i<NT;i++) { unit_drop(i); for(u16 k=0;k<8;k++) tvram[i][k]=0xfffe; }
    cq_in=cq_out; cq_full=0;
}
/* the first form of the last boss needs far more sprites on a line than the console draws. The front layer has nothing else to show there,
   so the biggest part of it goes on that: from the tiles its sprite art has in video memory, which tools/cut.py keeps on one grid for this */
#define BIGW 16
#define BIGH 16
static u16 big_key[3];
static void big_part(void) {
    struct ob *o=obs,*b=0; u16 n=nobs;
    if(fit_now==7) for(;n;n--,o++) if(GP(o->g)->nt>=140 && o->e && EP(o->e)->done && o->y>=-32 && o->y+(s16)GP(o->g)->h<=256) { b=o; break; }
    if(!b) { if(big_on) { big_on=0; for(u16 i=0;i<BIGH*BIGW/2;i++) ((u32 *)bigmap)[i]=0; big_new=1; } return; }
    for(o=obs;o<b;o++) o->hi=0;         /* behind the layer, and before it */
    for(o=b+1;n>1;n--,o++) o->hi=3;
    const struct gfx *g=GP(b->g); struct ent *e=EP(b->e); u16 t=sline[b->pal]+e->tile+0x8000+(b->flip&1?0x1000:0)+(b->flip&2?0x800:0);
    if(!big_on || big_key[0]!=t || big_key[1]!=b->g || maps==2) {
        big_on=1; big_new=1; big_key[0]=t; big_key[1]=b->g; for(u16 i=0;i<BIGH*BIGW/2;i++) ((u32 *)bigmap)[i]=0;
        const struct piece *p=g->p; for(u16 i=b->flip;i;i--) p+=g->np;
        s16 ox=b->flip&2?(-g->w)&7:0,oy=b->flip&1?(-g->h)&7:0;         /* turned round, the grid begins elsewhere */
        for(u16 i=g->np;i;i--,p++) {
            u16 w=((p->size>>10)&3)+1,h=((p->size>>8)&3)+1,k=t+p->ofs,x=(u16)(p->x-128+ox)>>3,y=(u16)(p->y-128+oy)>>3;
            for(u16 cx=0;cx<w;cx++) for(u16 cy=0;cy<h;cy++,k++) bigmap[(y+(b->flip&1?h-1-cy:cy))&(BIGH-1)][(x+(b->flip&2?w-1-cx:cx))&(BIGW-1)]=k;
        }
        big_key[2]=(oy<<8)|ox;
    }
    hs[0]=b->x-(big_key[2]&255); vs[0]=-(b->y-(s16)(big_key[2]>>8));
    struct old *q=oldof(b); if(!b->wait) { q->g=b->g; q->x=b->x; q->y=b->y; q->pal=b->pal; q->flip=b->flip; }
    b->e=0;
}
/* choosing a character: 18 faces of two pictures each and lines of text are more than the console's sprites can show. So the text goes on the
   front layer, the big picture of each face on the back one, which is empty here, and only their shoulders stay sprites */
#define FACES 16
static u32 face_key;        /* facemap: rows 4 to 27 */
static void faces(void) {
    struct ob *o=obs; u32 key=1;
    #define FACE(o) (GP((o)->g)->nt>=30 && (o)->e && EP((o)->e)->done && !(((o)->x+1)&7) && !(((o)->y+3)&7) && (o)->y>=29 && (o)->y<=157 && (o)->x>=0 && (o)->x<280)
    for(u16 n=nobs;n;n--,o++) if(FACE(o)) key=((key<<5)|(key>>27))+(((u32)(u16)(sline[o->pal]+EP(o->e)->tile)<<16)|((o->y<<9)+o->x));
    if(key!=face_key || maps==2) {
        face_key=key; face_new=1; for(u16 i=0;i<24*32;i++) ((u32 *)facemap)[i]=0;
        o=obs; for(u16 n=nobs;n;n--,o++) if(FACE(o)) {
            const struct gfx *g=GP(o->g); const struct piece *p=g->p; u16 t=sline[o->pal]+EP(o->e)->tile;
            for(u16 i=g->np;i;i--,p++) {
                u16 w=((p->size>>10)&3)+1,h=((p->size>>8)&3)+1,k=t+p->ofs,x=(u16)(o->x+p->x-128)>>3,y=((u16)(o->y+3+p->y-128)>>3)-4;
                for(u16 cx=0;cx<w;cx++) for(u16 cy=0;cy<h;cy++,k++) if(y+cy<24 && x+cx<64) facemap[y+cy][x+cx]=k;
            }
        }
    }
    hs[1]=1; vs[1]=3;
    o=obs; for(u16 n=nobs;n;n--,o++) if(FACE(o)) { struct old *q=oldof(o); if(!o->wait) { q->g=o->g; q->x=o->x; q->y=o->y; q->pal=o->pal; q->flip=o->flip; } o->e=0; }
}
static u8 scene(void) {         /* which choice of colours: title and ranking, a round, its boss, or the ending */
    u8 m=MODE&15; if(m==1 || m==4) return 0;
    if((m&8) && TEXTRAM[4*64+32]==0x8053 && TEXTRAM[4*64+33]==0x8045) return FACES;        /* SELECT PLAYER CHARACTER */
    u16 a=TEXTRAM[0x740],b=TEXTRAM[0x741]; if(!a && b==0x1111) return 15;
    u8 r=ROUND; if(r>6) r=0;
    return (a==0x1111 && !b?8:1)+r;
}
static void build2(void) {
    u8 on=SHOWS!=0 || held; now++; nsat=0; njobs=0; jobtiles=0; jsrc=0; want_now=on;
    if(!on) { screen_was=0; valid=0; return; }
    if(!held) fit_want=scene();
      if(!fit || fit_want!=fit_now || blend!=blend_now) { textmany=0; new_fit(); }
    text_room(fit_want==0 || fit_want==15 || textmany?SPRLESS:SPRUNITS);
    if(!screen_was) { screen_was=1; valid=0; text_all=1; }
    { static const u16 front=1<<1|1<<3|1<<5|1<<7|1<<10|1<<12|1<<14,text=1<<8|1<<9|1<<11|1<<13|1<<14;    /* measured with study/scenes.py: where the characters go behind the front layer, and where that layer is empty */
      u8 ff=front>>fit_now&1,tp=fit_now==FACES || (text>>fit_now&1); if(ff!=fg_front || tp!=textplane) { fg_front=ff; textplane=tp; valid=0; newkeys=1; text_all=1; } }
    MARK(9); if(menu) nobs=0; else objects(looks,TB->rows); MARK(0x89);
    MARK(3); palettes(); if(nrecol) for(u16 i=0;i<8;i++) if(recol[i]) text_recol=1;
    MARK(0x83); MARK(4); MARK(11); background(); MARK(0x8b); if(cq_full && cq_in==cq_out) cells_again(); if(!textplane) { MARK(12); text(); MARK(0x8c); MARK(13); text_sprites(); MARK(0x8d); } MARK(0x84);
    MARK(5); background_done(); if(fit_now==7) { rowdirty[0]=0; edges&=~3; } if(fit_now==FACES) { rowdirty[1]=0; edges&=~12; } recolour(); MARK(0x85); MARK(6); sprites(); MARK(0x86);
    if(nrecol) for(u16 i=0;i<192;i++) recol[i]=0;
    MARK(7); if(fit_now==7 || big_on) big_part(); if(fit_now==FACES) faces(); emit(fg_front?2:3); MARK(0x87); COUNTS;
    if(nsat) sat[nsat-1][1]&=0xff00; else { sat[0][0]=0; sat[0][1]=0; sat[0][2]=0; sat[0][3]=0; }
}
static void build(void) { MARK(2); build2(); MARK(0x82); }
static void show(void) { MARK(10); ready=1; while(ready){} MARK(0x8a); }

/* ---- the menus, in the game's own letters and on the wall of its mission text */
#define SND_MOVE 0x9c
#define SND_SET 0x9f
static u8 mute;                 /* buttons that closed a menu are no move in the game */
static u8 menu;                 /* the options are open: nothing of the arcade's is in sight */
static void beep(u8 n) { A_SOUND=n; }
static void small(u16 row,u16 col,u16 pal,const char *t) { volatile u16 *d=TEXTRAM+row*64+24+col; for(;*t;t++) *d++=*t==' '?0:0x8000|(pal<<9)|(u8)*t; }
static void large(u16 row,u16 col,u16 pal,const char *t) {     /* two cells wide, two high. Only the letters the menus need */
    static const u8 at[26]={0x84,0,0x88,0x8a,0x8c,0,0,0xa2,0xa4,0,0,0xaa,0xac,0xae,0xc0,0xc2,0,0xc6,0xc8,0xca,0xcc,0xce,0,0,0xe4,0};
    volatile u16 *d=TEXTRAM+row*64+24+col; pal=0x8000|(pal<<9);
    for(;*t;t++,d+=2) { u16 c=at[*t-'A']; d[0]=pal|c; d[1]=pal|(c+1); d[64]=pal|(c+16); d[65]=pal|(c+17); }
}
struct option { const char *name; u8 shift,n; const char *v[4]; };     /* v: in the order the switches count */
static const struct option opts[]={
    {"DIFFICULTY",6,4,{"HARDEST","HARD   ","EASY   ","NORMAL "}},
    {"LIVES",2,4,{"FREE","4   ","2   ","3   "}},
    {"TIME LIMIT",4,4,{"120","130","140","150"}},
    {"DEMO SOUND",1,2,{"ON ","OFF"}},
    {"DITHERING",8,2,{"OFF","ON "}},
    {"EXIT",15,0,{0}},
};
#define NOPT (sizeof opts/sizeof *opts)
#define HOLE (NOPT>7?26:24)
#define OROW(i) (9+2*(i)+((i)==NOPT-1?1:0))
static const u8 steps[3][4]={{2,3,1,0},{2,3,1,0},{0,1,2,3}};      /* the order to go through the first three in */
static u16 opt_value(u16 i) { const struct option *o=&opts[i]; return o->shift==8?blend:(dip>>o->shift)&(o->n-1); }
static void opt_draw(u16 i,u8 on) {
    small(OROW(i),i==NOPT-1?18:9,on?1:2,opts[i].name); if(!opts[i].n) return;
    small(OROW(i),24,on?1:2,opts[i].v[opt_value(i)]);
}
static void opt_change(u16 i,s16 d) {
    const struct option *o=&opts[i];
    if(o->shift==8) { blend^=1; return; }
    u16 v=opt_value(i); if(o->n==2) v^=1; else { const u8 *s=steps[i]; u16 k=0; while(s[k]!=v) k++; v=s[(k+d)&3]; }
    dip=(dip&~((o->n-1)<<o->shift))|(v<<o->shift);
}
static void options(void) {
    u16 at=0; held=menu=1; beep(0); A_RUN=0; fit_want=8;
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    { volatile u16 *t=(volatile u16 *)0x2a0000; for(u16 r=0;r<28;r++) for(u16 c=0;c<40;c++) { static const u8 first[8]={1,2,3,4,5,6,0,7}; u16 k=(c+(r&8?4:0))&7; t[(r<<6)+c]=r>=7 && r<HOLE && c>=6 && c<34?0:r&7?0xb00+((r&7)<<3)+k:0xb00+first[k]; } }
    TEXTRAM[0x740]=0x1111; TEXTRAM[0x74c]=TEXTRAM[0x74d]=0xc0;
    for(u16 i=2048;i<4096;i++) ((volatile u16 *)0x2a0000)[i]=0;
    large(3,13,2,"OPTIONS"); for(u16 i=0;i<NOPT;i++) opt_draw(i,i==at);
    pad_new=start_new=0;
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; u16 was=at;
        if(start_new || (at==NOPT-1 && (p&2))) break;
        if(p&0x20) at=at?at-1:NOPT-1; else if(p&0x10) at=at==NOPT-1?0:at+1;
        if(at!=was) { opt_draw(was,0); opt_draw(at,1); beep(SND_MOVE); }
        else if(at<NOPT-1 && (p&0xc2)) { opt_change(at,p&0x80?-1:1); opt_draw(at,1); beep(SND_SET); }
    }
    beep(SND_SET); for(u16 i=0;i<20;i++) { build(); show(); }
    for(u16 i=0;i<0x800;i++) TEXTRAM[i]=0;
    menu=held=0; start_new=pad_new=0; mute=7; A_PAD(4)=dip; build(); show(); beep(0); build(); show(); A_RUN=1;       /* the arcade starts anew and reads its switches */
}

/* pause: the arcade is told of no more pictures, so it waits at the end of its step and all its clocks stand still */
#define P_ROW 9
#define P_ROWS 8
static void pause_draw(u16 at) {
    large(P_ROW,15,1,"PAUSE"); small(P_ROW+4,17,at==0?1:2,"RESUME");
    small(P_ROW+6,13,at==1?1:2,"DITHERING"); small(P_ROW+6,23,at==1?1:2,blend?"ON ":"OFF");
}
static void pause(void) {
    u8 st=start_new; u16 at=0; COLD static u16 save[P_ROWS][40]; volatile u16 *t=TEXTRAM+P_ROW*64+24; start_new=0;
    /* only for someone who is playing: anyone else's Start is the arcade's, to join in */
    if(!PLAYING || !SHOWS || SPRLIST[2]&0x8000) return;     /* not while the characters are chosen and between rounds */
    if(!((st&1) && !(SEEN(0xc200)&0x200)) && !((st&2) && !(SEEN(0xc280)&0x200))) return;
    held=1; build(); show(); build(); show();       /* the arcade ends the step it is in */
    for(u16 r=0;r<P_ROWS;r++) for(u16 c=0;c<40;c++) { save[r][c]=t[r*64+c]; t[r*64+c]=0; }
    u8 fresh=20; pad_new=start_new=0; beep(SND_SET); pause_draw(at);
    for(;;) {
        build(); show(); u8 p=pad_new; pad_new=0; if(fresh) { fresh--; p&=0x30; }      /* someone who was firing as they paused does not mean RESUME */
        if(start_new || (at==0 && (p&2))) break;
        if(p&0x30) { at^=1; beep(SND_MOVE); }
        else if(at==1 && (p&0xc2)) { blend^=1; beep(SND_SET); }
        pause_draw(at);
    }
    beep(SND_SET);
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
    blend=blend_now=1; dip=0xfd;       /* switches as they left the factory, but free play */
    for(u16 i=0;i<8;i++) A_PAD(i)=0xff;
    A_PAD(4)=dip; A_PAD(5)=0;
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
        /* on the title, when a panel lands, the arcade hides it on the front layer at once and draws it on the back one just ahead of the beam, up to
           9 ms into the picture. So look only after that: DRAWN lines after the arcade was told that a picture has ended */
        if(whole) { u8 y=R8(0xc00008); for(u16 n=DRAWN;n;) { u8 z=R8(0xc00008); if(z!=y) { y=z; n--; } } }
        build(); ready=1; while(ready){}
        if(pad_new) { u8 p=pad_new; pad_new=0; if((p&1) && (MODE&7)) options(); }
        if(start_new) pause();
    }
}
