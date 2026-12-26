"""vs.py REC every: recs.picture against MAME's own snapshots"""
import sys,os,glob; sys.path[:0]=['tools']; from recs import *; from PIL import Image
n=sys.argv[1]; e=int(sys.argv[2]) if len(sys.argv)>2 else 1; r=Rec(n); W=[]
for p in sorted(glob.glob(f'build/rec/{n}/s*.png'))[::e]:
    f=int(os.path.basename(p)[1:6]); 
    if not r.to(f): break
    m=np.asarray(Image.open(p).convert('RGB')).astype(int); q=picture(r.get(True)).astype(int); d=(abs(m-q).max(-1)>12); W.append((int(d.sum()),f)); 
    if d.sum()==max(W)[0]: Image.fromarray(np.concatenate([m,q,np.repeat(d[...,None]*255,3,2)],1).astype(np.uint8)).save('build/vs.png')
print(n,sorted(W)[::-1][:12],'same',sum(w==0 for w,_ in W),'of',len(W))
