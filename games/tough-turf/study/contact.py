"""contact.py out.png picture ...: many pictures on one sheet, small. N=columns"""
import sys,os; from PIL import Image,ImageDraw
P=sys.argv[2:]; N=int(os.environ.get('N','6')); z=float(os.environ.get('Z','1')); w,h=int(320*z),int(224*z); O=Image.new('RGB',(N*w,(len(P)+N-1)//N*(h+10))); d=ImageDraw.Draw(O)
for i,p in enumerate(P): O.paste(Image.open(p).convert('RGB').resize((w,h)),(i%N*w,i//N*(h+10)+10)); d.text((i%N*w+2,i//N*(h+10)),os.path.basename(p)[:-4],fill=(255,255,0))
O.save(sys.argv[1])
