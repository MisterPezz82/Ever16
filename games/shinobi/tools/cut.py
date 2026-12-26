"""Cut every graphic into console sprites (up to 4x4 tiles)."""
import sys,pickle; sys.path.insert(0,'tools')
from gfx import *
from functools import lru_cache
import multiprocessing as mp
NOSE,BODY,TAIL=(197151,25,104),(199751,32,123),(203687,46,47)     # the helicopter of the second boss: it is drawn as background, all on the grid of the body. The nose is 96 left of it and 19 down, the tail 124 right and 38 down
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
            r=best(min(H,y+h)); c=len(s)*2.5+t+0.15*w*(h//8)+r[0]
            if o is None or c<o[0]: o=(c,tuple(s)+r[1])
        return o
    return list(best(0)[1])
def tilesof(m,ps):
    m=np.pad(m,((8,40),(8,40))); out=[]      # some pieces begin before the first line or dot
    for x,y,w,h in ps:
        for cx in range(w):
            for cy in range(h): out.append(m[y+8+8*cy:y+16+8*cy,x+8+8*cx:x+16+8*cx])
    return out
def job(k):
    m=graphic(k)
    if k==NOSE: return k,m,[(x,y-3,w,h) for x,y,w,h in cut(np.pad(m,((3,0),(0,0))),1)]
    if k==TAIL: return k,m,[(x-4,y-6,w,h) for x,y,w,h in cut(np.pad(m,((6,0),(4,0))),1)]
    if k==BODY:     # with the four dots of the others that show through its two edges, as a place on the grid holds one tile
        m=m.copy(); n,q=graphic(NOSE),graphic(TAIL); a=m[19:,:4]; e=n[:len(a),96:100]; a[a==0]=e[a==0]; a=m[38:38+len(q),124:128]; a[a==0]=q[:len(a),:4][a==0]
    return k,m,cut(m,k==BODY)
if __name__=='__main__':
    keys=pictures()
    with mp.Pool(7) as p: R={k:(m,c) for k,m,c in p.imap_unordered(job,keys,16)}
    R={k:R[k] for k in keys}; pickle.dump(R,open('build/cut.pkl','wb'))
    nt=[sum(w*h for x,y,w,h in c) for m,c in R.values()]; np_=[len(c) for m,c in R.values()]
    print('graphics',len(R),'tiles',sum(nt),'KB',sum(nt)//32,'max tiles',sorted(nt)[-12:],'pieces max',sorted(np_)[-8:],'mean tiles',np.mean(nt),'fill',sum((m>0).sum() for m,c in R.values())/sum(nt)/64)
