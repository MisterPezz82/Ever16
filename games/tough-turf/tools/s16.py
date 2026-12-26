"""Reference model of the System 16B picture, used to check the conversion."""
import numpy as np
G=np.frombuffer(open('build/rgn_gfx1.bin','rb').read(),np.uint8) if __import__('os').path.exists('build/rgn_gfx1.bin') else None
def tiles(G):
    n=len(G)//3; p=[np.unpackbits(G[i*n:(i+1)*n]).reshape(-1,8,8) for i in range(3)]
    return (p[2]<<2)|(p[1]<<1)|p[0]           # colour index per pixel
def words(b): return np.frombuffer(b,'>u2').astype(np.int32)
def rgb(w):
    r=((w<<1)&0x1e)|((w>>12)&1); g=((w>>3)&0x1e)|((w>>13)&1); b=((w>>7)&0x1e)|((w>>14)&1)
    return np.stack([r,g,b],-1)
def layer(T,tileram,page,sx,sy,bank):
    """index picture (colour*8+pixel, or 0 colours where pixel is 0) and priority"""
    out=np.zeros((224,320),int); pr=np.zeros((224,320),int)
    ys=(np.arange(224)+sy)&511; xs=(np.arange(320)+((0xc0-sx)&0x3ff))&1023
    Y,X=np.meshgrid(ys,xs,indexing='ij')
    q=(Y>>8)*2+(X>>9); pg=(page>>(4*np.array(PG)[q]))&15
    w=tileram[pg*2048+((Y&255)>>3)*64+((X&511)>>3)]
    c=w&0x1fff; c=np.array(bank)[(c>>12)]*4096+(c&4095)
    pix=T[c%len(T),Y&7,X&7]; col=(w>>6)&0x7f
    return col*8+pix,pix,(w>>15)&1
PG=[0,1,2,3]
def frame(d,f,T,SP):
    rd=lambda n:open(f'{d}/f{f:05d}_{n}.bin','rb').read()
    t=words(rd('textram')); tr=words(rd('tileram')); pal=words(rd('paletteram')); sp=words(rd('sprites')); wr=rd('workram')
    bank=(wr[0x2daa],wr[0x2dab]); t0=t
    r=lambda o:t[o//2]
    fg,fp,fpr=layer(T,tr,r(0xe80),r(0xe98),r(0xe90),bank); bg,bp,bpr=layer(T,tr,r(0xe82),r(0xe9a),r(0xe92),bank)
    # text
    Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); w=t[(Y>>3)*64+(X>>3)]
    tp=T[(w&0x1ff)+bank[0]*4096,Y&7,X&7]; tc=((w>>9)&7)*8+tp; tpr=w>>15&1
    out=pal[0]*np.ones((224,320),int); pri=np.zeros((224,320),int)
    out=pal[bg]; pri=np.where(bpr==1,2,1)
    m=(fp!=0)&(fpr==0); out=np.where(m,pal[fg],out); pri=np.where(m,2,pri)   # mark values as MAME ORs them; larger wins here
    m=(fp!=0)&(fpr==1); out=np.where(m,pal[fg],out); pri=np.where(m,4,pri)
    m=(tp!=0)&(tpr==0); out=np.where(m,pal[tc],out); pri=np.where(m,4,pri)
    m=(tp!=0)&(tpr==1); out=np.where(m,pal[tc],out); pri=np.where(m,8,pri)
    img=np.full((224,320),-1); sprio=np.zeros((224,320),int)
    n=0
    for i in range(128):
        a=sp[i*8:i*8+8]
        if a[2]&0x8000: break
        draw(img,sprio,SP,a)
        n+=1
    vis=(img>=0)&((1<<sprio)>pri)
    c=img&15; colr=img>>4
    out=np.where(vis&(colr!=63),pal[1024+np.maximum(img,0)%1024],out)
    return out,dict(fg=fg,bg=bg,fp=fp,fpr=fpr,bpr=bpr,tp=tp,img=img,vis=vis,n=n,shadow=vis&(colr==63))
def spr_pixels(SP,bank,addr,pitch,flip,h,maxw=512):
    rows=[]
    for y in range(h):
        addr=(addr+pitch)&0xffff; a=addr; row=[]
        while len(row)<maxw:
            pass
            v=int(SP[bank*65536+a]); a=(a-1 if flip else a+1)&0xffff; q=[v>>12,v>>8&15,v>>4&15,v&15]
            if flip:q=q[::-1]
            row+=q
            if q[3]==15: break
        rows.append(row)
    return rows
def draw(img,pr,SP,a):
    bot,top=a[0]>>8,a[0]&255
    if a[2]&0x4000 or top>=bot: return
    p=a[2]&255; p=p-256 if p>127 else p; flip=a[2]>>8&1; bank=a[4]>>8&15; col=a[4]&63; pri=a[4]>>6&3
    if bank*65536>=len(SP): return
    x0=(a[1]&511)-0xb8
    for y,row in enumerate(spr_pixels(SP,bank,int(a[3]),p,flip,min(bot,224)-top)):
        for i,v in enumerate(row):
            if v and v!=15 and 0<=x0+i<320: img[top+y,x0+i]=col*16+v; pr[top+y,x0+i]=pri
