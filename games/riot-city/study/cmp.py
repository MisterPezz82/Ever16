"""arcade, then each fit, for chosen captures: python study/cmp.py out.png fit.pkl... -- index..."""
import sys; sys.path[:0]=['tools','study']
from fit2 import *
import fit2
from PIL import Image
a=sys.argv; k=a.index('--'); fs=[pickle.load(open(x,'rb')) for x in a[2:k]]; idx=[int(x) for x in a[k+1:]]
def pic(o,f):
    p,i=o['where'][len(o['where'])//2]; c=Cap(p)[i]; t=c['t']; Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); w=t[(Y>>3)*64+(X>>3)]; hide=(w&0x7fff)==0x201
    _,q=frame_of(c); e=np.where(q['fp']!=0,q['fg'],q['bg']); e=np.where(q['tp']!=0,q['tc'],e); e=np.where(q['vis'],1024+q['img'],e)
    if f is None: r=rgb(c['pal'])[e]*255/31
    else:
        ln=np.concatenate([np.repeat(f['line'][:128],8),np.repeat(f['line'][128:],16)]); lu=f['lut'][e]; pr=((X+Y)&1)==1; v=np.where(pr,lu>>4,lu&15); C=np.array([[0]+l for l in f['cols']])[ln[e],v]
        r=np.stack([LV[C>>1&7],LV[C>>5&7],LV[C>>9&7]],-1)*255
    r=np.array(r); r[hide]=0; return Image.fromarray(r.clip(0,255).astype(np.uint8))
W0,H0=320,224; O=Image.new('RGB',(W0*(1+len(fs)),H0*len(idx)))
for y,i in enumerate(idx):
    for x,f in enumerate([None]+[f[i] for f in fs]): O.paste(pic(fs[0][i],f),(x*W0,y*H0))
O=O if len(idx)>4 else O.resize((O.width*2,O.height*2),0); O.save(a[1])
