"""rows that show the alternate pages, and front layer use against text units"""
import sys; sys.path[:0]=['study','tools']
from capture import *; import glob,os,collections,multiprocessing as mp
def job(n):
    C=Cap(n); o=[];u=collections.defaultdict(lambda:[0,0])
    for i in range(C.n):
        c=C[i]; t=c['t']; rows=[r for r in range(28) if t[0x7c0+r]&0x8000]; rb=[r for r in range(28) if t[0x7e0+r]&0x8000]
        if rows or rb: o.append((n,i,hex(c['mode']),c['area'],rows,rb,[hex(int(t[x//2])) for x in(0xe80,0xe82,0xe84,0xe86,0xe90,0xe92,0xe94,0xe96,0xe98,0xe9a,0xe9c,0xe9e)]))
        q=t[:28*64].reshape(28,64)[:,24:]; b=T[(q&0x1ff)+c['bank'][0]*4096].any((2,3)); un=sum(b[max(0,k*2-1):k*2+1,j*4:j*4+4].any() for k in range(15) for j in range(10))
        if un>24:
            _,fp,_,_=layer(c,0); u[hex(c['mode'])][int(fp.any())]=max(un,u[hex(c['mode'])][int(fp.any())])
    return o,dict(u)
if __name__=='__main__':
    A=[];U=collections.defaultdict(lambda:[0,0])
    with mp.Pool(20) as p:
        for o,u in p.imap(job,[os.path.basename(f)[:-4] for f in sorted(glob.glob('build/cap/*.bin'))]):
            A+=o
            for k,v in u.items(): U[k]=[max(a,b) for a,b in zip(U[k],v)]
    print('units over 24: mode [front layer empty, front layer used]',dict(U)); print(len(A)); g=collections.Counter((a[0],a[2],a[3],tuple(a[4]),tuple(a[5])) for a in A); print(g.most_common(30)); [print(a) for a in A[::max(1,len(A)//12)]]
