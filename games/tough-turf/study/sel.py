"""which frames of a recording show the character select screen"""
import sys; sys.path[:0]=['tools','study']; from recs import *
from PIL import Image
for n in sys.argv[1:]:
    r=Rec(n); fr=[]
    while r.f<9000 and r.step():
        if r.f<200: continue
        t=(r.m[512:544].ravel()&0x1ff)
        s=bytes(int(x) if x<256 else 32 for x in t)
        if b'SELECT PLAYER' in s or b'SELECT  PLAYER' in s or b'CHARACTER' in s: fr.append(r.f)
    print(n,len(fr),fr[:1],fr[-1:])
    if fr:
        r=Rec(n); pick=[fr[0]+k for k in(1,4,10,20,40,80,120,200) if fr[0]+k<=fr[-1]]; o=Image.new('RGB',(4*320,2*224))
        for i,f in enumerate(pick):
            r.to(f); c=r.get(); o.paste(Image.fromarray(picture(c)),(i%4*320,i//4*224))
            if i==len(pick)-1:
                for s in spritelist(c): print(s)
        o.save(f'build/sel_{n}.png')
