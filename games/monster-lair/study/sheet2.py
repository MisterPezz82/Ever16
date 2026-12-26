import sys; from PIL import Image
o,W=sys.argv[1],int(sys.argv[2]); L=[Image.open(p).convert('RGB') for p in sys.argv[3:]]; w,h=L[0].size
S=Image.new('RGB',(w*W,h*((len(L)+W-1)//W)))
for i,x in enumerate(L): S.paste(x,(i%W*w,i//W*h))
S.save(o)
