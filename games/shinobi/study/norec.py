"""norec.py [rec ...]: every sprite of the recordings against the program's table of pictures: those not in it, and how many sprite dots a line needs"""
import sys,glob,os,collections,multiprocessing as mp; sys.path[:0]=['tools']; from recs import *; from gfx import *
def job(n):
    st={}
    for k in pictures():
        for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
    r=Rec(n); bad=collections.Counter(); ex={}; used=set(); line=0; at=0; cnt=0; big=collections.Counter()
    while r.step():
        sp=r.m[576:592]; t=sp.tobytes()
        L=np.zeros(224,int); c=0
        for a in sp.astype(int).reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or top>=bot: continue
            p=int(a[2])&255; p=p-256 if p>127 else p; f=int(a[2])>>8&1; ap=abs(p); ad=(int(a[3])+p-(ap-1 if f else 0))&0xffff; b=int(a[4])>>8&15
            if p==0: big[(hex(int(a[3])),b,f,int(a[4])&63,top,bot)]+=1; continue
            c_=[(k,y) for k,y in st.get((BANK.get(b,9),ad,ap),[]) if (k[2]-y if p>0 else y+1)>=bot-top]
            c+=1; L[top:min(bot,224)]+=ap*4
            if c_: used.add(c_[0][0])
            else: k=(b,hex(int(a[3])),p,f); bad[k]+=1; ex.setdefault(k,(n,r.f,top,bot,int(a[1])-0xb8))
        if L.max()>line: line=L.max(); at=r.f
        cnt=max(cnt,c)
    return n,bad,ex,used,line,at,cnt,big
if __name__=='__main__':
    N=sys.argv[1:] or sorted(os.path.basename(p) for p in glob.glob('build/rec/*')); U=set(); B=collections.Counter(); X={}; G=collections.Counter()
    with mp.Pool(7) as p:
        for n,bad,ex,used,line,at,cnt,big in p.imap(job,N):
            U|=used; B+=bad; G+=big; X.update(ex); print(n,'missing',sum(bad.values()),'dots a line',line,'at',at,'sprites',cnt)
    print('pictures seen',len(U),'of',len(pictures())); print(B.most_common(20)); print([(k,X[k]) for k,_ in B.most_common(12)]); print('pitch 0:',G.most_common(20))
