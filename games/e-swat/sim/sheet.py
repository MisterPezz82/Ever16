"""sheet.py out.png cols files...: pictures side by side"""
import sys
from PIL import Image
o,c,f=sys.argv[1],int(sys.argv[2]),sys.argv[3:]; w=Image.new('RGB',(c*320,-(-len(f)//c)*224))
for i,x in enumerate(f): w.paste(Image.open(x).convert('RGB').resize((320,224)),((i%c)*320,(i//c)*224))
w.save(o)
