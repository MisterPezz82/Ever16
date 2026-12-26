"""each.py run recording first last: every console picture against the arcade's nearest ones; the worst go to build/each.png, console left, arcade right"""
import sys; sys.path[:0]=['tools']
from cmpsheet import *
run,rec,a,b=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}; r=Rec(rec); ring={}; out=[]
for f in range(a,b):
    im=snap(f'build/play/{run}/s{f:05d}.png'); q=fr[f]
    while r.f<q+1 and r.step():
        if r.f>=q-5: ring[r.f]=picture(r.get())
    ring={k:v for k,v in ring.items() if k>=q-5}; s=soft(im); e=min((np.abs(soft(v)-s).mean(),k-q) for k,v in ring.items()); out.append((e[0],f,e[1],im,ring[q+e[1]]))
print(' '.join('%d:%.1f(%d)'%(f,e,k) for e,f,k,_,_ in out))
W=sorted(out,key=lambda x:-x[0])[:12] if len(sys.argv)<6 else out[::max(1,len(out)//12)][:12]; W.sort(key=lambda x:x[1]); O=Image.new('RGB',(3*640,4*224))
for i,(e,f,k,x,y) in enumerate(W): O.paste(Image.fromarray(x),(i%3*640,i//3*224)); O.paste(Image.fromarray(y),(i%3*640+320,i//3*224))
print([x[1] for x in W]); O.save('build/each.png')
