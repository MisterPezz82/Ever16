"""arcview.py dump.bin ... out.png: what the arcade board would show for the video memory of a simulated run (sim/arc.sh), or of MAME (study/cap.lua)"""
import sys,numpy as np
from PIL import Image
sys.path.insert(0,'tools')
from s16 import tiles,layer,words,rgb,spr_pixels
G=np.frombuffer(open('build/rgn_gfx1.bin','rb').read(),np.uint8); T=tiles(G)
SP=np.frombuffer(open('build/rgn_sprites.bin','rb').read(),'>u2').astype(int); BK={i:i%max(1,len(SP)>>16) for i in range(16)}        # which 64K words each of the sprite list's 16 banks is: CHECK this for each game against MAME's picture
def picture(tr,t,pal,sp):
    r=lambda o:int(t[o//2]); bank=(0,1)
    fg,fp,fpr=layer(T,tr,r(0xe80),r(0xe98),r(0xe90),bank); bg,bp,bpr=layer(T,tr,r(0xe82),r(0xe9a),r(0xe92),bank)
    Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); w=t[(Y>>3)*64+(X>>3)]
    tp=T[(w&0x1ff),Y&7,X&7]; tc=((w>>9)&7)*8+tp; tpr=w>>15&1
    out=bg.copy(); pri=np.where(bpr==1,2,1)
    for m,v,p in(((fp!=0)&(fpr==0),fg,2),((fp!=0)&(fpr==1),fg,4),((tp!=0)&(tpr==0),tc,4),((tp!=0)&(tpr==1),tc,8)): out=np.where(m,v,out); pri=np.where(m,p,pri)
    img=np.full((224,320),-1); sp_=np.zeros((224,320),int)
    for a in sp.reshape(-1,8):
        if a[2]&0x8000: break
        bot,top=a[0]>>8,a[0]&255; b=a[4]>>8&15
        if a[2]&0x4000 or top>=bot or b not in BK: continue
        p=a[2]&255; p=p-256 if p>127 else p; x0=(a[1]&511)-0xb8
        for y,row in enumerate(spr_pixels(SP,BK[b],int(a[3]),int(p),int(a[2])>>8&1,min(bot,224)-top)):
            for i,v in enumerate(row):
                if v and v!=15 and 0<=x0+i<320: img[top+y,x0+i]=(a[4]&63)*16+v; sp_[top+y,x0+i]=a[4]>>6&3
    vis=(img>=0)&((1<<sp_)>pri); out=np.where(vis&(img>>4!=63),1024+np.maximum(img,0),out)
    c=rgb(pal[out]).astype(int); c[vis&(img>>4==63)]//=2
    return (c*255//31).astype(np.uint8)
def load(p):
    b=open(p,'rb').read(); vm=np.frombuffer(b[:1<<20],'<u2').astype(int); return vm[0x50000:0x58000],vm[0x58000:0x58800],vm[0x30000:0x30800],np.frombuffer(b[1<<20:(1<<20)+2048],'<u2').astype(int)
if __name__=='__main__':
    P=[picture(*load(p)) for p in sys.argv[1:-1]]; n=len(P); S=Image.new('RGB',(320*min(n,4),224*((n+3)//4)))
    for i,x in enumerate(P): S.paste(Image.fromarray(x),(i%4*320,i//4*224))
    S.save(sys.argv[-1])
