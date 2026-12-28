/* SPDX-License-Identifier: GPL-3.0-or-later */
    .section .jump,"ax"
    .long 0x00fffffc, init
    .rept 26
    .long fault
    .endr
    .long idle, idle, vblank, idle      /* levels 4, 5, 6 the end of a picture, 7 */
    .rept 32
    .long fault
    .endr
    .text
idle:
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

/* u32 ov_cells(t,raw,am,mp,col*2,kind,ovv): one row of text in a change of scene. See over() in game.c */
    .globl ov_cells
    .macro ovcell k
    move.w -4+\k(%a0),%d0
    cmp.w -4+\k(%a1),%d0
    beq.s 9f
    move.w %d0,%d1
    and.w %d4,%d1
    move.b (%a3,%d1.w),%d2
    beq.s 8f
    move.w -4+\k(%a1),%d1
    and.w %d4,%d1
    move.b (%a3,%d1.w),%d3
    beq.s 8f
    move.w %d0,-4+\k(%a1)
    cmp.b %d2,%d3
    beq.s 9f
    addq.w #1,%a6
    moveq #0,%d0
    add.b %d2,%d2
    addx.w %d0,%d6
    add.b %d3,%d3
    subx.w %d0,%d6
    move.w %d7,%d1
    .if \k
    addq.w #2,%d1
    .endif
    and.w #126,%d1
    move.w (%a4,%d1.w),%d0
    tst.b %d2
    bmi.s 7f
    cmp.b #4,%d2
    bcs.s 5f
    move.w %d0,%d3
    and.w #0x7ff,%d3
    beq.s 6f
    cmp.b #4,%d2
    bne.s 7f
5:  move.w 2(%a5),%d0
    bra.s 7f
6:  move.w (%a5,%d2.w),%d0
7:  move.w %d0,(%a2,%d1.w)
    bra.s 9f
8:  bset #16,%d4
9:
    .endm
ov_cells:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a2/%a4
    move.l 64(%sp),%d7
    move.l 68(%sp),%a3
    move.l 72(%sp),%a5
    move.l #511,%d4
    moveq #0,%d2
    moveq #19,%d5
    move.w ovn,%d6
    suba.l %a6,%a6
1:  cmpm.l (%a0)+,(%a1)+
    bne.s 3f
2:  addq.w #4,%d7
    dbf %d5,1b
    move.w %d6,ovn
    move.l %d4,%d0
    move.w %a6,%d0
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
3:  ovcell 0
    ovcell 2
    bra 2b
