"""as order2.py, but each console sprite is decided by itself, from up to 3 by 3 of the map's cells under it"""
import sys; sys.path[:0]=['tools','study']; from order2 import *; from gfx import BANK as GB; import pickle
def job(n):
    R=pickle.load(open('build/cut.pkl','rb')); st={}
    for k in R:
        for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
    r=Rec(n); O=collections.defaultdict(list)
    while r.to(r.f+10):
        c=r.get(); i,d=frame(c); g,fy,fx=cells(c); W=[0]*3; low=(d['fp']!=0)&(d['fpr']==0); high=(d['fp']!=0)&(d['fpr']==1)
        if not high.any(): O[key(c)].append(W+[(n,r.f)]); continue
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or top>=bot or int(a[4])>>6&3!=2: continue
            p=int(a[2])&127; f=int(a[2])>>8&1; ad=(int(a[3])+p-(p-1 if f else 0))&0xffff; k,y=min((z for z in st[(GB[int(a[4])>>8&15],ad,p)] if z[0][2]-z[1]>=bot-top),key=lambda z:z[0][2]); m,cc=R[k]; x0=(int(a[1])&511)-0xb8; y0=top-y; Wd=m.shape[1]
            for px,py,w,h in cc:
                q=m[py:py+h*8,px:px+w*8]; 
                if f: q=q[:,::-1]; px=Wd-px-q.shape[1]
                X,Y=x0+px,y0+py; X1,Y1=max(X,0),max(Y,0); X2,Y2=min(X+q.shape[1],320),min(Y+q.shape[0],224)
                if X2<=X1 or Y2<=Y1: continue
                q=q[Y1-Y:Y2-Y,X1-X:X2-X]>0; L=(q&low[Y1:Y2,X1:X2]).sum(); H=(q&high[Y1:Y2,X1:X2]).sum(); W[0]+=min(L,H)
                def dec(ys,xs): z=g[np.ix_([(v+fy)>>3 for v in ys],[(v+fx)>>3 for v in xs])]; return (z==2).sum(),(z==1).sum()
                e=dec([Y1,(Y1+Y2)>>1,Y2-1],[X1,(X1+X2)>>1,X2-1]); W[1]+=L if e[0]>=e[1] and e[0] else H
                e=dec([(3*Y1+Y2)>>2,(Y1+3*Y2)>>2],[(3*X1+X2)>>2,(X1+3*X2)>>2]); W[2]+=L if e[0]>=e[1] and e[0] else H
        O[key(c)].append(W+[(n,r.f)])
    return dict(O)
if __name__=='__main__':
    A=collections.defaultdict(list)
    with mp.Pool(7) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): A[k]+=v
    for k in sorted(A): L=A[k]; print(k,'best for each %.1f, 3x3 %.1f, 2x2 %.1f'%tuple(sum(x[i] for x in L)/len(L) for i in range(3)),max(L,key=lambda x:x[1])[1:])
