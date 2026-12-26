"""which scenes there are (mode, round, boss room), what palette rows each shows, how many tiles, and who goes in front of whom"""
import sys; sys.path[:0]=['tools','study']; from recs import *; import collections,multiprocessing as mp
ALL='s0 s1_5 s1_6 s2_5 s2_6 s3 s4_5 s4_6 s5 s6 s7 m0 m3 m5 o7 demo'.split()
def job(n):
    r=Rec(n); O={}; 
    while r.to(r.f+30):
        c=r.get(); t=c['t']; from need import key; pg=(int(t[0xe80//2]),int(t[0xe82//2]))
        i,d=frame(c); k=(key(c),)
        o=O.setdefault(k,dict(n=0,use=np.zeros(2048),pal=collections.Counter(),wrong=np.zeros((2,4)),tiles=0,where=(n,r.f))); o['n']+=1
        o['use']+=np.bincount(i.ravel(),minlength=2048)[:2048]; o['pal'][c['pal'][:1024].tobytes()]+=1
        # tiles in view
        o['tiles']=max(o['tiles'],0)
        for front in(0,1):
            Ahi=(d['fpr']==1)|(front==1); Bhi=(d['bpr']==1)&(front==1); shi=d['sp']>=(2 if front else 3)
            sv=np.where(d['tp']!=0,0,np.where(shi,1,np.where((d['fp']!=0)&Ahi,0,np.where(Bhi,0,1))))&(d['img']>=0)
            bad=sv.astype(bool)!=d['vis']
            for p in range(4): o['wrong'][front,p]+=(bad&(d['sp']==p)&(d['img']>=0)).sum()
    return O
if __name__=='__main__':
    A={}
    with mp.Pool(7) as p:
        for O in p.imap_unordered(job,ALL):
            for k,o in O.items():
                if k in A: a=A[k]; a['n']+=o['n']; a['use']+=o['use']; a['pal']+=o['pal']; a['wrong']+=o['wrong']
                else: A[k]=o
    for k in sorted(A): o=A[k]; u=o['use']; print(k,'n',o['n'],'palsets',len(o['pal']),o['where'],'rows',int((u[:1024].reshape(-1,8).sum(1)>0).sum()),'spr',int((u[1024:].reshape(-1,16).sum(1)>0).sum()),'colours',int((u>0).sum()),'wrong: plain',(o['wrong'][0]/o['n']).round(1).tolist(),'front',(o['wrong'][1]/o['n']).round(1).tolist())
