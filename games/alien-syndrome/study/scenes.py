"""which scenes there are (mode, round, boss room), what palette rows each shows, how many tiles, and who goes in front of whom"""
import sys; sys.path[:0]=['tools','study']; from recs import *; import collections,multiprocessing as mp
ALL='r0 r2 r3 r4 r5 r6 r7 b0 b2 b3 b4 b5 b6 b7 demo2 mortal mortal2 end r2b b3b b5b one onem onej o7b o4b j2b j4 j7b'.split()
def job(n):
    r=Rec(n); O={}; 
    while r.to(r.f+30):
        c=r.get(); w=c['w']; t=c['t']; mode=int(w[0x18])>>8&0x1f; rd=int(w[0x80])>>8; fl=int(w[0x18])&255; on=int(w[0x10])&255
        pg=(int(t[0xe80//2]),int(t[0xe82//2])); boss=pg[0]==0x1111 or pg==(0,0x3434)
        i,d=frame(c); k=(mode,rd if mode in(2,8) else -1,'%04x %04x'%pg)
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
    with mp.Pool(21) as p:
        for O in p.imap_unordered(job,ALL):
            for k,o in O.items():
                if k in A: a=A[k]; a['n']+=o['n']; a['use']+=o['use']; a['pal']+=o['pal']; a['wrong']+=o['wrong']
                else: A[k]=o
    for k in sorted(A): o=A[k]; u=o['use']; print(k,'n',o['n'],'palsets',len(o['pal']),o['where'],'rows',int((u[:1024].reshape(-1,8).sum(1)>0).sum()),'spr',int((u[1024:].reshape(-1,16).sum(1)>0).sum()),'colours',int((u>0).sum()),'wrong: plain',(o['wrong'][0]/o['n']).round(1).tolist(),'front',(o['wrong'][1]/o['n']).round(1).tolist())
