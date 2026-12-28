/* SPDX-License-Identifier: GPL-3.0-or-later
   Sprites of any size, drawn by the FPGA's scaler. For every picture, in this order:
     zoom_look()        reads the arcade's sprite list (after A_STATE shows 8000), finds what is in video memory, and asks the scaler for the rest
     ... the backgrounds, about a millisecond ...
     zoom_take(room)    room: tiles the next blanking has left. Fills zcopy[], the copies to make at the start of it, before the sprite list goes over
     zoom_emit(sat,n,top)  adds the console sprites from place n on, the last in the arcade's list in front, and gives back how many there are
   The next zoom_look() must wait until those copies are made: it empties the buffer they come from.
   Pictures wider than the scaler's 250 dots get a second copy that begins 60 words further on (full size only; right as long as no row is shorter than 240 dots).
   A copy is one picture at one size in one set of colours. "Chase": one copy at a time for each picture, a begun one is finished; meanwhile the nearest size there is shows, set by its middle. */
#ifndef Z_STATE
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned long u32; typedef signed char s8; typedef short s16; typedef long s32;
#endif
#ifndef Z_STATE                  /* sim/zoom_tb.cpp has its own */
#define Z_STATE (*(volatile u16 *)0x3e0070)     /* write: forget all. read: 8000 too much asked, 4000 at rest, low byte jobs done */
#define Z_JOB (*(volatile u32 *)0x3e0078)
#define Z_JOB2 (*(volatile u32 *)0x3e007c)
#define Z_HEAD ((const volatile u32 *)0x3e0800)
#define Z_PIECE ((const volatile u32 *)0x3e0900)
#define Z_RESTART() (Z_STATE=0)
#define Z_ASK(a,b) (Z_JOB=(a),Z_JOB2=(b))
#endif
#define Z_TILE(n) (0x3a0000UL+((u32)(n)<<5))    /* with F_ART = ZART(colour set) */
#define ZART(c) (0x800|(c))
#ifndef ZSPR0
#define ZSPR0 400                /* first tile of video memory, and how many units of 8 */
#define ZUNITS 139
#endif
#define ZCOPIES 64
#ifndef ZFAMILY
#define ZFAMILY 16               /* sizes of one picture kept at once. More of them make zoom_look() slow */
#endif
#define ZPIECES 16               /* the most one picture had in recordings: 15 */
#define ZENTS 48                /* the arcade list has room for 128, and held at most 30 in recordings */
#define ZJOBS 24
struct zpiece { s16 y; u16 size,ofs; s16 x; };
struct zpic { u32 key; u16 size; u8 col,rows; struct zpic *next; u16 seen,nt,done; u16 unit; u8 whole,np,units,w,h,v,look,puff;  struct zpiece p[ZPIECES]; };       /* key: address<<16 | job word 1, {bank, flip, pitch}. size: the list's sixth word. look: the line of colours it was fetched for, and 1 when those have changed since */
struct zcopy { u32 src; u16 to,tiles,art; };    /* to: tile in video memory */
extern struct zcopy zcopy[ZJOBS]; extern u16 nzcopy;
extern u8 zline[64];                            /* for each colour set of the arcade, its line of the console's palette << 5 (bits 13 and 14 of the tile word, high byte) */
extern u16 zst_missing,zst_near,zst_exact,zst_noplace,zst_over,zst_tiles,zst_pieces;
extern u16 zskip,zskipped;                      /* so many puffs of smoke at the front of the list, the ones behind, are left out */
extern u8 zred[64]; extern u16 zmask[64],zflash[4];     /* a set that is all red; the places a set has to itself; out: the places to turn red, for each line */
extern u16 zload[14]; extern u8 zsmoke,zfull;     /* zfull: zoom_emit looks this time where lines are full, and wants zload */ extern u16 zst_puffs,zst_hidden;
extern u16 zlow;                                /* the first of the units it may use: below are the background's tiles */
extern u16 zunits;                              /* how many of the ZUNITS units it may use */
void zoom_clear(void);
void zoom_range(u16 low);                       /* the first unit it may use from now on */
void zoom_drop(u16 col);                        /* a set of colours has changed what it is on the console: fetch its art anew */
void zoom_look(const volatile u16 *list);
void zoom_take(u16 room);
u16 zoom_emit(u16 (*sat)[4],u16 n,u16 top);     /* top: sprites of at least this priority (0-3) go before the front layer */
struct zpuff { s16 x,y; u16 tile; u8 size,pad; };
u16 zoom_puffs(struct zpuff *o,u16 most);
