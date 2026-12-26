"""how coarse the dithering is: python study/pairsize.py. For each scene the largest areas whose two console colours differ clearly in tint, with the share of the picture, the difference and the arcade's colour"""
import sys; sys.argv=['fit','1']; sys.path[:0]=['tools']; import pickle,collections; from fit import *; from fit import _d
F=pickle.load(open('build/fit.pkl','rb')); U=pickle.load(open('build/usage.pkl','rb')); idx={int(w):i for i,w in enumerate(MDW)}
for f,o in enumerate(F[:NF]):
    C=collections.Counter(); L=U[f]
    for p,h,_ in L[::max(1,len(L)//60)]:
        n=h.sum()
        for e in np.nonzero(h[:1024])[0]:
            l=int(o['line'][e//8 if e>=64 else 0]); v=int(o['map'][l][int(p[e])&0xfff]) if int(p[e])!=int(o['ref'][e]) else int(o['lut'][e]); a,b=(v&15)-1,(v>>4)-1
            if a==b or a<0 or b<0: continue
            i,j=idx[o['cols'][l][a]],idx[o['cols'][l][b]]; d=float(np.sqrt((_d[i,j,1:]**2).sum()))
            if d>0.08: C[(int(p[e])&0xfff,i,j,round(d,2))]+=float(h[e])/n/len(L[::max(1,len(L)//60)])
    print('%-10s %.3f'%(NAMES[f],o['err']),' | '.join('%.1f%% %s %s+%s %.2f'%(v*100,(rgb(np.array([k[0]]))[0]*255/31).astype(int).tolist(),(LV[MD[k[1]]]*255).astype(int).tolist(),(LV[MD[k[2]]]*255).astype(int).tolist(),k[3]) for k,v in C.most_common(3) if v>.02))
