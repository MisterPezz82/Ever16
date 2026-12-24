"""3.2 and 4.1 with the car parked: do the layers scroll together, and are the front layer's cells at the bottom solid?"""
import sys,glob; sys.path[:0]=['tools','sim']
import numpy as np
from capture import words,layer
seen={}
for f in sorted(glob.glob('build/play/L7/d*.bin')+glob.glob('build/play/L6/d*.bin')+glob.glob('build/play/L9/d*.bin')+glob.glob('build/play/L8/d*.bin')+glob.glob('build/play/A7/d*.bin')+glob.glob('build/play/m24_9/d*.bin')):
    b=open(f,'rb').read(); w=b[73732:]; W=lambda a:int.from_bytes(w[a:a+2],'big'); a=W(0xc45c)*3+W(0xc45a); cam=W(0xcd0c)
    if a not in(7,9) or not 470<=cam<=712 or W(0xc466) not in(0x20,0x2c) or (a,cam//8) in seen: continue
    seen[a,cam//8]=1; tr=words(b[4096:69632]); t=words(b[69632:73728]).copy()
    for p,q in((0xe80,0xcd08),(0xe82,0xcd0a),(0xe90,0xcd04),(0xe92,0xcd06),(0xe98,0xcd00),(0xe9a,0xcd02),(0xe9c,0xcd30),(0xe94,0xcd32)): t[p//2]=W(q)
    c=dict(t=t,tr=tr,bank=(b[73729]&7,b[73731]&7),W=W); _,p,h,_=layer(c,0)
    x=(0xc0-W(0xcd00))&0x3ff; s=(x&7); z=p[200:224]; z=np.pad(z,((0,0),(s,8)))[:, :((320+s)//8)*8]; cells=(z.reshape(3,8,-1,8)!=0).sum((1,3)); 
    print(a,cam,'scroll',W(0xcd00),W(0xcd02),'same step' if (W(0xcd00)-W(0xcd02))%8==0 else 'DIFFERENT','solid cells',(cells==64).sum(),'part',((cells>0)&(cells<64)).sum(),'columns',np.nonzero(cells.any(0))[0].tolist()[:14],'per row part',[int(((r>0)&(r<64)).sum()) for r in cells])
