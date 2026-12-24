import sys; sys.path[:0]=['study','tools']
from capread import *
import glob,multiprocessing as mp
blank=~T.any((1,2))
def one(p):
    C=Cap(p); r=[]
    for i in range(C.n):
        c=C[i]
        if not c['w'][0x2dac]&0x20: continue
        s=set()
        for l in(0,1):
            w=visible(c,l); k=w&0x1fff; b=blank[realcode(w,c['bank'])%len(T)]
            s|={(l,int(x)) for x,q in zip(k.ravel(),b.ravel()) if l or not q}
        r.append((len(s),i,int(c['scene']),int(c['bank'][0])))
    return p,sorted(r)[-3:],max([x for x in r if x[3]==7],default=None)
if __name__=='__main__':
    with mp.Pool(10) as P:
        for x in P.imap(one,sorted(glob.glob('../RiotCity-0.1-lab/build/cap/*/cap.bin'))+['build/arc/attract/cap.bin']): print(x[0].split('/')[-2],x[1:])
