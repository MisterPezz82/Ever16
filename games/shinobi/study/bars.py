"""bars.py: every rectangle the arcade draws with a sprite of pitch 0, by scene: how high, where, what colour"""
import sys; sys.path[:0]=['tools','study']; from need import *; import collections
def job(n):
    r=Rec(n); O={}
    while r.step():
        c=r.get(); L=[]
        for i,a in enumerate(c['sp'].reshape(-1,8)):
            if a[2]&0x8000: break
            b,t=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or t>=b or a[2]&255: continue
            p=int(a[4])&63; L.append((int(a[1])&511,t,b,p,int(a[4])>>6&3,hex(int(c['pal'][1024+p*16+1]))))
        if L:
            full=any(t==0 and b>=224 for _,t,b,*_ in L); k=(key(c),'full' if full else 'part',len(L),L[0][0],L[0][3],L[0][4],L[0][5]); o=O.setdefault(k,[0,n,r.f,set()]); o[0]+=1
            if not full and len(o[3])<6: o[3].add(tuple((t,b) for _,t,b,*_ in L))
    return O
if __name__=='__main__':
    with mp.Pool(6) as p:
        A={}
        for O in p.imap(job,ALL):
            for k,v in O.items():
                if k in A: A[k][0]+=v[0]; A[k][3]|=v[3]
                else: A[k]=v
    for k,v in sorted(A.items(),key=str): print(k,v[0],v[1],v[2],sorted(v[3])[:8])
