"""cosheet.py CO out.png FROM TO STEP: a sheet of the pictures of a whole-system run"""
import sys,os; from PIL import Image
co,out,a,b,st=sys.argv[1],sys.argv[2],*map(int,sys.argv[3:6]); F=[f for f in range(a,b+1,st) if os.path.exists(f'build/cosim/{co}/s{f:05d}.png')]; W=6
o=Image.new('RGB',(W*320,(len(F)+W-1)//W*224))
for i,f in enumerate(F): o.paste(Image.open(f'build/cosim/{co}/s{f:05d}.png').convert('RGB').resize((320,224),0),(i%W*320,i//W*224))
o.save(out); print(F)
