"""Arcade beside console, labelled: sheet.py out.png run:recording:frame:Label ...   (frame of the replay; the arcade's picture is the nearest of the last six)"""
import sys; sys.path[:0]=['tools']
from cmpsheet import *; from PIL import ImageDraw,ImageFont
Z=2; F=ImageFont.truetype('arialbd.ttf',30); f2=ImageFont.truetype('arial.ttf',24); PW=2*320*Z+12; PH=224*Z+48; COL=2
def pair(run,rec,n):
    fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt')}; a=snap(f'build/play/{run}/s{n:05d}.png'); f=fr[n]; r=Rec(rec); r.to(max(1,f-5)); b=None
    while r.f<=f+1:
        q=picture(r.get()); e=np.abs(soft(q)-soft(a)).mean()
        if b is None or e<b[0]: b=(e,r.f-f,q)
        if not r.step(): break
    print(run,n,'%.2f'%b[0],b[1]); return b[2],a
if __name__=='__main__':
    J=[x.split(':') for x in sys.argv[2:]]; R=(len(J)+COL-1)//COL; O=Image.new('RGB',(COL*PW+(COL-1)*40+40,R*(PH+14)+70),(24,24,28)); d=ImageDraw.Draw(O)
    for c in range(COL):
        x=20+c*(PW+40); d.text((x,16),'ARCADE (MAME), with its black side bars',font=F,fill=(255,210,90)); d.text((x+320*Z+12,16),'MEGA DRIVE CORE (simulation)',font=F,fill=(120,210,255))
    for i,(run,rec,n,lab) in enumerate(J):
        a,b=pair(run,rec,int(n)); x=20+i%COL*(PW+40); y=66+i//COL*(PH+14); d.text((x,y),lab,font=f2,fill=(235,235,235)); up=lambda p:Image.fromarray(p.astype(np.uint8)).resize((320*Z,224*Z),0); O.paste(up(a),(x,y+32)); O.paste(up(b),(x+320*Z+12,y+32))
    O.save(sys.argv[1])
