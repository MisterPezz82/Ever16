"""the biggest plain areas whose console colour is furthest off: share of the picture, arcade colour, what the console makes of it"""
import sys; sys.path[:0]=['tools']
from fit import *; import pickle
U=pickle.load(open('build/usage.pkl','rb')); F=pickle.load(open('build/fit.pkl','rb')); TH=float(sys.argv[1]) if len(sys.argv)>1 else .09
inv={int(w):i for i,w in enumerate(MDW)}; tot=0; bad=0
for f,L in sorted(U.items()):
    o=F[f]; h=sum(x[1].astype(float) for x in L)/len(L); h/=h.sum(); ref=o['ref']; al=arclab(ref&0x7fff); E=[]
    for e in np.nonzero(h[:1024]>.004)[0]:
        v=int(o['lut'][e]); l=o['line'][0 if e<64 else e//8]
        if not v&15: continue
        a,b=inv[o['cols'][l][(v&15)-1]],inv[o['cols'][l][(v>>4)-1]]; d=float(np.sqrt(((al[e]-MIX[a,b])**2).sum())); E.append((h[e]*max(0,d-.03),d,h[e],e,[round(x*8.2) for x in rgb(np.array([ref[e]]))[0]],[tuple((LV[MD[x]]*255).astype(int).tolist()) for x in{a,b}]))
    tot+=sum(x[0] for x in E); E=[x for x in sorted(E,reverse=True) if x[1]>TH]; bad+=sum(x[2] for x in E); print(NAMES[f],' | '.join('%.1f%% off %.3f %d %s %s'%(x[2]*100,x[1],x[3],x[4],x[5]) for x in E[:3]))
print('sum %.4f, share of the picture beyond %.2f: %.3f'%(tot,TH,bad/len(U)))
