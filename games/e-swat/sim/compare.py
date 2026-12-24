"""compare.py [-v] runs...: every dumped frame drawn as the arcade would, against the console's picture of it"""
import sys,glob,pickle,os; sys.path[:0]=['tools','sim']
import numpy as np
from PIL import Image
from capture import words,rgb,T,layer,REC
from gfx import graphic
from fit import lab_lin,lin,SCALE
SY={l.split()[2]:int(l.split()[0],16)&0xffff for l in open('build/syms.txt') if len(l.split())==3}
R=list(pickle.load(open('build/cut.pkl','rb'))); cache={}
def gr(g):
    if g not in cache: cache[g]=graphic(R[g//16-1])
    return cache[g]
def model(f):
    b=open(f,'rb').read(); pal=words(b[:4096]); tr=words(b[4096:4096+65536]); t=words(b[69632:73728]).copy(); bank=(b[73729]&7,b[73731]&7); w=b[73732:]; W=lambda a:int.from_bytes(w[a:a+2],'big')
    # the picture uses the game's own scroll values, which the arcade copies a moment later
    for a,q in((0xe80,0xcd08),(0xe82,0xcd0a),(0xe90,0xcd04),(0xe92,0xcd06),(0xe98,0xcd00),(0xe9a,0xcd02),(0xe9c,0xcd30),(0xe94,0xcd32)): t[a//2]=W(q)
    if W(0xc466)==0x1c: t[0xfb4//2]=W(0xcd3a)
    c=dict(t=t,tr=tr,bank=bank,pal=pal,W=W,mode=W(0xc466),area=W(0xc45c)*3+W(0xc45a))
    fg,fp,fpr,_=layer(c,0); bg,bp,bpr,_=layer(c,1); Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); q=t[(Y>>3)*64+(X>>3)]
    tp=T[(q&0x1ff)+bank[0]*4096,Y&7,X&7]; tc=((q>>9)&7)*8+tp; tpr=(q>>15)&1; out=bg+bp; pri=np.where(bpr==1,2,1)
    for m,v,p in(((fp!=0)&(fpr==0),fg+fp,2),((fp!=0)&(fpr==1),fg+fp,4),((tp!=0)&(tpr==0),tc,4),((tp!=0)&(tpr==1),tc,8)): out=np.where(m,v,out); pri=np.where(m,p,pri)
    img=np.full((224,320),-1); sp=np.zeros((224,320),int); n=W(SY['nobs']); a=SY['obs']
    for i in range(n):
        o=w[a+18*i:a+18*i+18]; s=lambda k:int.from_bytes(o[k:k+2],'big',signed=True); g=s(2)
        if g%16 or not 0<g<=16*len(R): continue
        # fallbacks overwrite g,x,y: they are pictures of the frame before and count as such
        m=gr(g); fl=o[13]; m=m[:,::-1] if fl&2 else m; m=m[::-1] if fl&1 else m; x,y=s(4),s(6); h,ww=m.shape
        x0,y0=max(x,0),max(y,0); x1,y1=min(x+ww,320),min(y+h,224)
        if x1<=x0 or y1<=y0: continue
        z=m[y0-y:y1-y,x0-x:x1-x]; k=z>0; img[y0:y1,x0:x1][k]=o[12]*16+z[k].astype(int); sp[y0:y1,x0:x1][k]=o[14]
    vis=(img>=0)&((1<<sp)>pri); idx=np.where(vis,1024+np.maximum(img,0),out); return (rgb(pal[idx])*8.226).clip(0,255).astype(np.uint8),c
def lab(i):
    l=lin(i.astype(float)/255); k=(l[:-1,:-1]+l[1:,:-1]+l[:-1,1:]+l[1:,1:])/4; return lab_lin(k)*SCALE       # neighbours blend
if __name__=='__main__':
    v='-v' in sys.argv
    for run in [a for a in sys.argv[1:] if a[0]!='-']:
        rows=[]
        for f in sorted(glob.glob(f'build/play/{run}/d*.bin')):
            p=f[:-3]+'png'
            if not os.path.exists(p): continue
            A,c=model(f); B=np.asarray(Image.open(p).convert('RGB').resize((320,224),0))
            if B.max()==0: rows.append((0,0,f,0)); continue
            d=np.sqrt(((lab(A)-lab(B))**2).sum(-1))[:216,:312]; bl=d.reshape(27,8,39,8).mean((1,3)); rows.append((float(d.mean()),int((bl>0.16).sum()),f,c['mode']))
            if v: Image.fromarray(np.concatenate([A,B,np.repeat((np.pad(d,((0,8),(0,8)))*500).clip(0,255).astype(np.uint8)[...,None],3,2)],1)).save(p[:-4]+'_cmp.png')
        if rows: print(run,len(rows),'pictures, mean %.3f'%np.mean([r[0] for r in rows]),'cells far off: total',sum(r[1] for r in rows),'worst',[(r[1],os.path.basename(r[2])[1:6],r[3]) for r in sorted(rows,key=lambda r:-r[1])[:5]])
