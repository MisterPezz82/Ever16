"""palette sets in the recordings, and which colours move"""
import sys; sys.path[:0]=['tools','study']; from recs import *; import collections,hashlib
A={}; seq=[]
for n in 'r0 r2 r3 r4 r5 r6 r7 b0 b2 b3 b4 b5 b6 b7 demo'.split():
    r=Rec(n); last=None; runs=[]; ch=np.zeros(2048,int); prev=None
    while r.step():
        if r.f>1 and not any(544<=x<576 for x in r.rows): 
            if runs: runs[-1][2]+=1
            continue
        p=r.m[544:576].astype(int).ravel(); 
        if prev is not None: d=p!=prev; ch+=d; nt,ns=d[:1024].sum(),d[1024:].sum()
        else: nt=ns=2048
        prev=p; 
        if nt+ns>60: runs.append([r.f,int(nt+ns),0])
        elif runs: runs[-1][2]+=1
    mv=[(int(e),int(ch[e])) for e in np.nonzero(ch>25)[0]]
    print(n,'big changes',[x[:2] for x in runs][:14],'moving',len(mv),collections.Counter(e//8 if e<1024 else 1000+(e-1024)//16 for e,_ in mv))
