"""how many text units each picture wants, where the text goes into sprites, against the sprites and tiles the game's own objects need"""
import sys; sys.path[:0]=['tools','study']; from recs import *; from need import key; import multiprocessing as mp, collections
INK=np.array([T[i].any() for i in range(512)])
def job(n):
    r=Rec(n); D={}
    while r.to(r.f+5):
        c=r.get()
        if not c['w'][16]&0x20: continue
        k=key(c)
        if k in(8,9,11,13,14): continue
        g=c['t'][:28*64].reshape(28,64)[:,24:]&0x1ff; g=INK[g]
        u=sum(g[max(0,a*2-1):a*2+1,q*4:q*4+4].any() for a in range(15) for q in range(10))
        S=list(spritelist(c)); 
        if u>31: D.setdefault((k,int(u)),[]).append((r.f,len(S)))
    return n,D
if __name__=='__main__':
    with mp.Pool(14) as p:
        for n,D in p.imap_unordered(job,'r0 r2 r3 r4 r5 r6 r7 b0 b2 b3 b4 b5 b6 b7 demo2 mortal mortal2 end'.split()):
            print(n,{k:(len(v),v[0][0],v[-1][0],'sprites',max(s for _,s in v)) for k,v in sorted(D.items())})
