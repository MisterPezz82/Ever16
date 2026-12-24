"""Which colours flash in a stage, where they are in sight, and which change together: python study/flash.py AREA runs...   (run in the folder with the dumps)"""
import sys,glob,collections; sys.path[:0]=['tools','sim']
from compare import *
from multiprocessing import Pool
def one(f):
    w=open(f,'rb').read()[73732:]; g=lambda a:int.from_bytes(w[a:a+2],'big')
    if g(0xc45c)*3+g(0xc45a)!=AREA or f and w[0xc466+1] not in(0x2c,0x28) and w[0xc466] not in(0x2c,0x28): return
    A,c=model(f); s=collections.Counter()
    for l in(0,1):
        a,p,_,_=layer(c,l)
        for cell in (a+p).reshape(28,8,40,8).transpose(0,2,1,3).reshape(-1,64): s.update(set(cell.tolist()))
    return g(0xcd0c),c['pal'][:1024].astype(int),s
AREA=int(sys.argv[1])
if __name__=='__main__':
    fs=[f for r in sys.argv[2:] for f in sorted(glob.glob(f'build/play/{r}/d*.bin'))]
    with Pool(12) as p: R=[x for x in p.map(one,fs) if x]
    P=np.array([x[1] for x in R]); print(len(R),'dumps'); T=collections.defaultdict(list)
    for e in range(64,1024):
        if len(set(P[:,e].tolist()))>1 and any(x[2][e] for x in R): T[P[:,e].tobytes()].append(e)
    F=pickle.load(open('build/fit.pkl','rb'))[AREA]; live={e for v in F['live'] for e in v}
    for v in sorted(T.values()):
        c=[x[0] for x in R if any(x[2][e] for e in v)]; print([(e//8,e%8) for e in v],'camera',min(c),max(c),'cells %.1f'%(sum(x[2][e] for x in R for e in v)/len(c)),'live' if set(v)<=live else 'NOT',[hex(x) for x in sorted(set(P[:,v[0]].tolist()))][:5])
