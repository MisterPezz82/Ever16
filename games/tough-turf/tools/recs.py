"""Recordings of the arcade board's memories (study/rec.sh): Rec(name) steps through them, picture() draws what the board shows"""
import sys,numpy as np; sys.path.insert(0,'tools')
from arcview import T,SP,BK,spr_pixels
from s16 import rgb
class Rec:
    def __init__(s,name): s.b=open(f'build/rec/{name}/rec.bin','rb').read(); s.p=0; s.f=0; s.m=np.zeros((601,64),'>u2')
    def step(s):
        if s.p+2>len(s.b): return False
        n=int.from_bytes(s.b[s.p:s.p+2],'big')
        if s.p+2+130*n>len(s.b): return False
        a=np.frombuffer(s.b,np.uint8,130*n,s.p+2).reshape(n,130); s.rows=a[:,0].astype(int)*256+a[:,1]; s.m[s.rows]=a[:,2:].copy().view('>u2'); s.p+=2+130*n; s.f+=1; return True
    def to(s,f):
        while s.f<f:
            if not s.step(): return False
        return True
    def get(s,raw=False):
        """raw: with the black frame the arcade lays round its picture as text. The console does not draw it: the scenery behind goes to the edges"""
        v=s.m.astype(np.int32).ravel(); q=v[32768:34816-256]
        if not raw: q[(q==0x206)|(q==0x28c)|(q==0x29c)]=0
        return dict(tr=v[:32768],t=v[32768:34816],pal=v[34816:36864],sp=v[36864:37888],w=v[37888:38400],o=int(v[38400+0x24])&255)      # w: 200800-2009ff, 201000-2011ff; o: the outputs
Y0,X0=np.meshgrid(np.arange(224),np.arange(320),indexing='ij')
def layer(c,l):
    """with row scroll, and the other page and scroll a row may ask for (the last stage's back layer)"""
    t=c['t']; g=lambda k:tuple(int(t[(a+2*k)//2]) for a in(0xe80,0xe98,0xe90)); page,sx,sy=g(l); a2=g(l+2); row=t[(0xf80+0x40*l)//2:][:28]
    E=np.array([a2 if r&0x8000 else (page,r if sx&0x8000 else sx,sy) for r in map(int,row)])[Y0>>3]; page,sx,sy=E[...,0],E[...,1],E[...,2]
    Y=(Y0+sy)&511; X=(X0+((0xc0-sx)&0x3ff))&1023
    pg=(page>>(4*((Y>>8)*2+(X>>9))))&15; w=c['tr'][pg*2048+((Y&255)>>3)*64+((X&511)>>3)]; return ((w>>6)&0x7f)*8,T[(w&0x1fff)%len(T),Y&7,X&7],(w>>15)&1
def text(c): w=c['t'][(Y0>>3)*64+((X0+192)>>3)]; p=T[w&0x1ff,Y0&7,X0&7]; return ((w>>9)&7)*8,p,(w>>15)&1
def spritelist(c):
    for a in c['sp'].reshape(-1,8):
        if a[2]&0x8000: return
        bot,top=int(a[0])>>8,int(a[0])&255; b=int(a[4])>>8&15
        if a[2]&0x4000 or top>=bot or b not in BK: continue
        p=int(a[2])&255; p=p-256 if p>127 else p; yield top,bot,(int(a[1])&511)-0xb8,BK[b],int(a[3]),p,int(a[2])>>8&1,int(a[4])&63,int(a[4])>>6&3
_c={}
def art(b,ad,p,fl,h):
    k=(b,ad,p,fl,h)
    if k not in _c:
        r=spr_pixels(SP,b,ad,p,fl,h,256); w=max([len(x) for x in r]+[4]); m=np.zeros((h,w),np.uint8)
        for y,x in enumerate(r): m[y,:len(x)]=x
        m[m==15]=0; _c[k]=m
    return _c[k]
def frame(c):
    fc,fp,fpr=layer(c,0); bc,bp,bpr=layer(c,1); tc,tp,tpr=text(c); out=bc+bp; pri=np.where(bpr==1,2,1)
    for m,v,p in(((fp!=0)&(fpr==0),fc+fp,2),((fp!=0)&(fpr==1),fc+fp,4),((tp!=0)&(tpr==0),tc+tp,4),((tp!=0)&(tpr==1),tc+tp,8)): out=np.where(m,v,out); pri=np.where(m,p,pri)
    img=np.full((224,330+300),-1); sp=np.zeros((224,630),int)
    for top,bot,x,b,ad,p,fl,col,pr in spritelist(c):
        m=art(b,ad,p,fl,bot-top)[:224-top]; x+=200
        if x<0 or x+m.shape[1]>630: continue
        k=m>0; img[top:top+m.shape[0],x:x+m.shape[1]][k]=col*16+m[k].astype(int); sp[top:top+m.shape[0],x:x+m.shape[1]][k]=pr
    img=img[:,200:520]; sp=sp[:,200:520]; vis=(img>=0)&((1<<sp)>pri); sh=vis&(img>>4==63)
    return np.where(vis&~sh,1024+np.maximum(img,0),out),dict(fp=fp,fpr=fpr,bp=bp,bpr=bpr,tp=tp,tpr=tpr,fc=fc,bc=bc,tc=tc,img=img,vis=vis,sh=sh,sp=sp)
def picture(c):
    i,d=frame(c); r=rgb(c['pal'][i]).astype(int); r[d['sh']]//=2; return (r*8.226).astype(np.uint8)
