import sys,pickle; sys.path[:0]=['tools']; from fit import *
F=pickle.load(open('build/fit.pkl','rb')); lev=(LV[MD]*255).astype(int)
for f,e in ((1,96),(5,210),(5,251),(7,546),(6,323),(6,325)):
    p=F[f]['ref'][e]; t=arclab(p&0x7fff); d=((MIX-t)**2).sum(-1); 
    print(NAMES[f],e,(rgb(np.array(p))*8.2).astype(int),'plain best',end=' ')
    dd=np.diag(d); k=int(dd.argmin()); print(lev[k],round(dd[k]**.5,3))
    for mu in(1,2.5):
        c=d+PEN*LAM*mu; I=np.argsort(np.triu(c)+np.tril(np.full(c.shape,9.),-1),axis=None)[:4]; print('  mu',mu,[(lev[i//512].tolist(),lev[i%512].tolist(),round(d[i//512,i%512]**.5,3),round(PEN[i//512,i%512],4)) for i in I])
