"""Every sprite picture the game's own table names (135da, 848 records of 8 bytes: up, rows, left, words a row with 80 for mirrored, start, bank and colours), and how a sprite in the hardware list finds its picture"""
import sys; sys.path.insert(0,'tools')
import numpy as np
D=open('build/prog.bin','rb').read(); SP=np.frombuffer(open('build/rgn_sprites.bin','rb').read(),'>u2').astype(np.int32)
W=lambda a:int.from_bytes(D[a:a+2],'big')
BANK={7:3,11:2,13:1,14:0}
def pictures():
    """(first word, words a row, rows), sorted"""
    r=set()
    for i in range(848):
        a=0x135da+8*i; h=D[a+1]; p=D[a+3]&127; f=D[a+3]>>7; b=BANK.get(W(a+6)>>8&15)
        if h and p: r.add((b<<16|(W(a+4)+p-(p-1 if f else 0))&0xffff,p,h))
    return sorted(r)
def graphic(k):
    s,p,h=k; m=np.zeros((h,p*4),np.uint8)
    for y in range(h):
        for i in range(p):
            v=int(SP[s&~0xffff|(s+y*p+i)&0xffff]); q=[v>>12,v>>8&15,v>>4&15,v&15]
            for t in range(4): m[y,i*4+t]=0 if q[t]==15 else q[t]
            if q[3]==15 and i: break
    return m
