"""how often a sprite of order 1 has to go behind the front layer's low tiles (a) and one of order 2 behind its high ones (b), the two in one picture (both), and dots wrong for the better way of the two"""
import sys; sys.path[:0]=['tools','study']; from recs import *; import collections,multiprocessing as mp; from scenes import ALL; from need import key
def job(n):
    r=Rec(n); O=collections.defaultdict(list)
    while r.to(r.f+10):
        c=r.get(); i,d=frame(c); s=d['img']>=0; f=d['fp']!=0; bh=d['bpr']==1
        a=(s&(d['sp']==1)&f&(d['fpr']==0)&(d['tp']==0)).sum(); ab=(s&(d['sp']==1)&~f&bh&(d['tp']==0)).sum(); b=(s&(d['sp']==2)&f&(d['fpr']==1)&(d['tp']==0)).sum(); z=(s&(d['sp']==0)).sum(); O[key(c)].append((int(a),int(b),int(ab),int(z),(n,r.f)))
    return dict(O)
A=collections.defaultdict(list)
if __name__=='__main__':
    with mp.Pool(7) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): A[k]+=v
    for k in sorted(A):
        L=A[k]; both=[x for x in L if x[0]>20 and x[1]>20]; print(k,'n',len(L),'a',sum(x[0]>20 for x in L),'b',sum(x[1]>20 for x in L),'both',len(both),'back',sum(x[2]>20 for x in L),'p0',sum(x[3]>0 for x in L),'mean wrong of best',round(sum(min(x[0],x[1]) for x in L)/len(L),1),[x for x in sorted(both,key=lambda x:-min(x[:2]))[:3]])
