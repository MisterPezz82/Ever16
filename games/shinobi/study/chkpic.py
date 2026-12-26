"""chkpic.py rec ...: MAME's snapshots against what tools/recs.py draws from the recording at the same moment: dots that differ"""
import sys,glob,re; sys.path[:0]=['tools']; from recs import *; from PIL import Image
out=[]
for n in sys.argv[1:]:
    r=Rec(n); ring=[]
    for p in sorted(glob.glob(f'build/rec/{n}/s*.png')):
        f=int(re.findall(r's(\d+)\.png',p)[0]); im=np.array(Image.open(p).convert('RGB')).astype(int); ring=[]
        while r.f<f+1 and r.step():
            if r.f>=f-3: ring.append((r.f,r.get()))
        e=[((np.abs(picture(c).astype(int)-im).max(-1)>40).sum(),k-f) for k,c in ring]; print(n,f,min(e),end=' | '); out.append((min(e),n,f))
    print()
print('worst',sorted(out)[-8:])
