"""which 8 colours of the scenery (or which sprite palette) come out worst in each scene: mean error over the dots of the picture that shows most of them"""
import sys; sys.path[:0]=['tools']; from fit import *
U=pickle.load(open('build/usage.pkl','rb')); F=pickle.load(open('build/fit.pkl','rb')); inv={int(w):i for i,w in enumerate(MDW)}
for k in range(len(NAMES)):
    f=F[k]; L=U[k]; cols=np.array([[inv[c] for c in cl] for cl in f['cols']]); lut=np.array(f['lut']); ref=f['ref']; t=arclab(ref&0x7fff); W=np.zeros(128); 
    for _,h,_ in L[::3]: W=np.maximum(W,h[:1024].reshape(128,8).sum(1))
    H=sum(h for _,h,_ in L)/len(L); r=[]
    for g in range(8,128):
        e=np.arange(g*8,g*8+8); w=H[e]
        if W[g]<1500: continue
        v=lut[e]; l=f['line'][g]; a=np.maximum((v&15)-1,0); b=np.maximum((v>>4)-1,0); m=MIX[cols[l][a],cols[l][b]]; d=np.sqrt(((t[e]-m)**2).sum(1)); mean=(w*d).sum()/w.sum(); q=w/w.sum(); va=np.sqrt((q*((t[e,0]-(q*t[e,0]).sum())**2)).sum()); vb=np.sqrt((q*((m[:,0]-(q*m[:,0]).sum())**2)).sum())
        r.append((round(float(mean),3),g,int(W[g]),'contrast %.3f now %.3f'%(va,vb)))
    print(NAMES[k],sorted(r)[::-1][:5])
