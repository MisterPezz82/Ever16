"""cycle.py rec from to: tile colours that keep changing, how often, how many cells of the picture use them"""
import sys; sys.path[:0]=['tools']; from recs import *; import collections
r=Rec(sys.argv[1]); a,b=int(sys.argv[2]),int(sys.argv[3]); r.to(a); p=None; C=collections.Counter(); V=collections.defaultdict(collections.Counter)
while r.f<b and r.step():
    q=r.m[544:576].reshape(-1)[:1024].copy() if r.m[544:576].size>=1024 else r.m[544:576].reshape(-1).copy()
    if p is not None:
        for e in np.nonzero(p!=q)[0]: C[int(e)]+=1; V[int(e)][int(q[e])]+=1
    p=q
for e,n in sorted(C.items()): print(e,'row',e>>3,'changes',n,'values',len(V[e]),[hex(v) for v,_ in V[e].most_common(8)])
