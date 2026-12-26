"""how many pictures were late while somebody plays (TIME running, no fade), for each stage, over the replays named"""
import sys,re,collections,multiprocessing as mp; sys.path[:0]=['tools']
from recs import *
def job(run):
    r=Rec(run); O=collections.defaultdict(lambda:[0,0]); pl=0
    for l in open(f'build/play/{run}/frames.txt'):
        m=re.match(r'(\d+) rec (\d+) .*late (\d+) ',l); n,f,lt=map(int,m.groups())
        if r.f<f and not r.to(f): break
        w=r.m[592:600].reshape(-1); t=r.m[512:544].reshape(-1)
        k=min(int(w[0]),9) if (t[0xb3]&0x1ff)==0x25 and not w[0xc0]&255 and not w[1] and not w[2]&255 and not w[3]>>8 else 99
        if t[0x15d]==0xf00 or t[0x15e]==0xaac: k=99
        O[k][0]+=1; O[k][1]+=lt!=pl; pl=lt
    return dict(O)
if __name__=='__main__':
    T=collections.defaultdict(lambda:[0,0])
    with mp.Pool(4) as P:
        for O in P.imap(job,sys.argv[1:]):
            for k,(a,b) in O.items(): T[k][0]+=a; T[k][1]+=b
    print({(f'stage {k+1}' if k<9 else 'other'):(b,a) for k,(a,b) in sorted(T.items())})
