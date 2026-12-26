"""What each scene shows on screen, for the console colours: build/usage.pkl {scene: [(palette, dots of each colour, (recording, frame))]}"""
import sys; sys.path[:0]=['tools','study']
from keys import key,shows,NAMES,ALL; from recs import *; import pickle,collections,multiprocessing as mp
def job(n):
    r=Rec(n); O=collections.defaultdict(list); was=None
    while r.to(r.f+(11 if n in('demo','mortal','mortal1','r14','end') else 13)):
        c=r.get(); was=k=key(c,was)
        if k is None or not shows(c): continue
        i,d=frame(c); i=np.where(d['sh'],0,i); O[k].append((c['pal'].astype(np.uint16),np.bincount(i.ravel(),minlength=2048)[:2048].astype(np.uint32),(n,r.f)))
    return dict(O)
if __name__=='__main__':
    U=collections.defaultdict(list)
    with mp.Pool(6) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): U[k]+=v
    pickle.dump(dict(U),open('build/usage.pkl','wb')); print({NAMES[k]:len(v) for k,v in sorted(U.items())})
