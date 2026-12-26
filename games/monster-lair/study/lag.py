"""what the arcade shows at a frame: which frame's sprites, scroll registers and tiles? Against MAME's own snapshots"""
import sys; sys.path[:0]=['tools','study']; from recs import *; from PIL import Image; import collections,itertools,glob,re
E=collections.defaultdict(list)
for n in sys.argv[1:]:
    r=Rec(n); 
    for p in sorted(glob.glob(f'build/rec/{n}/s*.png')):
        f=int(re.findall(r's(\d+)',p)[-1]); 
        if f<900: continue
        im=np.array(Image.open(p).convert('RGB').resize((320,224),0)).astype(int); R={}
        if not r.to(f-3): break
        for k in range(-3,2):
            R[k]=r.get(); r.step()
        ks=[-3,-2,-1,0]; moving=any((R[-2]['t'][0xe90//2:0xea0//2]!=R[-1]['t'][0xe90//2:0xea0//2]).tolist()) 
        if not moving: continue
        for a,b in itertools.product(ks,ks):
            c=dict(R[0]); c['sp']=R[a]['sp']; t=R[0]['t'].copy(); t[0x740:0x750]=R[b]['t'][0x740:0x750]; c['t']=t; E[a,b].append(np.abs(picture(c).astype(int)-im).mean())
print(len(E[0,0])); 
for k,v in sorted(E.items(),key=lambda x:np.mean(x[1])): print('sprites %d scroll %d: %.2f'%(*k,np.mean(v)))
