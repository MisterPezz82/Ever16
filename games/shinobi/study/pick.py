"""pick.py run rec out.png frame ...: the console's picture at these frames of the emulator beside the arcade's (nearest of the last ones)"""
import sys,os; sys.path[:0]=['tools']; from cmpsheet import *
run,rec,out=sys.argv[1:4]; F=[int(x) for x in sys.argv[4:]]
fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}; r=Rec(rec); ring={}; W=4; O=Image.new('RGB',(W*640,(len(F)+W-1)//W*224))
for i,n in enumerate(F):
    f=fr[n]; q=snap(f'build/play/{run}/s{n:05d}.png'); a=soft(q); best=None
    while r.f<f+1 and r.step():
        if r.f>=f-5: ring[r.f]=r.get()
    for k in sorted(ring):
        if f-5<=k<=f+1:
            p=picture(ring[k]); e=np.abs(soft(p)-a).mean()
            if best is None or e<best[0]: best=(e,k-f,p)
    ring={k:v for k,v in ring.items() if k>f-6}; print(n,f,'%.1f(%d)'%best[:2],end=' '); O.paste(Image.fromarray(q),(i%W*640,i//W*224)); O.paste(Image.fromarray(best[2]),(i%W*640+320,i//W*224))
print(); O.save(out)
