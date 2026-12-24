"""The arcade's memory as captured by study/cap.sh, and the picture it makes."""
import sys; sys.path.insert(0,'tools')
import numpy as np
from s16 import tiles,words,rgb
T=tiles(np.frombuffer(open('build/rgn_gfx1.bin','rb').read(),np.uint8)); SP=words(open('build/rgn_sprites.bin','rb').read()); REC=92164
class Cap:
    def __init__(s,n): s.m=np.memmap(f'build/cap/{n}.bin',np.uint8,'r'); s.n=len(s.m)//REC
    def __getitem__(s,i):
        b=bytes(s.m[i*REC:(i+1)*REC]); w=b[:16384]; W=lambda a:int.from_bytes(w[a-0xc000:a-0xbffe],'big')
        return dict(w=w,W=W,t=words(b[16384:20480]),tr=words(b[20480:86016]),pal=words(b[86016:90112]),sp=words(b[90112:92160]),bank=(int.from_bytes(b[92160:92162],'big')&7,int.from_bytes(b[92162:],'big')&7),mode=W(0xc466),area=W(0xc45c)*3+W(0xc45a))
def layer(c,l):
    r=lambda o:int(c['t'][(o+2*l)//2]); page,sx,sy=r(0xe80),r(0xe98),r(0xe90)
    ys=(np.arange(224)+sy)&511; xs=(np.arange(320)+((0xc0-sx)&0x3ff))&1023; Y,X=np.meshgrid(ys,xs,indexing='ij')
    if l==0:        # rows that stand elsewhere: bit 15 of the position asks for one a row, bit 15 of a row's own word for the other set of pages
        rw=c['t'][0x7c0:0x7dc].astype(int); page=np.full((224,1),page); Y,X=Y.copy(),X.copy()
        for k in range(28):
            z=slice(8*k,8*k+8)
            if rw[k]&0x8000: v,yy=int(c['t'][0xe9c//2]),int(c['t'][0xe94//2]); page[z]=int(c['t'][0xe84//2]); Y[z]=((np.arange(8*k,8*k+8)+yy)&511)[:,None]
            elif sx&0x8000: v=int(rw[k])
            else: continue
            X[z]=((np.arange(320)+((0xc0-v)&0x3ff))&1023)[None]
    q=(Y>>8)*2+(X>>9); pg=(page>>(4*q))&15; w=c['tr'][pg*2048+((Y&255)>>3)*64+((X&511)>>3)]
    code=w&0x1fff; code=np.array(c['bank'])[code>>12]*4096+(code&4095); return ((w>>6)&0x7f)*8,T[code%len(T),Y&7,X&7],(w>>15)&1,code
def sprites(sp):
    for i in range(128):
        a=sp[i*8:i*8+8]
        if a[2]&0x8000: return
        yield a
def draw(img,pr,a):
    bot,top=int(a[0])>>8,int(a[0])&255
    if a[2]&0x4000 or top>=bot: return 0
    p=int(a[2])&255; p=p-256 if p>127 else p; flip=(a[2]>>8)&1; bank=(a[4]>>8)&15; col=a[4]&63; pri=(a[4]>>6)&3; hz,vz=(a[5]>>5)&31,a[5]&31
    x0=(int(a[1])&511)-0xb8; ad=int(a[3]); acc=0; n=0
    for y in range(top,min(bot,224)):
        ad=(ad+p)&0xffff
        acc+=vz
        if acc&0x20: acc&=0x1f; ad=(ad+p)&0xffff
        q=ad; x=x0; xa=4*hz
        while x<330:
            if bank*65536+q>=len(SP): break
            v=int(SP[bank*65536+q]); q=(q-1 if flip else q+1)&0xffff; d=[v>>12,v>>8&15,v>>4&15,v&15]
            if flip: d=d[::-1]
            for k in d:
                xa=(xa&0x3f)+hz
                if xa<0x40:
                    if k and k!=15 and 0<=x<320: img[y,x]=col*16+k; pr[y,x]=pri
                    x+=1; n+=0
            if d[3]==15: break
    return 1
def frame(c):
    fg,fp,fpr,_=layer(c,0); bg,bp,bpr,_=layer(c,1); Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); w=c['t'][(Y>>3)*64+(X>>3)]
    tp=T[(w&0x1ff)+c['bank'][0]*4096,Y&7,X&7]; tc=((w>>9)&7)*8+tp; tpr=(w>>15)&1; out=(bg+bp); pri=np.where(bpr==1,2,1)
    for m,v,p in(((fp!=0)&(fpr==0),fg+fp,2),((fp!=0)&(fpr==1),fg+fp,4),((tp!=0)&(tpr==0),tc,4),((tp!=0)&(tpr==1),tc,8)): out=np.where(m,v,out); pri=np.where(m,p,pri)
    img=np.full((224,320),-1); sp=np.zeros((224,320),int)
    for a in sprites(c['sp']): draw(img,sp,a)
    vis=(img>=0)&((1<<sp)>pri); sh=vis&((img>>4)==63); idx=np.where(vis&~sh,1024+np.maximum(img,0),out)
    return idx,dict(fg=fg+fp,fp=fp,bg=bg+bp,tp=tp,tc=tc,vis=vis,img=img,sh=sh,fpr=fpr,bpr=bpr)
def picture(c): i,_=frame(c); return (rgb(c['pal'][i])*8.226).astype(np.uint8)
