"""black.py run frame: cells that are black on the console and not on the arcade"""
import sys; sys.path[:0]=['tools','sim']
from compare import *
import collections
r,n=sys.argv[1],int(sys.argv[2]); f=f'build/play/{r}/d{n:05d}'
A,c=model(f+'.bin'); B=np.asarray(Image.open(f+'.png').convert('RGB').resize((320,224),0)); v=np.frombuffer(open(f'build/play/{r}/vram{n+1}.bin','rb').read(),'>u2').astype(int)
bg,bp,_,code=layer(c,1); fg,fp,_,fc=layer(c,0); t=c['t']; X=[(0xc0-int(t[(0xe98+2*l)//2]))&1023 for l in(0,1)]; Y=[int(t[(0xe90+2*l)//2])&255 for l in(0,1)]
print('scroll',X,Y,[hex(x) for x in v[0xf400//2:0xf400//2+4]]); seen=collections.Counter()
for y in range(4,224,8):
    for x in range(4,320,8):
        if B[y-2:y+3,x-2:x+3].sum()==0 and A[y,x].sum()>150 and (fp[y-2:y+3,x-2:x+3]==0).all():
            seen[int(code[y,x])]+=1
            if len(seen)>8 or seen[int(code[y,x])]>1: continue
            print(y,x,'arcade code',hex(code[y,x]),'pal',int(bg[y,x])>>3)
            for pl,b in(('A',0xe000),('B',0xc000)):
                l=pl=='B'; mx=((x+X[l])&511)>>3; my=((y+Y[l])&255)>>3; w=int(v[b//2+my*64+mx]); s=w&0x7ff; print('   ',pl,hex(w),' '.join('%04x'%q for q in v[s*16:s*16+8]))
print(len(seen),'codes',sum(seen.values()),'cells')
