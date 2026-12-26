"""Cut every graphic into console sprites (up to 4x4 tiles)."""
import sys,pickle; sys.path.insert(0,'tools')
from gfx import *
from functools import lru_cache
import multiprocessing as mp
PLANE=(); LW=1.0       # LW: how much dots on a line count      # shown on a background layer, so all its tiles stand on one grid of 8
def cut(m,grid=0):
    H,Wd=m.shape; rowany=m.any(1)
    if not rowany.any(): return []
    nxt=[None]*(H+1); n=None
    for y in range(H-1,-1,-1):
        if rowany[y]: n=y&~7 if grid else y
        nxt[y]=n
    def strip(y,h):
        c=m[y:y+h].any(0); x=0; r=[]
        while x<Wd:
            if not c[x:x+8].any() if grid else not c[x]: x+=8 if grid else 1; continue
            if grid: x&=~7
            w=32
            while w>8 and not c[x+w-8:x+w].any(): w-=8
            r.append((x,y,w//8,h//8)); x+=w
        return r
    @lru_cache(None)
    def best(y):
        y=nxt[y] if y<H else None
        if y is None: return (0,())
        o=None
        for h in(8,16,24,32):
            s=strip(y,h); t=sum(a[2]*a[3] for a in s); w=sum(a[2] for a in s)
            r=best(min(H,y+h)); c=len(s)*2.5+t+LW*w*(h//8)+r[0]
            if o is None or c<o[0]: o=(c,tuple(s)+r[1])
        return o
    return list(best(0)[1])
def tilesof(m,ps):
    m=np.pad(m,((0,40),(0,40))); out=[]
    for x,y,w,h in ps:
        for cx in range(w):
            for cy in range(h): out.append(m[y+8*cy:y+8*cy+8,x+8*cx:x+8*cx+8])
    return out
def job(k):
    m=graphic(k); return k,m,cut(m,k in PLANE)
if __name__=='__main__':
    keys=pictures()
    with mp.Pool(7) as p: R={k:(m,c) for k,m,c in p.imap_unordered(job,keys,16)}
    R={k:R[k] for k in keys}; pickle.dump(R,open('build/cut.pkl','wb'))
    nt=[sum(w*h for x,y,w,h in c) for m,c in R.values()]; np_=[len(c) for m,c in R.values()]
    print('graphics',len(R),'tiles',sum(nt),'KB',sum(nt)//32,'max tiles',sorted(nt)[-12:],'pieces max',sorted(np_)[-8:],'mean tiles',np.mean(nt),'fill',sum((m>0).sum() for m,c in R.values())/sum(nt)/64)
