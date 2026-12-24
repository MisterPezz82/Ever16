/* SPDX-License-Identifier: GPL-3.0-or-later   sim/both.sh: the arcade's processor busy in video memory. ffc000 errors, ffc002 rounds, ffc004 finished */
    .text
    .long 0xffff00,0x400
    .org 0x400
start: move.w #0x2700,%sr
    clr.w 0xffffc000.w
    clr.w 0xffffc002.w
    clr.w 0xffffc004.w
    move.w #0x1357,%d0
    moveq #0,%d6
1:  lea 0x400000,%a0
    lea 0x840000,%a1
    lea 0x410000,%a2
    move.w #255,%d7
2:  mulu #0x6255,%d0
    addq.w #7,%d0
    move.w %d0,%d1
    lsr.w #4,%d1
    move.w %d1,%d2
    andi.w #0x7ffe,%d1
    andi.w #0x0ffe,%d2
    move.w %d0,(%a0,%d1.w)
    move.w %d0,(%a1,%d2.w)
    move.w %d0,(%a2,%d2.w)
    cmp.w (%a0,%d1.w),%d0
    beq.s 3f
    addq.w #1,0xffffc000.w
3:  cmp.w (%a1,%d2.w),%d0
    beq.s 4f
    addq.w #1,0xffffc000.w
4:  cmp.w (%a2,%d2.w),%d0
    beq.s 5f
    addq.w #1,0xffffc000.w
5:  dbf %d7,2b
    addq.w #1,0xffffc002.w
    cmpi.w #12,0xffffc002.w
    bne 1b
    move.w #1,0xffffc004.w
6:  bra.s 6b
