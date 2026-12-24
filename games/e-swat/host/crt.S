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
    jmp vblank                  /* 1 end of picture, ahead of the arcade's interrupt 4 */
    jmp area_palette            /* 2 0x76c load the stage's palette set */
    jmp set_palette             /* 3 0x77c load a palette set by number */
    jmp list                    /* 4 0xa6ce make the sprite list */
    jmp waiting                 /* 5 0x658 wait for the end of the picture */
    jmp empty                   /* 6 0xa6b2 empty the sprite list */
    jmp split                   /* 7 line interrupt */
    jmp options_menu            /* 8 0x234e8 the arcade's test menu */
    jmp tas                     /* 9 stands in for TAS */
    jmp newthing                /* 10 0xbce6, 0xbe22 a slot for something the stage brings in */
    .text
/* The arcade looks whether it got a slot, but only after a call that upsets the answer, and with none left it writes the newcomer over
   its own list of slots. Here the answer stands: not zero for a slot */
newthing:
    jsr 0xbfa8
    beq.s 1f
    jsr 0xbfbe
    move.w %a6,%d1              /* the slot's address, never zero. The arcade leaves nothing of use in d1 */
1:  rts
/* The console does not let TAS write to its memory. Each one in the arcade program is replaced by an unused opcode, 0xa000 plus
   the same address bits, that lands here: (An), d(An) and short addresses, A0, A5 and A6 */
tas:
    movem.l %d0/%a0-%a1,-(%sp)
    movea.l 14(%sp),%a1
    move.w (%a1)+,%d0
    cmpi.w #0xa038,%d0
    beq.s 4f
    btst #2,%d0
    beq.s 2f                    /* A0 is as it was */
    movea.l %a5,%a0
    btst #0,%d0
    bne.s 2f
    movea.l %a6,%a0
2:  btst #5,%d0
    beq.s 3f
    adda.w (%a1)+,%a0
3:  bset #7,(%a0)
    move.l %a1,14(%sp)
    movem.l (%sp)+,%d0/%a0-%a1
    rte
4:  movea.w (%a1)+,%a0
    bra.s 3b
split:                          /* the last four rows stand still while the rest moves */
    move.l #0x40000010,0xc00004
1:  cmpi.b #192,0xc00008        /* change it between two lines */
    bcs.s 1b
    move.w split_y.w,0xc00000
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
    lea 0xffffc000.w,%sp        /* on top of this program's own memory; the arcade sets its own */
    jsr setup
    jmp 0x46c
vblank:
    movem.l %d0-%d7/%a0-%a6,-(%sp)
    jsr picture
    jmp 0x7e6
area_palette:
    movem.l %d1/%a0-%a1,-(%sp)
    ARCADE 0x76c,14             /* stage and area to the number of a palette set */
    move.w %d0,fit_want
    add.w %d0,%d0
    movem.l (%sp)+,%d1/%a0-%a1
1:  lea 0x4a076,%a0
    jmp 0x782
set_palette:
    movem.l %d0-%d1/%a0-%a1,-(%sp)
    move.l %d0,-(%sp)
    jsr menu_fit
    addq.l #4,%sp
    movem.l (%sp)+,%d0-%d1/%a0-%a1
    bra.s 1b
list:
    movem.l %d0-%d1/%a0-%a1,-(%sp)
    jsr objects
    movem.l (%sp)+,%d0-%d1/%a0-%a1
    rts
waiting:
    movem.l %d0-%d7/%a0-%a6,-(%sp)
    jsr wait
    movem.l (%sp)+,%d0-%d7/%a0-%a6
    rts
empty:
    clr.w nobs.w
    rts
options_menu:
    move.w #0x2700,%sr
    lea 0x0.w,%sp
    jsr options
    move.w #0x2700,%sr
    clr.b 0xffffc420.w
    jmp 0x4a2
    .global arcade              /* arcade(routine,d0,a0,a1): call one of the arcade program's own routines */
arcade:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%d0-%d1/%a0-%a1
    exg %d0,%d1                 /* d1 routine, d0 its number */
    movea.l %d1,%a2
    jsr (%a2)
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

/* objects: in place of the arcade's own list, 0xa6ce. 16 buckets of objects, the last in front. Same tests of what is in sight,
   for the game acts on them. What is in sight goes to obs[], 18 bytes each: object, graphic, x, y, the object's own x, y, palette, turned, priority, waits, art */
#define REC0 0x43f00
#define REC1 0x48500
#define TB 0x60000
    .global objects
objects:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
#ifdef TIMED
    move.w #9,0x2f0000
#endif
    lea obs.w,%a3
    movea.l TB+4,%a4            /* record -> graphic */
    lea 0xfffff000.w,%a5
    moveq #0,%d6                /* how many */
    moveq #15,%d7
1:  movea.l %a5,%a1
    move.w (%a1),%d5
    clr.w (%a1)+
    lsr.w #1,%d5
    beq 9f
    swap %d7
    move.w %d5,%d7
2:  movea.w (%a1)+,%a0
    movea.l 6(%a0),%a2
    moveq #0,%d0
    moveq #0,%d2
    moveq #0,%d3
    move.b 16(%a0),%d0
    move.w %d0,%d1
    add.w %d0,%d0
    add.w %d1,%d0
    add.w %d0,%d0
    tst.w 10(%a0)
    bne.s 3f
    move.b (%a2)+,%d3           /* a list: h, w, then 6 bytes each */
    move.b (%a2)+,%d2
    lea 2(%a2,%d0.w),%a2
    move.w 36(%a0),%d0
    move.w 32(%a0),%d1
    bra.s 5f
3:  add.w %d0,%d0               /* single ones, 12 bytes each: y, h, x, w */
    adda.w %d0,%a2
    move.b (%a2)+,%d0
    ext.w %d0
    add.w 36(%a0),%d0
    move.b (%a2)+,%d3
    move.b (%a2)+,%d1
    ext.w %d1
    btst #5,(%a0)
    beq.s 4f
    neg.w %d1
4:  add.w 32(%a0),%d1
    move.b (%a2)+,%d2
    addq.l #2,%a2
5:  move.b 19(%a0),%d4
    move.w %d3,%d5
    subi.w #4096,%d0
    lsr.w %d4,%d5
    subx.w %d5,%d0
    add.w %d0,%d3
    bmi 8f
    subi.w #3911,%d1
    sub.w %d2,%d1
    cmpi.w #512,%d1
    bgt 8f
    add.w %d2,%d2
    add.w %d1,%d2
    cmpi.w #192,%d2
    blt 8f
    move.w 4(%a2),14(%a0)
    cmpi.w #224,%d0
    bge 8f
    bset #4,(%a0)
    cmpi.w #100,%d6
    bcc 7f
    move.l %a2,%d4
    subi.l #REC0,%d4
    cmpi.l #REC1-REC0,%d4
    bcc.s 10f
    move.w (%a4,%d4.w),%d4
6:  beq.s 11f
    move.w %a0,(%a3)+
    move.w %d4,(%a3)+
    subi.w #184,%d1
    move.w %d1,(%a3)+
    move.w %d0,(%a3)+
    move.w 32(%a0),(%a3)+
    move.w 36(%a0),(%a3)+
    move.b 18(%a0),%d4
    or.b 17(%a0),%d4
    moveq #63,%d5
    and.b %d4,%d5
    move.b %d5,(%a3)+
    moveq #0,%d5
    move.b (%a0),%d5
    lsr.b #5,%d5
    andi.w #3,%d5
    move.b turned(%pc,%d5.w),(%a3)+
    lsr.b #6,%d4
    move.b %d4,(%a3)+
    clr.b (%a3)+
    addq.l #2,%a3
    addq.w #1,%d6
7:  subq.w #1,%d7
    bne 2b
    swap %d7
9:  lea 64(%a5),%a5
    dbra %d7,1b
    move.w %d6,nobs.w
#ifdef TIMED
    move.w #0x89,0x2f0000
#endif
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
8:  bclr #4,(%a0)
    bra.s 7b
11: addq.w #1,stat_norec.w
    bra.s 7b
turned: .byte 0,2,1,3
10: cmpa.l #0xffff0000,%a2      /* the title's letters: made in memory, their picture's start moves */
    bcs.s 11b
    movea.l TB+20,%a6
    moveq #4,%d5
12: move.l (%a2),%d4
    sub.l (%a6)+,%d4
    cmpi.l #28,%d4
    bcs.s 13f
    addq.l #4,%a6
    dbra %d5,12b
    bra.s 11b
13: andi.w #0xfffe,%d4
    lsl.w #3,%d4
    add.w (%a6),%d4
    bra 6b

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
    movea.w %d0,%a6
    move.l 2(%a6),%d2
    subi.w #0xd000,%d0
    lsr.w #2,%d0
    cmpi.w #2000,%d0
    bcc.s 2f
    lea (%a5,%d0.w),%a6
    move.w %d1,(%a6)+
    move.w %d4,%d0
    sub.w 8(%a0),%d0
    move.w %d0,(%a6)+
    move.w %d5,%d0
    sub.w 10(%a0),%d0
    move.w %d0,(%a6)+
    move.w 12(%a0),(%a6)+
    move.l %d2,(%a6)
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
