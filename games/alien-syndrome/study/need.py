"""console tiles that each scene needs at once: backgrounds (different codes in view) and sprites"""
import sys; sys.path[:0]=['tools','study']; from recs import *; import collections,multiprocessing as mp,pickle
from gfx import *; from scenes import ALL
def key(c):
    w=c['w']; t=c['t']; m=int(w[0x18])>>8&31; pg=(int(t[0xe80//2]),int(t[0xe82//2])); rd=int(w[0x80])>>8
    if m in(1,4): return 0
    if m&8 and int(t[4*64+32])==0x8053 and int(t[4*64+33])==0x8045: return 16
    if pg==(0,0x1111): return 15
    return (8 if pg==(0x1111,0) else 1)+rd
def job(n):
    R=pickle.load(open('build/cut.pkl','rb')); st={}
    for k in R:
        for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
    r=Rec(n); O=collections.defaultdict(lambda:[0]*5); H=collections.defaultdict(list)
    while r.to(r.f+20):
        c=r.get(); t=c['t']; codes=set()
        for l in(0,1):
            page,sx,sy=(int(t[(a+2*l)//2]) for a in(0xe80,0xe98,0xe90)); x0=(0xc0-sx)&0x3ff
            Y=((np.arange(29)*8+sy)&511)[:,None]; X=((np.arange(41)*8+x0)&1023)[None]; pg=(page>>(4*((Y>>8)*2+(X>>9))))&15; w=c['tr'][pg*2048+((Y&255)>>3)*64+((X&511)>>3)]&0x1fff
            for v in np.unique(w):
                if T[v].any(): codes.add((l,int(v)))
        ents={}; mis=0
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or top>=bot: continue
            p=int(a[2])&255; p=p-256 if p>127 else p; f=int(a[2])>>8&1; ap=abs(p); ad=(int(a[3])+p-(ap-1 if f else 0))&0xffff; c_=st.get((BANK.get(int(a[4])>>8&15,9),ad,ap),[]); c_=[(k,y) for k,y in c_ if (k[2]-y if p>0 else y+1)>=bot-top]
            if not c_: mis+=1; continue
            k=min(c_,key=lambda z:z[0][2]); ents[(k[0],int(a[4])&63)]=sum((w*h) for _,_,w,h in R[k[0]][1])
        s=sum((v+7)//8*8 for v in ents.values()); o=O[key(c)]; H[key(c)].append((len(codes),s,len(ents)))
        o[0]+=1; o[4]+=mis
    return dict(H),{k:v for k,v in O.items()}
if __name__=='__main__':
    A=collections.defaultdict(list); M=collections.Counter()
    with mp.Pool(21) as p:
        for H,O in p.imap_unordered(job,ALL):
            for k,v in H.items(): A[k]+=v
            for k,o in O.items(): M[k]+=o[4]
    for k in sorted(A): a=np.array(A[k]); print(k,len(a),'bg tiles 95/max',np.percentile(a[:,0],(95,100)),'sprite tiles',np.percentile(a[:,1],(50,95,100)),'arts',a[:,2].max(),'both',(a[:,0]+a[:,1]).max(),'unknown',M[k])
