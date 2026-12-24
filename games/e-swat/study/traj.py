"""colours that move together: how many places in the console's palette would the animated ones need?"""
import sys; sys.path[:0]=['tools']
from capture import *; import collections
for n in sys.argv[1:]:
    C=Cap(n); P=np.array([C[i]['pal'] for i in range(C.n)]); mv=[e for e in range(2048) if (P[:,e]!=P[0,e]).any()]
    use=np.zeros(2048)
    for i in range(0,C.n,6):
        c=C[i]; a,ap,apr,_=layer(c,0); b,bp,bpr,_=layer(c,1); v=np.where(ap!=0,a+ap,b+bp); use+=np.bincount(v.ravel(),minlength=2048)[:2048]
    T=collections.defaultdict(list)
    for e in mv: T[P[:,e].tobytes()].append(e)
    print(n,'moving entries',len(mv),'kinds',len(T))
    for t,es in sorted(T.items(),key=lambda x:-use[x[1]].sum()):
        s=np.frombuffer(t,P.dtype); print('  slots',sorted({e//8 for e in es})[:12],'idx',sorted({e%8 for e in es}),'dots',int(use[es].sum()/len(range(0,C.n,6))),'colours',[hex(x) for x in dict.fromkeys(s.tolist())][:12])
