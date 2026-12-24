"""how accurate, and how strong the pattern: strength.py fit.pkl..."""
import sys; sys.path[:0]=['tools','study']
from fit2 import *
ml,mix,pen=tables(); code={int(MDW[i]):i for i in range(512)}
for f in sys.argv[1:]:
    R=[]
    for o in pickle.load(open(f,'rb')):
        t=targets(o)[:2048]; ln=np.concatenate([np.repeat(o['line'][:128],8),np.repeat(o['line'][128:],16)]); cc=np.array([[0]+[code[c] for c in l] for l in o['cols']])
        a=cc[ln,o['lut'][:2048]&15]; b=cc[ln,o['lut'][:2048]>>4]; e=np.sqrt((((t-mix[a,b])/SCALE)**2).sum(-1)); d=np.abs((ml[a]-ml[b])/SCALE)[:,0]
        r=[]
        for s in(slice(0,1024),slice(1024,2048)): h=o['h'][s]; h=h/h.sum(); r+=[(e[s]*h).sum(),(d[s]*h).sum(),(h*(a[s]!=b[s])).sum(),(h*(d[s]>0.08)).sum(),d[s][h>0].max()]
        R.append(r)
    m=np.mean(R,0); print('%-20s'%f.split('/')[-1],'background: err %.4f contrast %.4f mixed %.2f strong %.3f max %.2f | characters: err %.4f contrast %.4f mixed %.2f strong %.3f max %.2f'%tuple(m))
