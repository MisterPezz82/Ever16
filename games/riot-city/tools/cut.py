"""Cut every graphic into console sprites (up to 4x4 tiles)."""
import sys; sys.path.insert(0,'tools')
from gfx import *
from functools import lru_cache
import multiprocessing as mp
def cut(m):
    H,Wd=m.shape; rowany=m.any(1)
    if not rowany.any(): return []
    nxt=[None]*(H+1); n=None
    for y in range(H-1,-1,-1):
        if rowany[y]: n=y
        nxt[y]=n
    def strip(y,h):
        c=m[y:y+h].any(0); x=0; r=[]
        while x<Wd:
            if not c[x]: x+=1; continue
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
            r=best(min(H,y+h)); c=len(s)*2.5+t+0.15*w*(h//8)+r[0]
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
    m=graphic(k); return k,m,(cut(m) if m is not None else [])
if __name__=='__main__':
    F=frames(); keys=sorted({(d,a>>8&15,ad) for p in F.values() for y,x,ad,d,a in p if desc(d)['w']<400 and desc(d)['h']<=256})
    with mp.Pool(20) as p: R={k:(m,c) for k,m,c in p.imap_unordered(job,keys,16)}
    pickle.dump((F,R),open('build/cut.pkl','wb'))
    nt=[sum(w*h for x,y,w,h in c) for m,c in R.values()]; np_=[len(c) for m,c in R.values()]
    print('graphics',len(R),'tiles',sum(nt),'KB',sum(nt)//32,'max tiles',sorted(nt)[-12:],'pieces max',sorted(np_)[-8:],'mean tiles',np.mean(nt),'mean pieces',np.mean(np_),'fill',sum((m>0).sum() for m,c in R.values() if m is not None)/sum(nt)/64)
