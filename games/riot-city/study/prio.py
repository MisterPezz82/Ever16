import sys; sys.path[:0]=['study','tools']
from capread import *
import glob,collections,multiprocessing as mp
def one(p):
    C=Cap(p); r=collections.Counter()
    for i in range(0,C.n):
        c=C[i]
        if not c['w'][0x2dac]&0x20: continue
        fg=visible(c,0); bg=visible(c,1); sp=sprites(c); wk=c['w']
        ps=collections.Counter(int(a[4]>>6&3) for a in sp if not a[2]&0x4000 and (a[0]>>8)>(a[0]&255))
        k=(int(c['scene']),int(c['bank'][0]),'ff%02x'%wk[0x2dca],'ced0 %02x'%wk[0xed0],'fg'+''.join(map(str,sorted(set((fg>>15).ravel().tolist())))),'bg'+''.join(map(str,sorted(set((bg>>15).ravel().tolist())))),'spr'+''.join(map(str,sorted(ps))))
        r[k]+=1
    return r
if __name__=='__main__':
    t=collections.Counter()
    with mp.Pool(10) as P:
        for x in P.imap(one,sorted(glob.glob('../RiotCity-0.1-lab/build/cap/*/cap.bin'))+['build/arc/attract/cap.bin']): t+=x
    for k,v in sorted(t.items()): print(v,*k)
