"""before.py: release/pictures/Start of stage 1.png: arcade, 0.1 and 0.2 at the same moments of recording cont, and the other ends"""
import sys; sys.path[:0]=['study']; from sheet import *
import glob
# (recording, frame, label, 0.1's and 0.2's replay)
J=[('cont',900,'The lorry comes'),('cont',980,'The lorry comes'),('cont',1100,'It stands'),('cont',1240,'The fighters get out'),('cont',1256,'The picture moves on'),('s7',15700,'Stage 1, last room'),('s2_6',14400,'Stage 3, right end'),('s3',9700,'Stage 4, right end')]
def ours(d,f):
    fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{d}/frames.txt') if len(l.split())>2}
    n=min((int(os.path.basename(p)[1:6]) for p in glob.glob(f'build/play/{d}/s*.png')),key=lambda n:abs(fr.get(n,0)-f)); return snap(f'build/play/{d}/s{n:05d}.png'),fr[n]
import os
W=320*Z+12; H=224*Z+40; O=Image.new('RGB',(3*W+28,len(J)*H+66),(24,24,28)); d=ImageDraw.Draw(O)
for i,(t,c) in enumerate((('ARCADE (MAME)',(255,210,90)),('0.1 (simulation)',(255,130,110)),('0.2 (simulation)',(120,210,255)))): d.text((20+i*W,16),t,font=F,fill=c)
for j,(rec,f,lab) in enumerate(J):
    b,g=ours(rec,f); a,_=ours('old_'+rec,g); r=Rec(rec); best=None; r.to(g-5)
    while r.f<=g+1:
        q=picture(r.get(raw=True)); e=np.abs(soft(q)-soft(b)).mean()
        if best is None or e<best[0]: best=(e,q)
        r.step()
    y=60+j*H; d.text((20,y),lab,font=f2,fill=(235,235,235))
    for i,p in enumerate((best[1],a,b)): O.paste(Image.fromarray(p.astype(np.uint8)).resize((320*Z,224*Z),0),(20+i*W,y+30))
O.save('release/pictures/Start of stage 1, before and after.png'); print(O.size)
