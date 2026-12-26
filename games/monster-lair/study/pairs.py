"""python study/pairs.py out.png columns run:frame ...: the console's picture of a replay beside the arcade's"""
import sys; sys.path[:0]=['tools']; from cmpsheet import *
out,W=sys.argv[1],int(sys.argv[2]); L=sys.argv[3:]; H=(len(L)+W-1)//W; O=Image.new('RGB',(W*648,H*228)); tot=[]
for i,a in enumerate(L):
    run,n=a.split(':'); rec=run.split('@')[-1]; run=run.split('@')[0]; n=int(n); fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}; f=fr[n]; r=Rec(rec); r.to(max(1,f-6)); im=snap(f'build/play/{run}/s{n:05d}.png'); s=soft(im); best=None
    for k in range(8):
        q=picture(r.get()); e=np.abs(soft(q)-s).mean()
        if best is None or e<best[0]: best=(e,q)
        if not r.step(): break
    tot.append(best[0]); O.paste(Image.fromarray(im),(i%W*648,i//W*228)); O.paste(Image.fromarray(best[1]),(i%W*648+322,i//W*228))
O.save(out); print(' '.join('%.1f'%t for t in tot))
