"""render.py out.png rec:frame,... fit.pkl ...: one arcade picture, then the same in the colours of each fit (mixed colour of each dot pair, no replay needed)"""
import sys; sys.path[:0]=['study']; from framecol import *; from PIL import Image
def pic(rec,f,fits):
    r=Rec(rec); r.to(f); c=r.get(); i,d=frame(c); i=np.where(d['sh'],0,i); p=c['pal'].astype(int); k=key(c); CO=pickle.load(open('build/contents.pkl','rb')); ix={x:n for n,x in enumerate(CO)}; inv={int(w):n for n,w in enumerate(MDW)}
    o=[rgb(p)[i]*8.2]; yy,xx=np.indices(i.shape)
    for ft in fits:
        F=pickle.load(open(ft,'rb'))[k]; T=np.zeros((2048,2,3))
        for e in range(2048):
            w=p[e]&0x7fff; g=slots(e); l=int(F['line'][g])
            if e>=1024:
                q=c['pal'][1025+(g-128)*16:1039+(g-128)*16].astype('>u2').tobytes(); l=F['cline'][ix[q]] if q in ix else l; v=int(F['map'][l][w&0xfff])
            else: v=int(F['lut'][e]) if w==(int(F['ref'][e])&0x7fff) else int(F['map'][l][w&0xfff])
            for n,b in enumerate((v&15,v>>4)): T[e,n]=LV[MD[inv[F['cols'][l][max(b-1,0)]]]]*255 if b else 0
        o.append(T[i,(xx+yy)&1])
    return np.hstack([x[:224,:320] for x in o])
a=sys.argv; O=np.vstack([pic(x.split(':')[0],int(x.split(':')[1]),a[3:]) for x in a[2].split(',')]); Image.fromarray(O.clip(0,255).astype(np.uint8)).resize((O.shape[1]*2,O.shape[0]*2),0).save(a[1])
