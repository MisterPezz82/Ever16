import sys; sys.path[:0]=['tools']
from capture import *
for n in sys.argv[1:]:
    C=Cap(n); last=None; ch=[]
    for i in range(C.n):
        c=C[i]; p=c['pal'].copy()
        if last is not None:
            d=np.nonzero((p!=last).reshape(128,16).any(1))[0]
            if len(d):
                pals=np.nonzero((p[:1024]!=last[:1024]).reshape(128,8).any(1))[0]; k=0; codes=set()
                for l in(0,1):
                    co,px,pr,code=layer(c,l); m=np.isin(co//8,pals); codes|=set((code*128+co//8)[m][::7].tolist())
                ch.append((i,hex(c['mode']),list(map(int,pals))[:12],len(pals),'tiles',len(codes)))
        last=p
    print(n,C.n,'changes',len(ch)); [print('  ',x) for x in ch[:14]]
