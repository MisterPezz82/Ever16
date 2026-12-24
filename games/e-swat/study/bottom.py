"""Is the other layer empty at the bottom all through stages 1.1, 3.1, 5.1? From the arcade recordings (run in the folder with build/cap)"""
import sys,glob,os; sys.path[:0]=['tools','sim']
from capture import *
from multiprocessing import Pool
def one(n):
    C=Cap(n); o=[]
    for i in range(0,C.n,6):
        c=C[i]
        if c['mode'] not in(0x2c,0x28) or c['area'] not in(0,6,12): continue
        r=[]
        for l in(0,1):
            _,p,h,_=layer(c,l); r+=[int((p[200:]!=0).sum()),int(((p!=0)&(h==1))[200:].sum())]
        o.append((c['area'],*r))
    return o
if __name__=='__main__':
    ns=[os.path.basename(f)[:-4] for f in glob.glob('build/cap/*.bin') if os.path.basename(f)[:-4].split('_')[0].rstrip('f') in('0','6','12','demo')]; print(len(ns),'recordings')
    with Pool(8) as p: R=[x for o in p.imap(one,ns) for x in o]
    for a in(0,6,12):
        q=np.array([x[1:] for x in R if x[0]==a]); print(a,len(q),'most dots at the bottom: front %d (before characters %d), back %d (before characters %d)'%tuple(q.max(0)))
