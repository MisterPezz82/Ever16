"""pair.py out.png run:frame ...: arcade left, console right"""
import sys; sys.path[:0]=['tools']
from cmpsheet import *
def row(run,n):
    fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}; f=fr[n]; r=Rec(run); best=None; a=snap(f'build/play/{run}/s{n:05d}.png'); r.to(max(1,f-5))
    while r.f<=f+1:
        q=picture(r.get()); e=np.abs(soft(q)-soft(a)).mean()
        if best is None or e<best[0]: best=(e,q)
        if not r.step(): break
    return np.concatenate([best[1],a.astype(np.uint8)],1)
L=[row(x.split(':')[0],int(x.split(':')[1])) for x in sys.argv[2:]]; C=2 if len(L)>3 else 1
while len(L)%C: L.append(L[-1]*0)
O=np.concatenate([np.concatenate(L[i:i+C],1) for i in range(0,len(L),C)]); z=3 if C==1 else 1.5
Image.fromarray(O).resize((int(O.shape[1]*z/1.5),int(O.shape[0]*z/1.5)),0).save(sys.argv[1])
