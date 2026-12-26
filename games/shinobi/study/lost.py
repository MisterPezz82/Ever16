"""lost.py out.png scene rec ...: the moments of the last tools/many.sh where most of a picture is wrong in 8x8 places against MAME's: missing parts. MAME left, ours right"""
import sys,re,os; sys.path[:0]=['tools','study']; from cmpsheet import *
out,sc=sys.argv[1],int(sys.argv[2]); W=[]
for n in sys.argv[3:]:
    r=Rec(n)
    for l in open(f'build/play/{n}/frames.txt'):
        f=int(l.split()[0]); p=f'build/play/{n}/s{f:05d}.png'
        if int(re.search(r'fit (\d+)',l)[1])!=sc or not os.path.exists(p): continue
        rec=int(re.search(r'rec (\d+)',l)[1])
        if rec<=r.f+3: continue
        r.to(rec-3); a=snap(p); best=None
        for _ in range(4):
            q=picture(r.get()); e=np.abs(q[:224,:320].astype(float).reshape(28,8,40,8,3).mean((1,3))-a.astype(float).reshape(28,8,40,8,3).mean((1,3))).max(2); k=int((e>45).sum())
            if best is None or k<best[0]: best=(k,q,e)
            if not r.step(): break
        W.append((best[0],n,f,a,best[1]))
W.sort(key=lambda w:-w[0]); print(len(W),'pictures; places wrong: median',np.median([w[0] for w in W]),[(w[0],w[1],w[2]) for w in W[:12]],'with 6 or more:',sum(w[0]>=6 for w in W))
O=Image.new('RGB',(1280,224*4))
for i,w in enumerate(W[:8]): O.paste(Image.fromarray(w[4]),(i%2*640,i//2*224)); O.paste(Image.fromarray(w[3]),(i%2*640+320,i//2*224))
O.save(out)
