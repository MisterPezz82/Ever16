/* SPDX-License-Identifier: GPL-3.0-or-later
   The board's 8751 copies the pads into work memory at the end of every picture, hands one sound command on and only then interrupts the
   68000 (its whole program: study/dis51.py). There is none in the FPGA, so the arcade program does the same at the start of its interrupt. */
    .text
    move.b 0x601001,0x2001e6        /* service, coins and starts */
    move.b 0x601003,0x2001e8        /* player 1 */
    move.b 0x601007,0x2001ea        /* player 2 */
    cmpi.b #0xff,0x2001d0           /* a command waits */
    bne.s 1f
    move.b 0x2001d1,0xff0007
    clr.b 0x2001d0
1:  move.w 0x200604,0x200980      /* for the console: how far a fade is and whether there is one, to a place nothing uses */
    jmp 0xe7e                       /* the arcade's own interrupt */
