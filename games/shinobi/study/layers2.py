"""which layer shows what: for each kind of scene, dots of the front and back layer, tiles in front, pages, and who is wrong with the front layer always in front or not"""
import sys,glob,os,collections,multiprocessing as mp; sys.path[:0]=['tools']; from recs import *
def scene(c):
    w=c['w']; f=int(w[0x26//2])>>8; ph=int(w[0x2f//2])&255; ms=int(w[256+0x180//2])
    if f&1: return ('attract',ph,ms>>8,ms&255)
    return ('play',ms>>8,ms&255)
def job(n):
    r=Rec(n); O={}
    while r.to(r.f+40):
        c=r.get()
        if not int(c['w'][0x18//2])>>8&0x20: continue
        k=scene(c); t=c['t']; pg='%04x %04x'%(int(t[0xe80//2]),int(t[0xe82//2])); i,d=frame(c); k=k+(pg,)
        o=O.setdefault(k,np.zeros(16)); o[0]+=1; o[1]+=(d['fp']!=0).mean(); o[2]+=((d['fp']!=0)&(d['fpr']==1)).mean(); o[3]+=(d['bpr']==1).mean(); o[4]+=(d['tp']!=0).mean()
        for front in(0,1):
            Ahi=(d['fpr']==1)|(front==1); Bhi=(d['bpr']==1)&(front==1)
            for q,thr in enumerate((1,2,3)):
                shi=d['sp']>=thr; sv=np.where(d['tp']!=0,0,np.where(shi,1,np.where((d['fp']!=0)&Ahi,0,np.where(Bhi,0,1))))&(d['img']>=0); o[5+front*3+q]+=(sv.astype(bool)!=d['vis']).sum()
        cells=(t[:28*64].reshape(28,64)[:,24:]&0x1ff); o[11]=max(o[11],(cells!=0).sum()); 
    return O
if __name__=='__main__':
    N=sys.argv[1:] or sorted(os.path.basename(p) for p in glob.glob('build/rec/*')); A={}
    with mp.Pool(7) as p:
        for O in p.imap(job,N):
            for k,o in O.items(): A[k]=A.get(k,np.zeros(16))+o
    for k in sorted(A,key=str): o=A[k]; m=o/o[0]; print(k,'n',int(o[0]),'front %.2f (high %.2f) back high %.2f text %.3f'%tuple(m[1:5]),'wrong plain(1,2,3)',m[5:8].round().astype(int),'front always',m[8:11].round().astype(int))
