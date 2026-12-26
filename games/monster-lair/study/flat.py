"""big plain areas and the pair of console colours each is made of: share, arcade colour, the two, how far apart they are (lightness, hue), error"""
import sys; sys.path[:0]=['tools']
from fit import *; import pickle
from fit import _ml
U=pickle.load(open('build/usage.pkl','rb')); F=pickle.load(open('build/fit.pkl','rb')); inv={int(w):i for i,w in enumerate(MDW)}; W=0
for f,L in sorted(U.items()):
    o=F[f]; c=collections.Counter(); n=len(L)
    for p,h,_ in L[::5]:
        for e in np.nonzero(h[:1024]>700)[0]: c[(slots(int(e)),int(p[e])&0x7fff)]+=h[e]/71680/(n/5)
    r=[]
    for (g,w),s in c.most_common(12):
        l=o['line'][g]; v=int(o['map'][l][w&0xfff]); a,b=inv[o['cols'][l][(v&15)-1]],inv[o['cols'][l][(v>>4)-1]]; d=_ml[a]-_ml[b]; er=float(np.sqrt(((arclab(np.array([w]))[0]-MIX[a,b])**2).sum())); ch=float(np.hypot(d[1],d[2])); W+=s*(abs(d[0])+2*ch)
        if s>.03 and (abs(d[0])>.08 or ch>.06 or er>.045): r.append('%.0f%% %s=%s+%s dL %.2f dC %.2f err %.3f'%(s*100,(rgb(np.array([w]))[0]*8.2).astype(int).tolist(),(LV[MD[a]]*255).astype(int).tolist(),(LV[MD[b]]*255).astype(int).tolist(),abs(d[0]),ch,er))
    print(NAMES[f],' | '.join(r[:5]))
print('roughness %.3f'%W)
