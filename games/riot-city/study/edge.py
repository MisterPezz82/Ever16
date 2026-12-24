"""What the arcade draws in the 16 dots it hides at each side: full 320 dot pictures, no mask"""
import sys; sys.path[:0]=['tools','study']
from fit2 import *
from PIL import Image
O='../RiotCity-0.1-lab/build/cap/%d/cap.bin'; rows=[]
def full(c):
    _,q=frame_of(c); e=np.where(q['fp']!=0,q['fg'],q['bg']); e=np.where(q['tp']!=0,q['tc'],e); e=np.where(q['vis'],1024+q['img'],e); return (rgb(c['pal'])[e]*255//31).clip(0,255).astype(np.uint8)
ims=[]
for s in range(18):
    C=Cap(O%s); on=[i for i in range(0,C.n) if C[i]['w'][0x2dac]&0x20 and C[i]['scene']==s]
    if not on: print('no captures',s); continue
    for i in (on[2],on[len(on)//2],on[-1]):
        c=C[i]; im=full(c); im[:3,16]=im[:3,303]=(255,0,0); W=c['w']; ims.append(im)
        print(s,i,'fg x',((0xc0-((W[0x2dc2]<<8)|W[0x2dc3]))&0x3ff),'bg x',((0xc0-((W[0x2dc6]<<8)|W[0x2dc7]))&0x3ff),end=' | ')
O=Image.new('RGB',(320*9,224*6))
for k,im in enumerate(ims): O.paste(Image.fromarray(im),(k%9*320,k//9*224))
O.save('build/edge.png')
