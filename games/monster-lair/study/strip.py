"""python study/strip.py run from to step out.png: small pictures of a whole-system run (~/s16-monster-lair/<run>), copied to build/out/<run> first"""
import sys; from PIL import Image,ImageDraw
r,a,b,s,o=sys.argv[1],*map(int,sys.argv[2:5]),sys.argv[5]; N=list(range(a,b+1,s)); O=Image.new('RGB',(6*324,(len(N)+5)//6*240)); d=ImageDraw.Draw(O)
for i,n in enumerate(N): O.paste(Image.open(f'build/out/{r}/s{n:05d}.png').convert('RGB').resize((320,224),0),(i%6*324,i//6*240+14)); d.text((i%6*324,i//6*240+1),str(n),fill=(255,255,0))
O.save(o)
