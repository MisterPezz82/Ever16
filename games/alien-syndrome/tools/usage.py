"""What each scene shows on screen, for the console colours: build/usage.pkl {scene: [(palette, dots of each colour, (recording, frame))]}"""
import sys; sys.path[:0]=['tools','study']
from need import key; from scenes import ALL; from recs import *; import pickle,collections,multiprocessing as mp
NAMES=['title']+['round %d'%i for i in range(1,8)]+['room %d'%i for i in range(1,8)]+['ending','faces']
def job(n):
    r=Rec(n); O=collections.defaultdict(list)
    while r.to(r.f+(7 if n in('r0','demo2','end') else 11)):
        c=r.get()
        if not int(c['w'][0x10])&0x20: continue
        i,d=frame(c); i=np.where(d['sh'],0,i); O[key(c)].append((c['pal'].astype(np.uint16),np.bincount(i.ravel(),minlength=2048)[:2048].astype(np.uint32),(n,r.f)))
    return dict(O)
if __name__=='__main__':
    U=collections.defaultdict(list)
    with mp.Pool(21) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): U[k]+=v
    pickle.dump(dict(U),open('build/usage.pkl','wb')); print({NAMES[k]:len(v) for k,v in sorted(U.items())})
