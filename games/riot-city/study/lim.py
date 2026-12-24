"""camera, its limits and both layers' positions over every capture"""
import sys; sys.path[:0]=['tools','study']
from fit2 import *
O='../RiotCity-0.1-lab/build/cap/%d/cap.bin'
g=lambda W,a:int.from_bytes(W[a-0xc000:a-0xc000+2],'big',signed=True)
for s in range(18):
    C=Cap(O%s); last=None; out=[]
    for i in range(C.n):
        c=C[i]; W=c['w']
        if not W[0x2dac]&0x20 or c['scene']!=s: continue
        k=(g(W,0xedcc),g(W,0xede8),g(W,0xedea),W[0x2dec],g(W,0xedc2),g(W,0xedc6),W[0x2ded],W[0x2dca])
        if k!=last: out.append((i,)+k); last=k
    print(s,len(out),out[:3],'...',out[-2:])
