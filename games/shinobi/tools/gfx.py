"""Every sprite picture the game's own table names (178e8: where its size is, from there on, and its first byte), and how a sprite in the hardware list finds its picture"""
import sys; sys.path.insert(0,'tools')
import numpy as np
D=open('build/prog.bin','rb').read(); SP=np.frombuffer(open('build/rgn_sprites.bin','rb').read(),'>u2').astype(np.int32)
W=lambda a:int.from_bytes(D[a:a+2],'big'); L=lambda a:int.from_bytes(D[a:a+4],'big')
BANK={7:3,11:2,13:1,14:0}; TABLE=0x178e8; NPIC=W(TABLE)//6        # the sizes begin where the table ends
def pictures():
    """(first word, words a row, rows), sorted"""
    r=set()
    for i in range(NPIC):
        q=TABLE+W(TABLE+6*i); a=L(TABLE+2+6*i)
        if D[q] and D[q+1]: p=D[q+1]//2; r.add(((a>>17)<<16|((a>>1)+p)&0xffff,p,D[q]))        # the board goes on by one row before it draws the first
    return sorted(r)
def graphic(k):
    s,p,h=k; m=np.zeros((h,p*4),np.uint8)
    for y in range(h):
        for i in range(p):
            v=int(SP[s&~0xffff|(s+y*p+i)&0xffff]); q=[v>>12,v>>8&15,v>>4&15,v&15]
            for t in range(4): m[y,i*4+t]=0 if q[t]==15 else q[t]
            if q[3]==15 and i: break
    return m
