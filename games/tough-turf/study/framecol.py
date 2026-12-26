"""framecol.py rec frame [n [fit]]: the colours of one arcade picture by dots covered, and what the console mixes for each. e: palette entry (>=1024 a sprite colour)"""
import sys,pickle; sys.path[:0]=['tools','study']; from fit import *; from recs import *; from need import key
def table(rec,f,fit='build/fit.pkl',sc=None):
    r=Rec(rec); r.to(f); c=r.get(); i,d=frame(c); i=np.where(d['sh'],0,i); H=np.bincount(i.ravel(),minlength=2048); k=key(c) if sc is None else sc
    o=pickle.load(open(fit,'rb'))[k]; CO=[x for x in pickle.load(open('build/contents.pkl','rb'))]; ix={x:n for n,x in enumerate(CO)}; inv={int(w):i for i,w in enumerate(MDW)}; R=[]
    p=c['pal'].astype(int)
    for e in np.argsort(-H):
        e=int(e)
        if H[e]<40: break
        w=p[e]&0x7fff; g=slots(e); l=int(o['line'][g])
        if e>=1024: key_=c['pal'][1025+(g-128)*16:1039+(g-128)*16].astype('>u2').tobytes(); l=o['cline'][ix[key_]] if key_ in ix else l; v=int(o['map'][l][w&0xfff])
        elif w==(int(o['ref'][e])&0x7fff): v=int(o['lut'][e])
        else: v=int(o['map'][l][w&0xfff])
        a,b=(v&15)-1,(v>>4)-1
        if a<0: continue
        ca,cb=inv[o['cols'][l][a]],inv[o['cols'][l][b]]; m=MIX[ca,cb]; t=arclab(w); q=(LV[MD]*255).astype(int)
        R.append((int(H[e]),e,l,(rgb(np.array(w))*8.2).astype(int).tolist(),q[ca].tolist(),q[cb].tolist(),round(float(np.sqrt(((m-t)**2).sum())),3)))
    return NAMES[k],R
if __name__=='__main__':
    a=sys.argv; n,R=table(a[1],int(a[2]),*(a[4:5])); print(n,'mean',round(sum(r[0]*r[-1] for r in R)/sum(r[0] for r in R),4)); [print(*r) for r in R[:int(a[3]) if len(a)>3 else 20]]
