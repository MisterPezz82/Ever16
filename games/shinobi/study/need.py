"""the scenes (key), and what each needs: tiles in view, sprite tiles, dots and sprites on a line, which layer is in front"""
import sys,os,glob; sys.path[:0]=['tools','study']; from recs import *; import collections,multiprocessing as mp,pickle
from gfx import *
STAGES=[(0,0),(0,3),(1,0),(1,1),(1,3),(2,0),(2,2),(2,3),(3,0),(3,1),(3,2),(4,0),(4,1),(4,2)]+[(m,4) for m in range(5)]
NAMES=['title','ranking','ending']+['file %d'%i for i in range(1,6)]+['bonus']+['%d-%d'%(m+1,sum(1 for a,b in STAGES[:14] if a==m and b<=s)) if s<4 else 'boss %d'%(m+1) for m,s in STAGES]
ALL=sorted(os.path.basename(p) for p in glob.glob('build/rec/*'))
def key(c):
    """the same rules as scene() in host/game.c. None: nothing to see"""
    w=c['w']; t=c['t']; B=lambda a:(int(w[a//2])>>(0 if a&1 else 8))&255; D=lambda a:B(0x200+a-0xd600)
    a,b=int(t[0x740]),int(t[0x741]); f=B(0x26); ph=B(0x2f); m,s=D(0xd780),D(0xd781)
    if not B(0x18)&0x20 or (a==0 and b==0): return None
    if a==0: return 1
    if f&1:
        if ph==1: return 0
        if ph==0: return 1
        if ph==3: return 8
        m=s=0
    if a==0x1100 and (m,s)!=(2,2) or (a==0x1100 and D(0xd79a)==0 and D(0xd79b)==0):
        return 2 if m==0 and s==0 and D(0xd763)==5 else 3+m if m<5 else None
    if m==0 and s==0 and D(0xd763)==5 and b==0x6655: return 2
    if s==5: return 8
    return 9+STAGES.index((m,s)) if (m,s) in STAGES else None
def cover(ts): return ts.sum()
def job(n):
    R=pickle.load(open('build/cut.pkl','rb')); st={}
    for k in R:
        for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
    r=Rec(n); H=collections.defaultdict(list)
    while r.to(r.f+13):
        c=r.get(); k=key(c)
        if k is None: continue
        t=c['t']; codes=set(); fr=0
        for l in(0,1):
            page,sx,sy=(int(t[(a+2*l)//2]) for a in(0xe80,0xe98,0xe90)); x0=(0xc0-sx)&0x3ff
            Y=((np.arange(29)*8+sy)&511)[:,None]; X=((np.arange(41)*8+x0)&1023)[None]; pg=(page>>(4*((Y>>8)*2+(X>>9))))&15; w=c['tr'][pg*2048+((Y&255)>>3)*64+((X&511)>>3)]&0x1fff
            for v in np.unique(w):
                if T[v].any(): codes.add((l,int(v)))
        ents={}; line=np.zeros(256,int); cnt=np.zeros(256,int); mis=0; full=0
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255; p=int(a[2])&255; p=p-256 if p>127 else p
            if a[2]&0x4000 or top>=bot: continue
            if p==0: full=1; continue
            f=int(a[2])>>8&1; ap=abs(p); ad=(int(a[3])+p-(ap-1 if f else 0))&0xffff; c_=[(q,y) for q,y in st.get((BANK.get(int(a[4])>>8&15,9),ad,ap),[]) if (q[2]-y if p>0 else y+1)>=bot-top]
            if not c_: mis+=1; continue
            q,y0=min(c_,key=lambda z:z[0][2]); ents[(q,int(a[4])&63)]=sum(w*h for _,_,w,h in R[q][1])
            for px,py,w,h in R[q][1]:
                yy=top-y0+py if p>0 else bot-(q[2]-1-y0)+q[2]-1-py-h*8+1; yy=max(0,yy); line[yy:yy+h*8]+=w*8; cnt[yy:yy+h*8]+=1
        i,d=frame(c); tx=t[:28*64].reshape(28,64)[:,24:]&0x1ff; dis=np.isin(tx,(0xea,0xd1,0xd3,0xd4)).sum()
        e=[]
        for front in(0,1):
            thr=2 if front else 3; Ahi=(d['fpr']==1)|(front==1); Bhi=(d['bpr']==1)&(front==1); sv=np.where(d['tp']!=0,0,np.where(d['sp']>=thr,1,np.where((d['fp']!=0)&Ahi,0,np.where(Bhi,0,1))))&(d['img']>=0); e.append(0 if dis>30 else int((sv.astype(bool)!=d['vis']).sum()))
        H[k].append((len(codes),sum((v+7)//8*8 for v in ents.values()),len(ents),line.max(),cnt.max(),(line>320).sum(),(d['fp']!=0).mean()*100,0 if dis>30 else (tx!=0).sum(),*e,mis,full,dis>30))
    return dict(H)
if __name__=='__main__':
    A=collections.defaultdict(list)
    with mp.Pool(7) as p:
        for H in p.imap_unordered(job,sys.argv[1:] or ALL):
            for k,v in H.items(): A[k]+=v
    print('scene n | bg tiles 95% max | sprite tiles 50 95 max | arts | dots a line 95 max | lines over 320, mean | front % median max | text cells 50 95 max | wrong plain / front | unknown | full-screen | dissolve')
    for k in sorted(A):
        a=np.array(A[k],float); P=np.percentile; print('%2d %-8s'%(k,NAMES[k]),len(a),'|',*P(a[:,0],(95,100)).astype(int),'|',*P(a[:,1],(50,95,100)).astype(int),'|',int(a[:,2].max()),'|',*P(a[:,3],(95,100)).astype(int),'| %.2f'%a[:,5].mean(),'| %d %d'%(np.median(a[:,6]),a[:,6].max()),'|',*P(a[:,7],(50,95,100)).astype(int),'| %.1f / %.1f'%(a[:,8].mean(),a[:,9].mean()),'|',int(a[:,10].sum()),'|',int(a[:,11].sum()),'|',int(a[:,12].sum()))
