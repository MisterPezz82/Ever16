"""bytes of the work memory the console sees that tell one kind of screen from another"""
import sys; sys.path[:0]=['tools']; from recs import *
def get(n,a,b,st):
    r=Rec(n); L=[]
    for f in range(a,b,st):
        r.to(f); c=r.get(); L.append(np.concatenate([c['w'].astype('>u2').view(np.uint8),c['t'][0x700:0x800].astype('>u2').view(np.uint8)]))
    return np.array(L)
nm=lambda i: hex(0xf000+i) if i<512 else hex(0xd600+i-512) if i<1024 else 'text %x'%(0xe00+i-1024)
def tell(t,A,B):
    A=np.concatenate(A);B=np.concatenate(B); print(t)
    for i in range(A.shape[1]):
        a=set(A[:,i].tolist());b=set(B[:,i].tolist())
        if not a&b and len(a)<4: print('  ',nm(i),[hex(x) for x in sorted(a)],'against',[hex(x) for x in sorted(b)][:10])
file2=[get('w22',1081,1116,2)]; m2s2=[get('w22',1124,5200,41)]
tell('file2/m2s2',file2,m2s2)
f0=[get('s00a',617,768,3),get('s00a',1081,1115,3),get('s00a',428,610,5),get('w41',1081,1115,3)]; end=[get('end',1083,2470,13),get('k4',5830,6100,7)]
tell('file and grey/end',f0,end)
st=[get('x0a',1081,1190,5),get('k0',2975,3076,5)]; bi=[get('x0a',1204,1300,5)]; bo=[get('x0a',1340,1900,20)]; tell('stamp/bonus intro',st,bi); tell('bonus intro/bonus',bi,bo)
tell('grey/file',[f0[2]],[f0[0],f0[1]])
