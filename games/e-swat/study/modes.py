import sys; sys.path[:0]=['tools']
from capture import *; import glob,os
from PIL import Image
for f in sorted(glob.glob('build/cap/*_m*.bin')):
    n=os.path.basename(f)[:-4]; C=Cap(n); seq=[]; pal=set()
    for i in range(C.n):
        c=C[i]; k=hex(c['mode'])
        if not seq or seq[-1][0]!=k: seq.append([k,0])
        seq[-1][1]+=1; pal.add(c['pal'].tobytes())
    print(n,C.n,seq,'palettes',len(pal))
P=sorted(glob.glob('build/cap/*_m*.png')); P=[p for p in P]; print(len(P)); P=P[::max(1,len(P)//63)]
W=Image.new('RGB',(9*240,8*172))
from PIL import ImageDraw
d=ImageDraw.Draw(W)
for i,p in enumerate(P[:72]): W.paste(Image.open(p).convert('RGB').resize((240,168)),(i%9*240,i//9*172)); d.text((i%9*240+4,i//9*172+2),os.path.basename(p)[:-4],fill=(255,255,0))
W.save('build/modes.png')
