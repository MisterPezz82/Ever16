/* SPDX-License-Identifier: GPL-3.0-or-later
   System 16 launcher, the same for every game on this core. Runs from work RAM: checks the FPGA and the game file, copies the arcade's sound and sprite memories into the
   cartridge's second big memory and the arcade program into its second fast one, then hands the console over to the game. A plain colour on screen says what went wrong. */
    .section .vectors,"a"
    .long 0x00fffffc
    .long _start
    .rept 62
    .long exception
    .endr
    .section .header,"a"
    .ascii "SEGA MEGA DRIVE "
    .ascii "(C)PEZZ82  2026 "
    .ascii "SYSTEM 16 LAUNCHER                              "
    .ascii "SYSTEM 16 LAUNCHER                              "
    .ascii "GM S16LNC2-001"
    .word 0
    .ascii "J               "
    .long 0
    .long 0x00007fff
    .long 0x00ff0000
    .long 0x00ffffff
    .ascii "            "
    .ascii "            "
    .ascii "Needs a game file built from your ROMs  "
    .ascii "JUE             "
    .section .boot,"ax"
    .global _start
_start:
    move.w #0x2700,%sr
    move.b 0x00a10001,%d0
    andi.b #15,%d0
    beq.s 1f
    move.l #0x53454741,0x00a14000
1:  lea __source,%a0
    lea 0x00ff0000,%a1
    move.w #__last_word,%d0
2:  move.w (%a0)+,(%a1)+
    dbra %d0,2b
    jmp 0x00ff0000
exception:
    move.w #0x2700,%sr
    move.l #0xc0000000,0x00c00004
    move.w #0x0e0e,0x00c00000       /* magenta */
3:  bra.s 3b

    .section .text.start,"ax"
    lea 0x00c00000,%a2
    lea 0x00c00004,%a3
    move.w #0x2700,%sr
    move.l #0x00fffffc,%sp
1:  move.w (%a3),%d0
    btst #1,%d0
    bne.s 1b
    move.w #0x8004,(%a3)
    move.w #0x8104,(%a3)
    move.w #0x8700,(%a3)
    move.w #0x8f02,(%a3)
    /* the copy of this program must add up to zero */
    lea 0x00ff0000,%a0
    move.w #__last_word,%d0
    moveq #0,%d1
2:  add.w (%a0)+,%d1
    dbra %d0,2b
    move.w #0x0eee,%d7              /* white: damaged launcher */
    tst.w %d1
    bne.w stop
    lea 0x003e0000,%a4
    move.w #0x000e,%d7              /* red: the FPGA does not answer */
    cmpi.w #0x5243,(%a4)
    bne.w stop
    cmpi.w #0x1602,2(%a4)           /* the core for games with scaled sprites */
    bne.w stop
    move.w #0x00ee,%d7              /* yellow: not a game file for this core, or not all of it */
    lea 0x00017ff0,%a0              /* the game file starts 8000 into the memory; its name is at fff0 */
    lea name(%pc),%a1
    moveq #3,%d0
3:  move.l (%a0)+,%d1
    cmp.l (%a1)+,%d1
    bne.w stop
    dbra %d0,3b
    move.w #0x0e0e,%d7              /* magenta: the fast memory was never cleared */
    moveq #-1,%d0
4:  btst #0,5(%a4)
    dbne %d0,4b
    beq.w stop
    /* the list at ff00 in the game file says what goes where: {from, in steps of 32 KB; to: the same steps<<8, +1 for the fast memory; how many}, ends with ffff */
    lea 0x00017f00,%a5
    lea 0x32(%a4),%a1
    moveq #0,%d2
5:  move.w (%a5)+,%d0
    cmpi.w #0xffff,%d0
    beq.w 8f
    addq.w #1,%d0
    ext.l %d0
    moveq #15,%d3
    lsl.l %d3,%d0
    movea.l %d0,%a0
    move.w (%a5)+,0x30(%a4)
    move.w (%a5)+,%d4
    lsl.w #7,%d4                    /* 128 rounds of 128 words a step */
    subq.w #1,%d4
6:  moveq #7,%d5
7:  .rept 16
    move.w (%a0)+,%d1
    add.w %d1,%d2
    move.w %d1,(%a1)
    .endr
    dbra %d5,7b
    dbra %d4,6b
    bra.w 5b
8:
    move.w #0x0ee0,%d7              /* cyan: the sound, program or sprite part of the game file is damaged */
    cmp.w 0x00017fee,%d2
    bne.w stop
    move.w #0x5243,0x34(%a4)        /* from here the cartridge is the game */
    nop
    nop
    move.w #0x00e0,%d7              /* green: the game never took over */
    btst #1,5(%a4)
    beq.s stop
    move.l 0.w,%sp
    move.l 4.w,%a0
    jmp (%a0)
stop:
    move.l #0xc0000000,(%a3)
    move.w %d7,(%a2)
6:  bra.s 6b
    .align 2
name:
    .ascii "SYSTEM16 PRO 002"
