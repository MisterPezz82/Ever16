"""release.py out.png fit[:count] ...: for each scene (study/need.py NAMES), the console's pictures (build/play) beside MAME's (the recording), with the scene's name"""
import sys,os,re,glob; sys.path[:0]=['tools','study']; from cmpsheet import *; from need import NAMES; from PIL import ImageDraw
want=[(int(a.split(':')[0]),int((a+':2').split(':')[1])) for a in sys.argv[2:]]; C={}
RUNS={l.split()[0] for l in open('build/many.log') if l.strip()}       # only what the last tools/many.sh played: other folders are of older builds
for d in sorted(glob.glob('build/play/*/frames.txt')):
    n=os.path.basename(os.path.dirname(d))
    if n not in RUNS: continue
    if not os.path.exists(f'build/rec/{n}/rec.bin'): continue
    for l in open(d):
        w=l.split(); f=int(w[0].split()[0]); fit=int(re.search(r'fit (\d+)',l).group(1)); rec=int(re.search(r'rec (\d+)',l).group(1))
        if os.path.exists(f'build/play/{n}/s{f:05d}.png'): C.setdefault(fit,[]).append((n,f,rec))
rows=[]
for fit,k in want:
    L=C.get(fit,[]); by={}
    for x in L: by.setdefault(x[0],[]).append(x)
    names=sorted(by,key=lambda n:-len(by[n])); pick=[]; tries=0
    # candidates spread over the recordings that show the scene most
    cand=[by[n][int(len(by[n])*q)] for q in(.35,.6,.8,.15,.48,.92,.25,.7) for n in names[:3]]
    for n,f,rec in cand:
        if len(pick)>=k: break
        if any(p[0]==n and abs(p[1]-f)<120 for p in pick): continue
        r=Rec(n); 
        if not r.to(max(1,rec-5)): continue
        a=snap(f'build/play/{n}/s{f:05d}.png'); best=None; ok=True
        for i in range(7):
            c=r.get(); t=c['t'][:28*64].reshape(28,64)[:,24:]&0x1ff
            if np.isin(t,(0xea,0xd1,0xd3,0xd4)).any(): ok=False
            q=picture(c); e=np.abs(soft(q)-soft(a)).mean()
            if best is None or e<best[0]: best=(e,q)
            if not r.step(): break
        if ok and a.std()>12 and best[0]<16: pick.append((n,f,a,best))
    print(NAMES[fit],[(p[0],p[1],round(p[3][0],1)) for p in pick]); rows+=[(NAMES[fit],p) for p in pick]
W=2; H=236; O=Image.new('RGB',(W*648,(len(rows)+W-1)//W*H+14),(24,24,24)); D=ImageDraw.Draw(O); D.text((4,1),'left: arcade (MAME)   right: Mega Drive (simulation)',fill=(255,255,255))
for i,(nm,p) in enumerate(rows):
    x,y=i%W*648,14+i//W*H; D.text((x+4,y),nm,fill=(255,220,120)); O.paste(Image.fromarray(p[3][1]),(x,y+11)); O.paste(Image.fromarray(p[2]),(x+322,y+11))
O.save(sys.argv[1])
