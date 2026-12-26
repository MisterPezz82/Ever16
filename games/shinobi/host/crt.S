/* SPDX-License-Identifier: GPL-3.0-or-later */
    .section .jump,"ax"
    .long 0x00fffffc, init
    .rept 26
    .long fault
    .endr
    .long line, idle, vblank, idle      /* levels 4, 5, 6 the end of a picture, 7 */
    .rept 32
    .long fault
    .endr
    .text
idle:
    rte
line:                               /* line 174, see helicopter() in game.c */
    move.l #0x40000010,0xc00004
    move.w split_v,0xc00000
    rte
fault:
    move.w #0x2700,%sr
    move.l #0xc0000000,0xc00004
    move.w #0x000e,0xc00000             /* red */
1:  bra.s 1b
init:
    move.w #0x2700,%sr
    moveq #15,%d0
    and.b 0xa10001,%d0
    beq.s 1f
    move.l #0x53454741,0xa14000
1:  lea 0xff0000,%a0
    move.w #0x3fff,%d0
    moveq #0,%d1
2:  move.l %d1,(%a0)+
    dbra %d0,2b
    jsr setup
    jmp run
vblank:
    movem.l %d0-%d1/%a0-%a1,-(%sp)
    jsr picture
    movem.l (%sp)+,%d0-%d1/%a0-%a1
    rte

/* objects(looks,rows): the arcade's list says where in the sprite memory a sprite's first row begins, how far apart rows are, and which
   lines it covers. Finds the picture that row is of. looks: for each of 16 banks, the table of what row begins at each address */
    .global objects
objects:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movea.l 48(%sp),%a4
    movea.l 52(%sp),%a3
    lea 0x2f0000,%a0
    lea obs.w,%a1
    moveq #62,%d0
    move.w %d0,%a5
1:  move.w 4(%a0),%d1
    bmi 9f
    btst #14,%d1
    bne 8f
    move.w (%a0),%d0            /* lines */
    moveq #0,%d3
    move.b %d0,%d3
    lsr.w #8,%d0
    sub.w %d3,%d0
    ble 8f
    move.w 8(%a0),%d4           /* bank and colours */
    move.b %d1,%d2
    beq 10f                     /* one row again and again: a rectangle over everything */
    ext.w %d2                   /* the pitch. Below 0: upside down */
    move.w 6(%a0),%d6
    add.w %d2,%d6
    move.w %d2,%d5
    bpl.s 2f
    neg.w %d5
2:  btst #8,%d1
    beq.s 2f
    addq.w #1,%d6
    sub.w %d5,%d6
2:  move.w %d4,%d7
    lsr.w #6,%d7
    andi.w #0x3c,%d7
    movea.l (%a4,%d7.w),%a6
    moveq #0,%d7
    move.w %d6,%d7
    add.l %d7,%d7
    moveq #0,%d6
    move.w (%a6,%d7.l),%d6
    beq.s 7f
    lsl.l #3,%d6
    lea (%a3,%d6.l),%a6
3:  cmp.b 3(%a6),%d5
    bne.s 5f
    moveq #0,%d6
    move.b 4(%a6),%d6
    moveq #0,%d7
    move.b 2(%a6),%d7
    tst.w %d2
    bmi.s 4f
    sub.w %d7,%d6
    cmp.w %d0,%d6
    blt.s 5f
    sub.w %d7,%d3
    bra.s 6f
4:  addq.w #1,%d7
    cmp.w %d0,%d7
    blt.s 5f
    sub.w %d7,%d6
    sub.w %d6,%d3
    bra.s 6f
5:  tst.b 5(%a6)
    beq.s 7f
    addq.l #8,%a6
    bra.s 3b
7:  addq.w #1,stat_norec.w
    bra.s 8f
6:  move.w %a0,(%a1)+           /* its place in the list, times 16 */
    move.w (%a6),(%a1)+
    move.w 2(%a0),%d7
    andi.w #511,%d7
    subi.w #0xb8,%d7
    move.w %d7,(%a1)+
    move.w %d3,(%a1)+
    addq.l #4,%a1
    moveq #63,%d7
    and.b %d4,%d7
    move.b %d7,(%a1)+
    lsr.w #7,%d1                /* 2: mirrored, 1: upside down */
    andi.w #2,%d1
    tst.w %d2
    bpl.s 2f
    addq.w #1,%d1
2:  move.b %d1,(%a1)+
    lsr.b #6,%d4
    move.b %d4,(%a1)+
    addq.l #3,%a1
    bra.s 8f
10: move.w (%a0),%d7            /* an endless rectangle: over everything, or one of two black bars, see over() in game.c */
    cmpi.w #0xdf00,%d7
    beq.s 12f
    tst.b %d7
    bne.s 11f
    move.w %d7,bar_top
    bra.s 8f
11: move.w %d7,bar_low
    bra.s 8f
12: andi.b #63,%d4
    addq.b #1,%d4
    move.b %d4,fullpal
8:  lea 16(%a0),%a0
    subq.w #1,%a5
    move.w %a5,%d0
    bpl 1b
9:  suba.l #obs,%a1             /* 18 bytes each */
    move.w %a1,%d0
    moveq #0,%d1
    move.w %d0,%d1
    divu.w #18,%d1
    move.w %d1,nobs.w
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

/* known: find each object's art. Returns whether any has to be fetched */
    .global known
known:
    movem.l %d2-%d4/%a2-%a4,-(%sp)
    lea obs.w,%a0
    lea head,%a4
    movea.l gfxbase.w,%a3
    move.b now.w,%d4
    moveq #0,%d0
    move.w nobs.w,%d3
    beq.s 9f
    subq.w #1,%d3
1:  move.w 2(%a0),%d1
    lsr.w #3,%d1
    move.w (%a4,%d1.w),%d1
    beq.s 4f
    move.b 12(%a0),%d2
2:  movea.w %d1,%a1
    cmp.b 6(%a1),%d2
    beq.s 3f
    move.w 2(%a1),%d1
    bne.s 2b
4:  move.w 2(%a0),%d2           /* no art. A picture with nothing in it needs none */
    tst.w 4(%a3,%d2.w)
    sne 15(%a0)
    bra.s 5f
3:  move.b %d4,7(%a1)
    cmpi.b #1,8(%a1)
    sne 15(%a0)
5:  or.b 15(%a0),%d0
    move.w %d1,16(%a0)
    lea 18(%a0),%a0
    dbra %d3,1b
9:  andi.l #1,%d0
    movem.l (%sp)+,%d2-%d4/%a2-%a4
    rts

/* emit(top): the console sprites of all objects, the last in front, from sat[nsat] on. Pieces off the screen are left out */
    .global emit
emit:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.w 50(%sp),%d7          /* priority from which they go before the front layer */
    swap %d7
    move.w nsat.w,%d6
    move.w nobs.w,%d7
    beq 9f
    lea obs.w,%a0
    move.w %d7,%d0
    add.w %d0,%d0
    adda.w %d0,%a0
    lsl.w #3,%d0
    adda.w %d0,%a0
    subq.w #1,%d7
    movea.l gfxbase.w,%a3
    lea last.w,%a5
    move.w %d6,%d0
    lsl.w #3,%d0
    lea sat.w,%a4
    adda.w %d0,%a4
1:  lea -18(%a0),%a0
    move.w 16(%a0),%d0
    beq 8f
    movea.w %d0,%a1
    tst.b 8(%a1)
    beq 8f
    move.w 2(%a0),%d1
    lea (%a3,%d1.w),%a2
    move.w 4(%a0),%d4
    move.w 6(%a0),%d5
    tst.b 15(%a0)
    bne.s 2f
    move.w (%a0),%d0            /* note it for when its next art has to wait */
    lea (%a5,%d0.w),%a6
    move.w %d1,(%a6)+
    move.w %d4,(%a6)+
    move.w %d5,(%a6)+
    move.w 12(%a0),(%a6)
2:  moveq #0,%d0
    move.b 12(%a0),%d0
    add.w %d0,%d0
    lea sline.w,%a6
    move.w (%a6,%d0.w),%d3
    add.w 4(%a1),%d3
    swap %d7
    cmp.b 14(%a0),%d7
    bhi.s 3f
    ori.w #0x8000,%d3
3:  swap %d7
    movem.w (%a2)+,%d0-%d1      /* width, height */
    addq.l #2,%a2
    move.w (%a2)+,%d2           /* pieces */
    movea.l (%a2),%a2
    btst #0,13(%a0)
    beq.s 4f
    ori.w #0x1000,%d3
    move.w %d2,%a6
    adda.w %a6,%a6
    adda.w %a6,%a6
    adda.w %a6,%a6
    adda.w %a6,%a2
4:  btst #1,13(%a0)
    beq.s 5f
    ori.w #0x0800,%d3
    move.w %d2,%a6
    adda.w %a6,%a6
    adda.w %a6,%a6
    adda.w %a6,%a6
    adda.w %a6,%a6
    adda.w %a6,%a2
5:  subq.w #1,%d2
    bmi.s 8f
    tst.w %d4                   /* all of it on the screen? */
    bmi.s 20f
    add.w %d4,%d0
    cmpi.w #320,%d0
    bgt.s 20f
    cmpi.w #-32,%d5
    ble.s 20f
    add.w %d5,%d1
    cmpi.w #224,%d1
    bgt.s 20f
    move.w %d6,%d0
    add.w %d2,%d0
    cmpi.w #79,%d0
    bgt.s 20f
6:  move.w (%a2)+,%d0
    add.w %d5,%d0
    move.w %d0,(%a4)+
    addq.w #1,%d6
    move.w (%a2)+,%d0
    or.w %d6,%d0
    move.w %d0,(%a4)+
    move.w (%a2)+,%d0
    add.w %d3,%d0
    move.w %d0,(%a4)+
    move.w (%a2)+,%d0
    add.w %d4,%d0
    move.w %d0,(%a4)+
    dbra %d2,6b
8:  dbra %d7,1b
9:  move.w %d6,nsat.w
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
20: movem.w (%a2)+,%d0-%d1/%a1/%a6      /* some of it is not: look at each piece */
    add.w %d5,%d0
    cmpi.w #96,%d0
    ble.s 23f
    cmpi.w #352,%d0
    bge.s 23f
    adda.w %d4,%a6
    cmpa.w #448,%a6
    bge.s 23f
    cmpa.w #128,%a6
    bge.s 22f
    lsr.w #7,%d1                /* off the left side? */
    andi.w #0x18,%d1
    addq.w #8,%d1
    add.w %a6,%d1
    cmpi.w #128,%d1
    ble.s 23f
    move.w -6(%a2),%d1
22: cmpi.w #80,%d6
    bge.s 8b
    move.w %d0,(%a4)+
    addq.w #1,%d6
    or.w %d6,%d1
    move.w %d1,(%a4)+
    adda.w %d3,%a1
    move.w %a1,(%a4)+
    move.w %a6,(%a4)+
23: dbra %d2,20b
    bra.s 8b

/* u32 ov_cells(t,raw,am,col*2,kind,ovv): one row of text in a change of scene. See over() in game.c */
    .globl ov_cells
    .macro ovcell k
    move.w -4+\k(%a0),%d0
    move.w -4+\k(%a1),%d3
    cmp.w %d0,%d3
    beq.s 9f
    move.w %d0,%d2
    and.w %d4,%d2
    move.b (%a3,%d2.w),%d2
    beq.s 8f
    and.w %d4,%d3
    move.b (%a3,%d3.w),%d3
    beq.s 8f
    move.w %d0,-4+\k(%a1)
    addq.w #1,%a6
    add.b %d3,%d3               /* the top bit: one of the change's own cells */
    subx.w %d5,%d6
    add.b %d2,%d2
    addx.w %d5,%d6
    ext.w %d2
    move.w %d7,%d1
    .if \k
    addq.w #2,%d1
    .endif
    and.w #126,%d1
    move.w (%a5,%d2.w),(%a2,%d1.w)
    bra.s 9f
8:  bset #16,%d4
9:
    .endm
ov_cells:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a2
    move.l 60(%sp),%d7
    movem.l 64(%sp),%a3/%a5
    move.l #511,%d4
    moveq #0,%d5
    move.w ovn,%d6
    suba.l %a6,%a6
    .rept 20
    cmpm.l (%a0)+,(%a1)+
    beq 1f
    ovcell 0
    ovcell 2
1:  addq.w #4,%d7
    .endr
    move.w %d6,ovn
    move.l %d4,%d0
    move.w %a6,%d0
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

/* u32 ov_fast(t,raw,tab,mask): the same for all rows of the mask at once, none of which has text to be seen. tab: a map word for each text code, 0 text.
   Returns the rows where text has come. ov_n: cells done, a pair as one */
    .globl ov_fast
    .macro ovhalf k,cell
    and.w %d4,%d0
    add.w %d0,%d0
    move.w (%a3,%d0.w),%d2
    beq \cell
    moveq #\k,%d1
    add.w %d7,%d1
    and.w %d6,%d1
    move.w %d2,(%a2,%d1.w)
    .endm
ov_fast:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a1/%a3
    move.l 60(%sp),%d5
    move.w ovrow,%d3
    lsl.w #7,%d3
    movea.w %d3,%a5             /* the row of amap */
    move.w #511,%d4
    moveq #126,%d6
    move.w ovcol,%d7
    add.w %d7,%d7
    suba.l %a6,%a6
    clr.l -(%sp)
    moveq #0,%d3
10: lsr.l #1,%d5
    bcs.s 11f
    lea 128(%a0),%a0
    lea 80(%a1),%a1
    bra 12f
11: movea.l #amap,%a2
    adda.w %a5,%a2
    .set k,0
    .rept 20
    cmpm.l (%a0)+,(%a1)+
    beq.s 4f
    move.l -4(%a0),%d0
    move.l -4(%a1),%d3
    move.l %d0,-4(%a1)
    addq.w #1,%a6
    cmp.w %d0,%d3
    beq.s 3f
    ovhalf k+2,1f
3:  swap %d0
    swap %d3
    cmp.w %d0,%d3
    beq.s 4f
    ovhalf k,1f
    bra.s 4f
1:  move.l -4(%a0),%d0          /* text: left to text(), for which the pair has to look unknown */
    not.l %d0
    move.l %d0,-4(%a1)
    st (%sp)
4:
    .set k,k+4
    .endr
    moveq #78,%d1               /* the column at the edge is like the last */
    add.w %d7,%d1
    and.w %d6,%d1
    move.w (%a2,%d1.w),%d2
    addq.w #2,%d1
    and.w %d6,%d1
    move.w %d2,(%a2,%d1.w)
    lea 48(%a0),%a0
    tst.b (%sp)
    beq.s 12f
    clr.b (%sp)
    moveq #0,%d0
    move.w 2(%sp),%d1           /* rows done so far */
    bset %d1,%d0
    or.l %d0,ov_text
12: addq.w #1,2(%sp)
    move.w %a5,%d0
    add.w #128,%d0
    and.w #4095,%d0
    movea.w %d0,%a5
    cmp.w #28,2(%sp)
    bne 10b
    addq.l #4,%sp
    move.w %a6,%d0
    move.w %d0,ov_n
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
/* u16 ov_count(raw,kind): the change's cells on the screen */
    .globl ov_count
ov_count:
    movem.l 4(%sp),%a0-%a1
    move.l %d2,-(%sp)
    move.l %d3,-(%sp)
    moveq #0,%d0
    moveq #0,%d2
    move.w #279,%d3
1:  .rept 4
    move.w (%a0)+,%d1
    and.w #511,%d1
    move.b (%a1,%d1.w),%d1
    add.b %d1,%d1
    addx.w %d2,%d0
    .endr
    dbf %d3,1b
    move.l (%sp)+,%d3
    move.l (%sp)+,%d2
    rts
