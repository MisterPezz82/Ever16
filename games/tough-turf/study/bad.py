"""bad.py run ...: every picture of the replays beside MAME's: the mean of each run and the pictures that are furthest off; build/bad.png shows the worst (arcade left)"""
import sys,re,glob,multiprocessing as mp; sys.path[:0]=['tools']
from cmpsheet import *
def one(run):
    fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}; r=Rec(run); ring={}; O=[]
    for p in sorted(glob.glob(f'build/play/{run}/s*.png')):
        n=int(re.findall(r's(\d+)',p)[-1]); f=fr.get(n,0)
        if f<5: continue
        a=soft(snap(p)); best=None
        while r.f<f+1 and r.step():
            if r.f>=f-5: ring[r.f]=r.get()
        ring={k:v for k,v in ring.items() if k>=f-5}
        for k in sorted(ring):
            q=picture(ring[k]); e=np.abs(soft(q)-a).mean()
            if best is None or e<best[0]: best=(e,q)
        if best: O.append((best[0],run,n,f,p,best[1]))
    return sorted(O,key=lambda x:-x[0])[:14],run,np.mean([o[0] for o in O]),len(O)
if __name__=='__main__':
    with mp.Pool(6) as P: R=P.map(one,sys.argv[1:],1)
    A=[]
    for o,run,m,n in R: print(run,'mean %.2f of %d;'%(m,n),' '.join('%d:%.1f'%(x[2],x[0]) for x in o[:9])); A+=o
    A.sort(key=lambda x:-x[0]); A=A[:24]; O=Image.new('RGB',(4*648,6*232))
    from PIL import ImageDraw; d=ImageDraw.Draw(O)
    for i,x in enumerate(A): X,Y=i%4*648,i//4*232; O.paste(Image.fromarray(x[5]),(X,Y)); O.paste(Image.fromarray(snap(x[4])),(X+320,Y)); d.text((X+4,Y+212),f'{x[1]} {x[2]} {x[0]:.0f}',fill=(255,255,0))
    O.save('build/bad.png')
