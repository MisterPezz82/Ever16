import sys; sys.path.insert(0,'tools'); from recs import *; import collections,multiprocessing as mp
D=open('build/prog.bin','rb').read(); W=lambda a:int.from_bytes(D[a:a+2],'big'); L=lambda a:int.from_bytes(D[a:a+4],'big')
def seen(n):
    r=Rec(n); o=collections.Counter()
    while r.to(r.f+3):
        c=r.get()
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or top>=bot: continue
            o[(int(a[4])>>8&15,int(a[3]),int(a[2])&0x1ff,bot-top,int(a[0])&255)]+=1
    return o
if __name__=='__main__':
    n=(0x2e6f4-0x2c000)//6; print('frames',n,'desc',[(D[0x2e6f4+4*i],D[0x2e6f5+4*i],W(0x2e6f6+4*i)) for i in range(8)])
    F=[(W(0x2c000+6*i),L(0x2c002+6*i)) for i in range(n)]; print([(hex(a),hex(b)) for a,b in F[:6]])
    names='r0 r1 r2 r3 r4 r5 r6 b0 b1 b2 b3 b4 b5 b6 demo mortal'.split(); U=collections.Counter()
    with mp.Pool(16) as p:
        for o in p.map(seen,names): U+=o
    print('distinct',len(U),U.most_common(5))
    S=collections.defaultdict(list)
    for i,(d,a) in enumerate(F):
        q=0x2e6f4+d
        if q+4>len(D) or not D[q] or not D[q+1]: continue
        h,w,pt=D[q],D[q+1],D[q+1]//2; S[a>>17&7 if 0 else a>>17].append(((a>>1)&0xffff,h,w,pt,i))
    print({k:len(v) for k,v in S.items()}); BKi={7:3,11:2,13:1,14:0}; miss=collections.Counter(); multi=0; ok=0
    for (b,ad,pt,h,top),c in U.items():
        p=pt&255; p=p-256 if p>127 else p; f=pt>>8; first=(ad+p+(-abs(p)+1 if f else 0))&0xffff if 1 else 0
        hit=[z for z in S[BKi[b]] if z[3]==abs(p) and z[3] and (first-z[0])%z[3]==0 and 0<=(first-z[0])//z[3]<z[1]]
        if not hit: miss[(b,hex(ad),p,f,h,top)]+=c
        else: ok+=1; multi+=len(hit)>1
    print('ok',ok,'multi',multi,'missing',len(miss),miss.most_common(12))
    import pickle; pickle.dump((dict(S),U),open('build/pics.pkl','wb')); print('odd widths',sum(z[2]&1 for v in S.values() for z in v)); print('rec',sorted(S[0])[:12]); A=sum(len(set((x[0],x[1],x[3]) for x in v)) for v in S.values()); print('distinct pictures',A,'area KB',sum(h*pt*2 for v in S.values() for _,h,_,pt in set((x[0],x[1],x[3]) for x in v) for h,pt in [(h,pt)])//1024 if 0 else sum(x[1]*x[2]*2 for v in S.values() for x in {(y[0],y[1],y[3]) for y in v})//1024)
