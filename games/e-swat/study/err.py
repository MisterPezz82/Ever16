"""How far a stage's colours are from the arcade's: python study/err.py STAGE fits..."""
import sys; sys.path[:0]=['tools']
from fit import *
f=int(sys.argv[1]); L=pickle.load(open('build/usage.pkl','rb'))[f%22]; W=sum(h for _,h,_ in L)/len(L); inv={int(v):i for i,v in enumerate(MDW)}
for n in sys.argv[2:]:
    o=pickle.load(open(f'build/{n}.pkl','rb'))[f]; r={}; lv={e for v in o['live'] for e in v}
    for g in list(range(8,128))+list(range(128,192)):
        ix=np.arange(g*8,g*8+8) if g<128 else 1024+(g-128)*16+np.arange(1,15); w=np.where(np.isin(ix,list(lv)),0,W[ix])
        if w.sum()<1: continue
        lu=o['lut'][ix]; c=[0]+[inv[x] for x in o['cols'][o['line'][g]]]; m=MIX[[c[v&15] for v in lu],[c[v>>4] for v in lu]]; r[g]=(w.sum(),(((arclab(o['ref'][ix]&0x7fff)-m)**2).sum(-1)*w).sum())
    t=lambda k:(sum(r[g][1] for g in k)/sum(r[g][0] for g in k))**.5
    print(n,'tiles %.4f sprites %.4f'%(t([g for g in r if g<128]),t([g for g in r if g>=128])),' '.join('%d:%.3f'%(p-128,(r[p][1]/r[p][0])**.5) for p in sorted((g for g in r if g>=128),key=lambda g:-r[g][0])[:8]))
