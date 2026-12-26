"""the front layer always before the sprites of order 1; for each sprite of order 2 the console decides: before all of it, or behind all of it. Dots wrong a picture, by the way it decides"""
import sys; sys.path[:0]=['tools','study']; from recs import *; import collections,multiprocessing as mp; from scenes import ALL; from need import key
NB=T.any((1,2))
def cells(c):
    t=c['t']; page,sx,sy=(int(t[a//2]) for a in(0xe80,0xe98,0xe90)); x0=(0xc0-sx)&0x3ff; Y=((np.arange(29)*8+sy)&511)[:,None]; X=((np.arange(41)*8+x0)&1023)[None]; pg=(page>>(4*((Y>>8)*2+(X>>9))))&15; w=c['tr'][pg*2048+((Y&255)>>3)*64+((X&511)>>3)]; return np.where(NB[w&0x1fff],1+(w>>15),0),sy&7,x0&7
def job(n):
    r=Rec(n); O=collections.defaultdict(list)
    while r.to(r.f+10):
        c=r.get(); i,d=frame(c); g,fy,fx=cells(c); W=[0]*5; low=(d['fp']!=0)&(d['fpr']==0); high=(d['fp']!=0)&(d['fpr']==1)
        for top,bot,x,b,ad,p,fl,col,pr in spritelist(c):
            if pr!=2: continue
            m=art(b,ad,p,fl,bot-top)[:224-top]; x0,x1=max(x,0),min(x+m.shape[1],320)
            if x1<=x0: continue
            k=m[:,x0-x:x1-x]>0; L=(k&low[top:top+m.shape[0],x0:x1]).sum(); H=(k&high[top:top+m.shape[0],x0:x1]).sum(); W[0]+=min(L,H); W[1]+=L; W[2]+=H
            q=g[(top+fy)>>3:((min(bot,224)-1+fy)>>3)+1,(x0+fx)>>3:((x1-1+fx)>>3)+1]; h,l=(q==2).sum(),(q==1).sum(); W[3]+=L if h>l else H
            q=q[-3:]; h,l=(q==2).sum(),(q==1).sum(); hh=(g[(top+fy)>>3:((min(bot,224)-1+fy)>>3)+1,(x0+fx)>>3:((x1-1+fx)>>3)+1]==2).sum(); W[4]+=L if (h>l or (h==l and hh)) else H
        O[key(c)].append(W+[(n,r.f)])
    return dict(O)
if __name__=='__main__':
    A=collections.defaultdict(list)
    with mp.Pool(7) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): A[k]+=v
    for k in sorted(A): L=A[k]; print(k,'best for each %.1f, all behind %.1f, all before %.1f, by cells %.1f, by feet %.1f'%tuple(sum(x[i] for x in L)/len(L) for i in range(5)),max(L,key=lambda x:x[3])[3:])
