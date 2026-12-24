import sys,glob
from PIL import Image
fs=sorted(glob.glob(sys.argv[1]+'/s*.png')); W=int(sys.argv[3]) if len(sys.argv)>3 else 4
im=Image.new('RGB',(320*W,224*((len(fs)+W-1)//W)))
for i,f in enumerate(fs):
    a=Image.open(f).convert('RGB'); a=a.resize((320,224)) if a.size!=(320,224) else a; im.paste(a,(i%W*320,i//W*224))
im.save(sys.argv[2]); print(len(fs),a.size)
