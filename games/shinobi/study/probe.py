import sys; sys.path[:0]=['tools']; from recs import *
S={'grey0':('s00a',450,590,10),'grey3':('w30',450,590,10),'grey1':('win0',1850,1960,10),'file0':('s00a',630,760,10),'file0b':('s00a',1085,1110,5),'file1':('w11',1085,1110,5),'file2':('w22',1085,1110,5),'file3':('w31',1085,1110,5),'file4':('w41',1085,1110,5),'stamp0':('k0',2985,3080,8),'bintro':('k0',3110,3170,8),'end':('k4',5830,7600,60),'m2s2':('w22',1140,5000,100),'name':('kill1',2600,2760,10),'rank':('kill1',2790,3000,20),'title':('demo',20,360,20),'bonus':('k0',3300,3880,40)}
V={}
for k,(n,a,b,st) in S.items():
    r=Rec(n); L=[]
    for f in range(a,b,st):
        r.to(f); c=r.get(); L.append(np.concatenate([c['pal'][:1024]])); 
    L=np.array(L); V[k]=(L[0],(L==L[0]).all(0)); d=c; print(k,'pages %04x %04x'%(c['t'][0x740],c['t'][0x741]),'rows',[int(x) for x in np.unique(np.nonzero(L[0][64:])[0]//8+8)][:40], 'w', '%04x %04x'%(c['w'][0x20//2],c['w'][0x26//2]))
import itertools
ok=np.ones(1024,bool)
for k in V: ok&=V[k][1]
print('words constant in all',ok.sum())
best=sorted(np.nonzero(ok)[0],key=lambda e:-len({int(V[k][0][e]) for k in V}))[:12]
for e in best: print(hex(e),{k:hex(int(V[k][0][e])) for k in V})
