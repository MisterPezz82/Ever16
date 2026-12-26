"""python study/wide.py out.png columns run@recording:frame ...: the arcade's picture without its black side bars beside the console's with SIDE BARS off"""
import sys; sys.path[:0]=['tools']; from cmpsheet import *
def wide(c):
    c=dict(c); t=c['t'].copy(); m=t[:28*64].reshape(28,64)[:,24:]; b=(m[:,[0,1,38,39]]&0x1ff)==0xd3; s=m[:,[0,1,38,39]]; s[b]=0; m[:,[0,1,38,39]]=s; c['t']=t; return picture(c)
if __name__=='__main__':
    out,W=sys.argv[1],int(sys.argv[2]); L=sys.argv[3:]; O=Image.new('RGB',(W*650,(len(L)+W-1)//W*228)); tot=[]
    for i,a in enumerate(L):
        run,n=a.split(':'); rec=run.split('@')[-1]; run=run.split('@')[0]; n=int(n); F={int(l.split()[0]):l.split() for l in open(f'build/play/{run}/frames.txt') if l[0].isdigit()}; f=int(F[n][2]); r=Rec(rec); rf=int(__import__('os').environ.get('RF_'+run,'0')); r.to(max(1,f+rf-6)); im=snap(f'build/play/{run}/s{n:05d}.png'); best=None
        for k in range(8):
            q=wide(r.get()); e=np.abs(soft(q)-soft(im)).mean()
            if best is None or e<best[0]: best=(e,q)
            if not r.step(): break
        tot.append(best[0]); O.paste(Image.fromarray(best[1].astype(np.uint8)),(i%W*650,i//W*228)); O.paste(Image.fromarray(im),(i%W*650+322,i//W*228))
    O.save(out); print(' '.join('%.1f'%t for t in tot))
