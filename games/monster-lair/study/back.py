"""what lies behind everything (colour 0 of each palette): the console colours it gets in each palette in use, by share of the picture"""
import sys; sys.path[:0]=['tools']
from fit import *; import pickle
U=pickle.load(open('build/usage.pkl','rb')); F=pickle.load(open('build/fit.pkl','rb')); inv={int(w):i for i,w in enumerate(MDW)}
for f,L in sorted(U.items()):
    o=F[f]; c=collections.Counter(); w=int(o['ref'][0])&0xfff
    for p,h,_ in L[::5]:
        for e in np.nonzero(h[:1024:8]>0)[0]*8:
            l=o['line'][slots(int(e))]; v=int(o['map'][l][w]); c[tuple(sorted(tuple((LV[MD[inv[o['cols'][l][q-1]]]]*255).astype(int).tolist()) for q in {v&15,v>>4}))]+=h[e]/71680/len(L[::5])
    print(NAMES[f],(rgb(np.array([w]))[0]*8.2).astype(int).tolist(),' | '.join('%.1f%% %s'%(x*100,k) for k,x in c.most_common(4)))
