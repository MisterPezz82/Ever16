"""One plain program from the encrypted World one (FD1094 317-0089): code words from what the chip fetches, data words from what it reads.
Needs build/op.bin and data.bin (tools/extract.sh) and build/st/boot0.bin, op_*.bin (study/boot.lua, study/states.lua). Writes build/prog.bin"""
import numpy as np
r=lambda n:np.frombuffer(open('build/'+n,'rb').read(),'>u2').astype(int)
o,d=r('op.bin'),r('data.bin'); P=d.copy()
CODE=((0x400,0x448),(0x500,0xc26),(0x1800,0x16816))      # everything else is data. study/align.py found it, against the bootleg wb32d
for a,e in CODE: P[a//2:e//2]=o[a//2:e//2]
# the chip starts in other states than the one the game runs in, and changes by CMPI.L #xxxxFFFF,D0
B=[r(n) for n in ('st/boot_0.bin','st/boot_1.bin','st/boot_2.bin')]
for b,a,e in zip(B,(0x500,0x510,0x574),(0x510,0x574,0x58a)): P[a//2:e//2]=b[a//2:e//2]
irq=r('st/op_187100c4.bin')
for a,e in((0x400,0x448),(0x61a,0x624)): P[a//2:e//2]=irq[a//2:e//2]      # entered by the interrupt in its own state, left by its second instruction
P[0:4]=0xffff,0xff7e,0,0x500          # what the chip gives at a reset
P[0x588//2]=d[0x588//2]          # the one word needed as both: 18b6 reads it as data and crashes if it is the FFFF of the CMPI there, which a plain processor has no use for
if __name__=='__main__':
    open('build/prog.bin','wb').write(P.astype('>u2').tobytes()); print('words that differ from both',int(((P!=o)&(P!=d)).sum()))
