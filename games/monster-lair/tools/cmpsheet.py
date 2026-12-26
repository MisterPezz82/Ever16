"""cmpsheet.py run recording out.png [n]: console pictures of a replayed recording beside what the arcade shows. Prints how far apart they are"""
import sys,glob,re; sys.path[:0]=['tools']; from recs import *; from PIL import Image
def soft(a): a=a.astype(float); return (a[:-2,:-2]+a[1:-1,:-2]+a[:-2,1:-1]+a[1:-1,1:-1])/4
def snap(p):
    im=np.array(Image.open(p).convert('RGB')); 
    if im.shape!=(224,320,3): im=np.array(Image.open(p).convert('RGB').resize((320,224),0))
    return im
if __name__=='__main__':
    run,rec,out=sys.argv[1:4]; N=int(sys.argv[4]) if len(sys.argv)>4 else 12
    fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}
    S=sorted(glob.glob(f'build/play/{run}/s*.png')); S=[s for s in S if fr.get(int(re.findall(r's(\d+)',s)[-1]),0)>4]; step=max(1,len(S)//N); S=S[::step][:N]; r=Rec(rec); ring={}; rows=[]
    for p in S:
        f=fr[int(re.findall(r's(\d+)',p)[-1])]; best=None; a=soft(snap(p))
        while r.f<f+1 and r.step():
            if r.f>=f-5: ring[r.f]=r.get()
        for k in sorted(k for k in ring if f-5<=k<=f+1):
            q=picture(ring[k]); e=np.abs(soft(q)-a).mean()
            if best is None or e<best[0]: best=(e,k-f,q)
        ring={k:v for k,v in ring.items() if k>f-2}; rows.append((best,p)); print(f'{f}:{best[0]:.1f}({best[1]})',end=' ')
    print(run,'mean %.2f'%np.mean([b[0] for b,_ in rows])); W=4; H=(len(rows)+W-1)//W; O=Image.new('RGB',(W*640,H*224))
    for i,(b,p) in enumerate(rows): O.paste(Image.fromarray(snap(p)),(i%W*640,i//W*224)); O.paste(Image.fromarray(b[2]),(i%W*640+320,i//W*224))
    O.save(out)
