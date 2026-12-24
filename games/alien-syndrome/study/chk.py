import sys; sys.path[:0]=['tools','study']; from need import *; from scenes import ALL
def job2(n):
    R=pickle.load(open('build/cut.pkl','rb')); st={}
    for k in R:
        for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
    r=Rec(n); fg=collections.defaultdict(list); cut=collections.Counter(); ex={}; on=collections.Counter(); p0=collections.Counter(); rec=0
    while r.to(r.f+23):
        c=r.get(); kk=key(c); fg[kk].append(((layer(c,0)[1]!=0).mean(),r.f)); p0[int(c['pal'][0])]+=1; on[kk,bool(int(c['w'][0x10])&0x20)]+=1
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or top>=bot: continue
            p=int(a[2])&255; p=p-256 if p>127 else p; f=int(a[2])>>8&1; ap=abs(p); ad=(int(a[3])+p-(ap-1 if f else 0))&0xffff
            c_=[(k,y) for k,y in st[(BANK[int(a[4])>>8&15],ad,ap)] if (k[2]-y if p>0 else y+1)>=bot-top]; k,y=min(c_,key=lambda z:z[0][2]); row=y if p>0 else k[2]-1-y; 
            if row and top>0: cut['top',kk]+=1; ex.setdefault(('top',kk),(n,r.f,top,row,k))
            if row+bot-top<k[2] and bot<224: cut['bottom',kk]+=1; ex.setdefault(('bottom',kk),(n,r.f,top,bot,row,k,int(a[4])&63))
    return dict(fg),cut,ex,on,p0
if __name__=='__main__':
    F=collections.defaultdict(list); C=collections.Counter(); E={}; O=collections.Counter(); P=collections.Counter()
    with mp.Pool(21) as p:
        for n,(fg,cut,ex,on,p0) in zip(ALL,p.imap(job2,ALL)):
            C+=cut; O+=on; P+=p0
            for k,v in ex.items(): E.setdefault(k,v)
            for k,v in fg.items(): F[k]+=[(a,n,f) for a,f in v]
    for k in sorted(F): v=[a for a,_,_ in F[k]]; print(k,'fg cover',np.round(np.percentile(v,(5,50,95,100)),3),[x for x in F[k] if x[0]>0][:3],'screen on/off',O[k,True],O[k,False])
    print(C); [print(k,v) for k,v in E.items()]; print('colour 0',P)
