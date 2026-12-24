"""the worst colours of each scene by how much of the picture they cover: arcade colour, what the console mixes for it"""
import sys,pickle; sys.path[:0]=['tools','study']; from fit import *
def unlab(c): return c
F=pickle.load(open(sys.argv[1] if len(sys.argv)>1 else 'build/fit.pkl','rb')); U=pickle.load(open('build/usage.pkl','rb')); inv={int(w):i for i,w in enumerate(MDW)}
lev=(LV[MD]*255).astype(int)
for f in range(NF):
    o=F[f]; L=U[f]; H=sum(h for _,h,_ in L)/len(L); p=o['ref']; rows=[]; tot=0
    for e in np.nonzero(H>30)[0]:
        if e==0: continue
        v=int(o['lut'][e]); l=int(o['line'][slots(e)]); a,b=v&15,v>>4
        if a==0: continue
        ca,cb=inv[o['cols'][l][a-1]],inv[o['cols'][l][b-1]]; m=MIX[ca,cb]; t=arclab(p[e]&0x7fff); d=float(np.sqrt(((m-t)**2).sum())); rows.append((d*H[e],round(d,3),int(H[e]),int(e),(rgb(np.array(p[e]))*8.2).astype(int).tolist(),lev[ca].tolist(),lev[cb].tolist(),l)); tot+=d*H[e]
    rows.sort(reverse=True); print(NAMES[f],'mean',round(tot/H.sum(),4)); [print('   ',*r[1:]) for r in rows[:4]]
