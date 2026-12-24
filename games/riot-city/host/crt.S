/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A few of the arcade's own instructions belong here, where a routine has been moved out to go faster. They are not in this source: the
   converter copies them from the owner's ROMs. from: address in the arcade program */
    .macro ARCADE from,n
9999: .space \n
    .pushsection .fills,"",@progbits
    .long 9999b,\from,\n
    .popsection
    .endm
    .section .jump,"ax"
    jmp init                    /* 0 power on */
    jmp vblank                  /* 1 end of picture, in place of the arcade's interrupt 4 */
    jmp palettes                /* 2 0x3154 load palettes */
    jmp objects                 /* 3 0x3fce build the sprite list */
    jmp swap_palette            /* 4 0x329e queue a palette change */
    jmp collide                 /* 5 0x6aea who hits whom */
    jmp sorted                  /* 6 0x3d94 run each object's animation script and list them by depth */
    jmp split                   /* 7 line interrupt */
    jmp options_menu            /* 8 0x2744 the arcade's test menu */
    .text
split:                          /* framed screens: the window has covered the top rows, now it is to cover the bottom ones */
    move.w frame_low.w,0xc00004
    rte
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
    lea 0xffffc200.w,%sp
    jsr setup
    lea 0xffffc200.w,%sp
    jmp 0x11c0
options_menu:
    movem.l %d0-%d7/%a0-%a6,-(%sp)
    jsr options
    movem.l (%sp)+,%d0-%d7/%a0-%a6
    rts
    .global arcade              /* arcade(routine,d0,d1): call one of the arcade program's own routines */
arcade:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%d0-%d2
    movea.l %d0,%a0
    move.l %d1,%d0
    move.l %d2,%d1
    jsr (%a0)
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
vblank:
    movem.l %d0-%d7/%a0-%a6,-(%sp)
    jsr picture
    jmp 0x1986
palettes:
    jsr 1f
    movem.l %d0-%d7/%a0-%a6,-(%sp)
    jsr new_palettes
    movem.l (%sp)+,%d0-%d7/%a0-%a6
    rts
1:  ARCADE 0x3154,8
    jmp 0x315c
objects:
    movem.l %d0-%d7/%a0-%a6,-(%sp)
    pea -128(%fp)
    jsr build
    addq.l #4,%sp
    movem.l (%sp)+,%d0-%d7/%a0-%a6
    rts
swap_palette:
    movem.l %d0-%d2/%a0-%a1/%a4,-(%sp)
    move.w %d1,-(%sp)
    clr.w -(%sp)
    move.w %d0,-(%sp)
    clr.w -(%sp)
    jsr swap_sprite_palette
    addq.l #8,%sp
    movem.l (%sp)+,%d0-%d2/%a0-%a1/%a4
    cmpi.w #4,0xffffee4c.w
    jmp 0x32a4
/* The arcade tests all 64 objects against each other. Only the ones that can touch are worth testing, and
   nothing in the test changes which those are, so list them once. Same order, same results. */
collide:
#ifdef TIMED
    move.w #9,0x2f0000
#endif
    ARCADE 0x6aea,8
    moveq #63,%d1
    moveq #0,%d0
    lea hitlist,%a0
1:  tst.b (%a5)
    bpl.s 3f
    ARCADE 0x6afe,22         /* set up its place in the hit lists */
    move.b (%a5),%d2
    not.b %d2
    andi.b #0xc1,%d2
    bne.s 3f
    tst.b 6656(%a5)
    beq.s 3f
    move.w %a5,(%a0)+
3:  addq.w #4,%a5
    dbra %d1,1b
    clr.w (%a0)
    lea hitlist,%a0
    /* Work out each one's attack list and the box it can be hit in, once */
    lea targets,%a2
    lea attackers,%a3
4:  move.w (%a0)+,%d0
    beq 5f
    movea.w %d0,%a5
    movea.l 0x28030,%a1
    moveq #0,%d0
    move.b 256(%a5),%d0
    lsl.w #2,%d0
    movea.l (%a1,%d0.w),%a1
    moveq #0,%d0
    move.b 257(%a5),%d0
    lsl.w #2,%d0
    movea.l (%a1,%d0.w),%a1
    moveq #0,%d0
    move.b 258(%a5),%d0
    lsl.w #2,%d0
    movea.l (%a1,%d0.w),%a1
    moveq #0,%d0
    move.b 6656(%a5),%d0
    lsl.w #3,%d0
    lea -8(%a1,%d0.w),%a1
    movea.l (%a1)+,%a4
    tst.w (%a4)
    beq.s 1f
    move.w %a5,(%a3)+
    move.l %a4,(%a3)+
1:  movea.l (%a1),%a1
    move.b (%a1),%d0
    beq.s 4b
    move.w %a5,(%a2)+
    move.b %d0,(%a2)+
    move.b 6657(%a5),(%a2)+
    moveq #0,%d0
    move.b 1(%a1),%d0
    move.w %d0,(%a2)+           /* boxes */
    addq.l #4,%a1
    move.w 1280(%a5),%d0
    btst #5,1(%a5)
    bne.s 2f
    add.w (%a1)+,%d0
    move.w %d0,(%a2)+
    add.w (%a1)+,%d0
    move.w %d0,(%a2)+
    bra.s 3f
2:  sub.w (%a1)+,%d0
    move.w %d0,2(%a2)
    sub.w (%a1)+,%d0
    move.w %d0,(%a2)
    addq.l #4,%a2
3:  move.w 1536(%a5),%d0
    add.w (%a1)+,%d0
    move.w %d0,(%a2)+
    add.w (%a1)+,%d0
    move.w %d0,(%a2)+
    move.w 1792(%a5),%d0
    add.w (%a1)+,%d0
    move.w %d0,(%a2)+
    add.w (%a1)+,%d0
    move.w %d0,(%a2)+
    bra 4b
5:  clr.w (%a2)
    clr.w (%a3)
    /* Each attacker against each target. Anything that might touch goes to the game's own test */
    lea attackers,%a3
6:  move.w (%a3)+,%d0
    beq 9f
    movea.w %d0,%a5
    movea.l (%a3)+,%a0
    move.l %a3,hit_i
    jsr 0x6b94
    movea.l hit_i,%a3
    lea targets,%a2
7:  move.w (%a2)+,%d0
    beq.s 6b
    movea.w %d0,%a5
    move.b -55(%fp),%d1
    move.b (%a2)+,%d0
    and.b %d1,%d0
    beq.s 71f
    move.b (%a2)+,%d0
    eor.b %d1,%d0
    bmi.s 72f
    cmpi.w #1,(%a2)+
    bne.s 75f
    cmpi.w #1,-50(%fp)
    bne.s 75f
    lea -48(%fp),%a1
    move.w (%a2)+,%d0           /* target low <= attack high */
    cmp.w 2(%a1),%d0
    bgt.s 73f
    move.w (%a2)+,%d0           /* target high >= attack low */
    cmp.w (%a1),%d0
    blt.s 74f
    move.w (%a2)+,%d0
    cmp.w 6(%a1),%d0
    bgt.s 76f
    move.w (%a2)+,%d0
    cmp.w 4(%a1),%d0
    blt.s 77f
    subq.l #8,%a2
75: move.l %a2,hit_j
    move.l %a3,hit_i
    jsr 0x6c18
    movea.l hit_i,%a3
    movea.l hit_j,%a2
    lea 12(%a2),%a2
    bra.s 7b
71: lea 15(%a2),%a2
    bra.s 7b
72: lea 14(%a2),%a2
    bra.s 7b
73: lea 10(%a2),%a2
    bra.s 7b
74: addq.l #8,%a2
    bra.s 7b
76: addq.l #6,%a2
    bra 7b
77: addq.l #4,%a2
    bra 7b
9:  unlk %fp
#ifdef TIMED
    move.w #0x89,0x2f0000
#endif
    rts
    .comm hitlist,132,2
    .comm targets,64*18+2,2
    .comm attackers,64*6+2,2
    .comm hit_i,4,2
    .comm hit_j,4,2

/* ---- the arcade's objects, back to front in the list, front to back here */
    .equ FRAMES,0xc0020
    .equ GFX,0xc0d80
/* place(order, n) */
place:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movea.l 48(%sp),%a6
    move.l 52(%sp),%d0
    add.w %d0,%d0
    adda.w %d0,%a6
    lsr.w #1,%d0
    clr.b waiting.w
    lea obs.w,%a3
    movea.l visat.w,%a4
    subq.w #1,%d0
    bmi 9f
1:  move.w %d0,-(%sp)
    movea.w -(%a6),%a5
    move.w %a5,4(%a3)
    adda.w #0xced4,%a5
    movea.l 0x300(%a5),%a0
    move.w (%a0),%d0
    move.w %d0,6(%a3)
    move.w %a4,(%a3)
    clr.b seen.w
    bsr onepose
    move.w %a4,%d0
    sub.w (%a3),%d0
    bne.s 2f
    bclr #0,(%a5)               /* out of sight */
    tst.b seen.w
    beq.s 4f
    bset #0,(%a5)
4:
    move.w 4(%a3),%d0
    lsr.w #1,%d0
    lea last.w,%a0
    clr.w (%a0,%d0.w)
    bra.s 3f
2:  bclr #0,(%a5)               /* it may show in the wider picture and yet be out of the arcade's sight */
    tst.b seen.w
    beq.s 5f
    bset #0,(%a5)
5:  ext.l %d0
    divu #12,%d0
    move.w %d0,2(%a3)
    btst #4,(%a5)
    seq 8(%a3)
    move.b %d7,9(%a3)
    or.b %d7,waiting.w
    lea 10(%a3),%a3
3:  move.w (%sp)+,%d0
    dbra %d0,1b
9:  move.l %a4,visat.w
    move.l %a3,%d0
    sub.l #obs,%d0
    divu #10,%d0
    move.w %d0,nobs.w
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
/* pose(o, id) */
pose:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l 48(%sp),%d0
    movea.w %d0,%a5
    adda.w #0xced4,%a5
    move.l 52(%sp),%d0
    movea.l visat.w,%a4
    bsr onepose
    move.l %a4,visat.w
    moveq #0,%d0
    move.b %d7,%d0
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
/* object a5, pose d0, list a4 -> list a4, d7 = art missing. Uses all but a3, a5, a6 */
onepose:
    moveq #0,%d7
    lea FRAMES,%a2
    movea.l (%a2,%d0.w),%a2
    move.w (%a2)+,%d6
    beq 90f
    move.w 0x500(%a5),%d4
    sub.w #192,%d4
    move.w 0x600(%a5),%d5
    sub.w 0x700(%a5),%d5
    clr.w xo.w                  /* what is fixed to the screen does not follow the view */
    move.b (%a5),%d1
    btst #4,%d1
    beq.s 2f
    move.w xoff.w,xo.w
    lea scr.w,%a0
    move.b scrsel.w,%d2
    eor.b %d2,%d1
    btst #3,%d1
    beq.s 1f
    addq.l #4,%a0
1:  add.w (%a0)+,%d4
    sub.w (%a0),%d5
2:  cmpi.w #-320,%d4            /* no pose reaches this far */
    blt 90f
    cmpi.w #640,%d4
    bgt 90f
    move.w %d6,%d0              /* start from the last part */
    add.w %d0,%d0
    add.w %d6,%d0
    lsl.w #2,%d0
    adda.w %d0,%a2
    subq.w #1,%d6
3:  lea -12(%a2),%a2
    cmpa.l #vis+90*12,%a4
    bcc 90f
    move.b 10(%a2),%d2
    move.b 1(%a5),%d1
    eor.b %d1,%d2
    move.w 4(%a2),%d0
    btst #5,%d2
    beq.s 4f
    move.w 6(%a2),%d0
4:  add.w %d4,%d0
    cmpi.w #336,%d0
    bge 80f
    move.w (%a2),%d3
    btst #4,%d2
    beq.s 5f
    move.w 2(%a2),%d3
5:  add.w %d5,%d3
    cmpi.w #224,%d3
    bge 80f
    lea GFX,%a1
    adda.w 8(%a2),%a1
    move.w (%a1),%d1            /* these limits are the arcade's: the game acts only on what is in sight */
    add.w %d0,%d1
    cmpi.w #-16,%d1
    ble 80f
    swap %d1
    move.w 2(%a1),%d1
    add.w %d3,%d1
    bmi 80f
    swap %d1
    cmpi.w #328,%d0
    bge.s 5f
    cmpi.w #8,%d1
    blt.s 5f
    st seen.w
5:
    tst.w 4(%a1)                /* nothing to draw, but it is there: the wire in stage 1 */
    beq 80f
    move.w 8(%a2),(%a4)
    sub.w xo.w,%d0
    move.w %d0,2(%a4)
    move.w %d3,4(%a4)
    move.b 11(%a2),%d0          /* colour and priority, some of it perhaps from the object */
    move.b 1(%a5),%d1
    andi.b #13,%d1
    beq.s 7f
    moveq #0,%d3
    btst #3,%d1
    beq.s 6f
    andi.b #0xc0,%d0
    moveq #0x3f,%d3
6:  btst #2,%d1
    beq.s 6f
    andi.b #0x3f,%d0
    ori.b #0xc0,%d3
6:  and.b 3(%a5),%d3
    or.b %d3,%d0
    btst #0,%d1
    beq.s 7f
    move.b 0xffffced0.w,%d3
    andi.b #0xc0,%d3
    add.b %d3,%d0
7:  moveq #0x3f,%d3
    and.b %d0,%d3
    move.b %d3,8(%a4)
    lea sline.w,%a0
    move.w %d3,%d1
    add.w %d1,%d1
    move.w (%a0,%d1.w),%d1
    cmpi.b #0xc0,%d0
    bcs.s 8f
    ori.w #0x8000,%d1
8:  btst #4,%d2
    beq.s 1f
    ori.w #0x1000,%d1
1:  btst #5,%d2
    beq.s 1f
    ori.w #0x800,%d1
1:  move.w %d1,6(%a4)
    lsr.b #4,%d2
    andi.b #3,%d2
    move.b %d2,9(%a4)
    move.w 8(%a2),%d0           /* is its art in video memory in this colour? */
    lsr.w #3,%d0
    lea head.w,%a0
    move.w (%a0,%d0.w),%d0
    beq.s 3f
1:  movea.w %d0,%a0
    cmp.b 6(%a0),%d3
    beq.s 2f
    move.w 2(%a0),%d0
    bne.s 1b
3:  moveq #1,%d7
    bra.s 4f
2:  move.b now.w,7(%a0)
    tst.b 8(%a0)
    bne.s 4f
    moveq #1,%d7
4:  move.w %d0,10(%a4)
    lea 12(%a4),%a4
80: dbra %d6,3b
90: rts

/* emit(top): console sprites for the objects whose fixed-to-screen flag matches */
emit:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l 48(%sp),%d0
    neg.b %d0
    move.b %d0,emit_top.w
    move.w nsat.w,%d6
    move.w %d6,%d0
    lsl.w #3,%d0
    lea sat.w,%a6
    adda.w %d0,%a6
    lea obs.w,%a3
    move.w nobs.w,%d7
    beq 90f
1:  move.b emit_top.w,%d0
    cmp.b 8(%a3),%d0
    bne 80f
    tst.b 9(%a3)
    bne.s 11f
    move.w 4(%a3),%d0
    lsr.w #1,%d0
    lea last.w,%a0
    move.w 6(%a3),%d1
    addq.w #1,%d1
    move.w %d1,(%a0,%d0.w)
11: movea.w (%a3),%a4
    move.w 2(%a3),%d0
2:  move.w %d0,-(%sp)
    move.w 10(%a4),%d0
    beq 70f
    movea.w %d0,%a0
    tst.b 8(%a0)
    beq 70f
    move.w 6(%a4),%d3
    add.w 4(%a0),%d3            /* tile word */
    lea GFX,%a1
    adda.w (%a4),%a1
    move.w 6(%a1),%d2           /* pieces */
    movea.l 8(%a1),%a2
    move.b 9(%a4),%d0
    beq.s 4f
    move.w %d2,%d1
    lsl.w #3,%d1
    btst #0,%d0
    beq.s 3f
    adda.w %d1,%a2
3:  btst #1,%d0
    beq.s 4f
    adda.w %d1,%a2
    adda.w %d1,%a2
4:  move.w 2(%a4),%d4
    move.w 4(%a4),%d5
    cmpi.w #-7,%d4
    blt.s 6f
    cmpi.w #-7,%d5
    blt.s 6f
    move.w (%a1),%d0
    add.w %d4,%d0
    cmpi.w #328,%d0
    bge.s 6f
    move.w 2(%a1),%d0
    add.w %d5,%d0
    cmpi.w #232,%d0
    bge.s 6f
    move.w %d6,%d0
    add.w %d2,%d0
    cmpi.w #80,%d0
    bgt.s 6f
    subq.w #1,%d2
5:  move.w (%a2)+,%d0           /* all of it is on screen */
    add.w %d5,%d0
    move.w %d0,(%a6)+
    move.w (%a2)+,%d0
    addq.w #1,%d6
    or.w %d6,%d0
    move.w %d0,(%a6)+
    move.w (%a2)+,%d0
    add.w %d3,%d0
    move.w %d0,(%a6)+
    move.w (%a2)+,%d0
    add.w %d4,%d0
    move.w %d0,(%a6)+
    dbra %d2,5b
    bra.s 70f
6:  subq.w #1,%d2
61: movem.w (%a2)+,%d0-%d1/%a0-%a1
    add.w %d5,%d0
    cmpi.w #96,%d0
    ble.s 69f
    cmpi.w #352,%d0
    bge.s 69f
    move.w %a1,%d1
    add.w %d4,%d1
    cmpi.w #448,%d1
    bge.s 69f
    movea.w %d1,%a1
    cmpi.w #128,%d1
    bge.s 62f
    move.w -6(%a2),%d1          /* off the left side? */
    lsr.w #7,%d1
    andi.w #0x18,%d1
    addq.w #8,%d1
    add.w %a1,%d1
    cmpi.w #128,%d1
    ble.s 69f
62: cmpi.w #80,%d6
    bge.s 69f
    move.w %d0,(%a6)+
    addq.w #1,%d6
    move.w -6(%a2),%d1
    or.w %d6,%d1
    move.w %d1,(%a6)+
    adda.w %d3,%a0
    move.w %a0,(%a6)+
    move.w %a1,(%a6)+
69: dbra %d2,61b
70: lea 12(%a4),%a4
    move.w (%sp)+,%d0
    subq.w #1,%d0
    bne 2b
80: lea 10(%a3),%a3
    subq.w #1,%d7
    bne 1b
90: move.w %d6,nsat.w
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
    .comm emit_top,2,2
    .comm seen,2,2
    .comm xo,2,2
    .globl place,pose,emit

/* The arcade program builds this list from nothing for every picture. The order depends only on depth (farthest first) and
   then object number, so begin with the last picture's list, which is nearly right already. fp-128: list, ced2: count */
sorted:
    moveq #63,%d7
    lea 0xffffced4+252,%a5
    lea omark,%a4
    lea 64(%a4),%a4             /* mark: 0 not listed, 1 in the old list, 2 and 3 the same but drawn now */
    move.w order_n,%d6
1:  subq.l #1,%a4
    moveq #0,%d0
    move.b (%a5),%d0
    not.b %d0
    andi.b #0xc0,%d0
    bne 8f
    btst #4,0xffffced0.w
    beq.s 2f
    btst #4,(%a5)
    bne 8f
    btst #1,(%a5)
    bne 8f
2:  bclr #7,1(%a5)
    bne.s 3f
    btst #6,1(%a5)
    bne.s 5f
    tst.b 259(%a5)
    beq.s 5f
    subq.b #1,259(%a5)
    bne.s 5f
    addq.l #2,768(%a5)
    movem.l %d6-%d7/%a4,-(%sp)
    jsr 0x3ed4
    bra.s 4f
3:  ARCADE 0x3dfc,60         /* a new animation script: look it up */
    movem.l %d6-%d7/%a4,-(%sp)
    jsr 0x3ed8
4:  movem.l (%sp)+,%d6-%d7/%a4
5:  btst #5,(%a5)
    bne.s 8f
    tst.b (%a4)
    bne.s 6f
    move.w %d7,%d0              /* new: add it to the end of the old list */
    lsl.w #2,%d0
    lea order,%a0
    move.w %d0,(%a0,%d6.w)
    addq.w #2,%d6
6:  move.b #2,(%a4)
8:  subq.l #4,%a5
    dbra %d7,1b
    /* put it in order, dropping what is not drawn */
    lea order,%a0
    lea order,%a1
    lea 0xffffced4+0x700,%a5
    lea omark,%a4
    move.w %d6,%d7
    lsr.w #1,%d7
    bra.s 7f
1:  move.w (%a0)+,%d0
    move.w %d0,%d1
    lsr.w #2,%d1
    cmpi.b #2,(%a4,%d1.w)
    beq.s 2f
    clr.b (%a4,%d1.w)
    bra.s 7f
2:  move.b #1,(%a4,%d1.w)
    move.w (%a5,%d0.w),%d2      /* depth */
    movea.l %a1,%a2
3:  cmpa.l #order,%a2
    beq.s 5f
    move.w -(%a2),%d3
    cmp.w (%a5,%d3.w),%d2
    blt.s 4f
    bgt.s 31f
    cmp.w %d3,%d0
    bhi.s 4f
31: move.w %d3,2(%a2)
    bra.s 3b
4:  addq.l #2,%a2
5:  move.w %d0,(%a2)
    addq.l #2,%a1
7:  dbra %d7,1b
    move.l %a1,%d0
    sub.l #order,%d0
    move.w %d0,order_n
    move.w %d0,%d1
    lsr.w #1,%d1
    move.w %d1,0xffffced2.w
    beq.s 9f
    lea order,%a0
    lea -128(%fp),%a1
    subq.w #1,%d1
8:  move.w (%a0)+,(%a1)+
    dbra %d1,8b
9:  rts
    .comm order,130,2
    .comm order_n,2,2
    .comm omark,64,2
    .globl waiting

