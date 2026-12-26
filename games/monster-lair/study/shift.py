"""python study/shift.py [fit files]: for each scene the colours that come out most wrong, weighted by area: share of the picture, arcade, console, distance"""
import sys; FL=sys.argv[1:] or ['build/fit.pkl']; sys.argv=['fit','1']; sys.path[:0]=['tools']; from fit import *; import collections
U=pickle.load(open('build/usage.pkl','rb')); ix={int(w):i for i,w in enumerate(MDW)}
for fl in FL:
    F=pickle.load(open(fl,'rb')); print(fl)
    for f,o in enumerate(F[:NF]):
        C=collections.Counter(); L=U[f]; S=L[::max(1,len(L)//80)]
        for p,h,_ in S:
            for e in np.nonzero(h[:1024])[0]:
                l=int(o['line'][e//8 if e>=64 else 0]); pe=int(p[e])&0xfff
                if any(e in v for v in o['live']): continue
                v=int(o['lut'][e]) if (int(p[e])&0x7fff)==(int(o['ref'][e])&0x7fff) else int(o['map'][l][pe]); a,b=(v&15)-1,(v>>4)-1
                if a<0 or b<0 or a>=len(o['cols'][l]) or b>=len(o['cols'][l]): continue
                C[(int(p[e])&0x7fff,ix[o['cols'][l][a]],ix[o['cols'][l][b]])]+=float(h[e])/h.sum()/len(S)
        R=[]
        for (c,i,j),w in C.items():
            d=float(np.sqrt(((arclab([c])[0]-MIX[i,j])**2).sum())); R.append((w*d*d,w,d,(rgb(np.array([c]))[0]*255/31).astype(int).tolist(),((LV[MD[i]]+LV[MD[j]])*127.5).astype(int).tolist()))
        R.sort(reverse=True); print('%-10s'%NAMES[f],' | '.join('%.1f%% %s>%s %.2f'%(w*100,a,b,d) for _,w,d,a,b in R[:3]))
