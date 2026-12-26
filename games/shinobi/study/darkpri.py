"""darkpri.py: while the arcade darkens the picture, how many dots in sight of the front and the back layer have priority, by scene"""
import sys; sys.path[:0]=['tools','study']; from need import *; import collections
def job(n):
    r=Rec(n); O={}
    while r.step():
        c=r.get(); d=False
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            if int(a[4])&63==63 and not a[2]&255 and not a[2]&0x4000 and (int(a[0])>>8)>(int(a[0])&255): d=True
        if not d: continue
        k=key(c); o=O.setdefault(k,[0,0,0,n,r.f]); o[0]+=1
        if o[0]%4==1:
            for l in(0,1): _,dot,pri=layer(c,l); o[1+l]=max(o[1+l],int(((dot>0)&(pri>0)).sum()))
    return O
if __name__=='__main__':
    with mp.Pool(3) as p:
        A={}
        for O in p.imap(job,ALL):
            for k,v in O.items():
                a=A.setdefault(k,v)
                if a is not v: a[0]+=v[0]; a[1]=max(a[1],v[1]); a[2]=max(a[2],v[2])
    for k,v in sorted(A.items(),key=str): print(k,v)
