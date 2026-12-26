"""our model of the board's picture against MAME's snapshots taken with a recording, the frame before to after"""
import sys,glob,re; sys.path[:0]=['tools']; from recs import *; from PIL import Image
for n in sys.argv[1:]:
    r=Rec(n); ring={}
    for p in sorted(glob.glob(f'build/rec/{n}/s*.png')):
        f=int(re.findall(r's(\d+)',p)[-1]); b=np.array(Image.open(p).convert('RGB')).astype(int); best=None
        while r.f<f+1 and r.step():
            if r.f>=f-3: ring[r.f]=r.get()
        for k in range(f-3,f+2):
            if k not in ring: continue
            q=picture(ring[k]).astype(int); e=np.abs(q-b).max(-1); z=((e>12).sum(),k-f)
            if best is None or z<best[0]: best=(z,q)
        ring={}
        print(n,f,best[0],end=' | ')
        if best[0][0]>200: Image.fromarray(np.hstack([b,best[1]]).astype(np.uint8)).save(f'build/out/cmp_{n}_{f}.png')
    print()
