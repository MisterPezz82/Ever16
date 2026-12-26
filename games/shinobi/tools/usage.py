"""What each scene shows on screen, for the console colours: build/usage.pkl {scene: [(palette, dots of each colour, (recording, frame))]}"""
import sys; sys.path[:0]=['tools','study']
from need import key,ALL,NAMES; from recs import *; import pickle,collections,random,multiprocessing as mp
CAP=600
def job(n):
    r=Rec(n); O=collections.defaultdict(list); last={}
    while r.step():
        if r.f%3: continue
        w=r.m; c=r.get(); k=key(c)
        if k is None or r.f-last.get(k,-99)<(7 if k in(2,8) or 3<=k<8 else 30 if k in(0,9) else 13): continue
        t=c['t'][:28*64].reshape(28,64)[:,24:]&0x1ff
        if np.isin(t,(0xea,0xd1,0xd3,0xd4)).sum()>30: continue        # a change of scene, half black
        if any(a[2]>=0 and a[2]&255==0 and a[2]&0x4000==0 and (a[0]>>8)>(a[0]&255) for a in c['sp'].reshape(-1,8)[:63]): continue         # a flash over everything
        last[k]=r.f; i,d=frame(c); i=np.where(d['sh'],0,i); O[k].append((c['pal'].astype(np.uint16),np.bincount(i.ravel(),minlength=2048)[:2048].astype(np.uint32),(n,r.f)))
    return dict(O)
if __name__=='__main__':
    U=collections.defaultdict(list); random.seed(1)
    with mp.Pool(7) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): U[k]+=v
    for k,v in U.items():
        if len(v)>CAP: U[k]=[v[i] for i in sorted(random.sample(range(len(v)),CAP))]
    pickle.dump(dict(U),open('build/usage.pkl','wb')); print({NAMES[k]:len(v) for k,v in sorted(U.items())})
