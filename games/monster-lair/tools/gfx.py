"""Every sprite picture the program's own table names (234bc, 12 bytes each: first word, bank and colours, words a row, rows, where it hangs).
All sprites go through it (86e-9c8): nothing else writes the list at ffec00 that the interrupt copies to the sprite memory"""
import sys; sys.path.insert(0,'tools')
import numpy as np
D=open('build/prog.bin','rb').read(); SP=np.frombuffer(open('build/rgn_sprites.bin','rb').read(),'>u2').astype(np.int32)
W=lambda a:int.from_bytes(D[a:a+2],'big')
TABLE,COUNT=0x234bc,806
BANK={i:i%8 for i in range(16)}
def attr(v):        # as 98c-9c8 make the hardware's word of it: bank 0-15, colours, priority
    v&=~0x40; r=(v>>8|v<<8)&0xffff; d1=r>>2; d1=(d1&0xff00)|(d1&0xc0); d0=(r&0x3f)|(d1&0xff); return d0|((d1>>1)&0x600)
def entry(i): a=TABLE+12*i; return [W(a+2*k) for k in range(6)]
def pictures():
    """(first word, words a row, rows), sorted"""
    r=set()
    for i in range(COUNT):
        s,at,p,h,x,y=entry(i)
        if p and h: r.add((BANK[attr(at)>>8&15]<<16|s|(0x8000 if at&0x40 else 0),p,h))
    return sorted(r)
def graphic(k):
    s,p,h=k; m=np.zeros((h,p*4),np.uint8)
    for y in range(h):
        for i in range(p):
            v=int(SP[s&~0xffff|(s+y*p+i)&0xffff]); q=[v>>12,v>>8&15,v>>4&15,v&15]
            for t in range(4): m[y,i*4+t]=0 if q[t]==15 else q[t]
            if q[3]==15 and i: break
    return m
