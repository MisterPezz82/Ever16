"""snaps.py out.png file...: pictures side by side, half size with more than 12"""
import sys; from PIL import Image
F=sys.argv[2:]; n=len(F); W=6 if n>12 else 4; z=1
O=Image.new('RGB',(W*324,(n+W-1)//W*228))
for i,f in enumerate(F): O.paste(Image.open(f).convert('RGB').resize((320,224)),(i%W*324,i//W*228))
O.save(sys.argv[1])
