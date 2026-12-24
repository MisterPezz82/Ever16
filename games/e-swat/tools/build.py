"""Make the console game file from the owner's own ROM set. Layout (offsets in the file):
 000000 patched game program and its data   050000 console code   060000 tables   180000 arcade tiles, 4 bits a dot, 6 banks   240000 sprite tiles   380000 sound"""
import sys; sys.path.insert(0,'tools')
import struct,pickle,re
import numpy as np
from gfx import records,title,LO
from cut import tilesof
from s16 import tiles
P=open('build/prog.bin','rb').read(); L=lambda a:int.from_bytes(P[a:a+4],'big'); W=lambda a:int.from_bytes(P[a:a+2],'big')
NAME=b'E-SWAT MD PRO0.3'; assert len(NAME)==16
def pack(t):            # n x 8 x 8 colour numbers -> console tile bytes
    t=np.asarray(t,np.uint8); return ((t[...,0::2]<<4)|t[...,1::2]).tobytes()
def moved(v):
    """where a piece of arcade hardware is in the cartridge"""
    if v in(0x123406,0x123407): return 0x200000|(v&7)
    if 0x3e0000<=v<0x3e0008: return 0x230000|(v&7)
    if v in(0x3e2001,0x3e2003): return 0x220000|(v&3)
    if 0x400000<=v<0x410000: return 0x2a0000|(v&0xffff)
    if 0x410000<=v<0x411000: return 0x2b0000|(v&0xfff)
    if 0x840000<=v<0x841000: return 0x260000|(v&0xfff)
    if 0xc40000<=v<0xc44000: return 0x280000|(v&0x3fff)
def patched():
    p=bytearray(P); C,_=pickle.load(open('build/trace.pkl','rb')); n=0
    def put(a,room,new):        # room: how many bytes of the arcade program may be replaced here
        new=bytes.fromhex(new) if isinstance(new,str) else new
        assert len(new)<=room,hex(a); p[a:a+len(new)]=new
    for s in(0,1):
        for a,(size,t,w) in C[s].items():
            for i in range(2,size-3,2):
                v=L(a+i); m=moved(v)
                if m is not None and('0x%x'%v in t.lower() or '#%d'%v in t): p[a+i:a+i+4]=m.to_bytes(4,'big'); n+=1
    data=[0x6864,0x687c,0x688e,0x6896,0x68ae,0x68c0,0x27dce,0x27e0a,0x3efa0,0x3efa8,0x3efb0,0x3efb8,0x3f100,0x3fc1c]+[a for a in range(0x40500,0x40958,2) if 0x840000<=L(a)<0x841000]+list(range(0x40ae8,0x40b0c,4))
    for a in data: p[a:a+4]=moved(L(a)).to_bytes(4,'big')
    print('hardware addresses moved',n,'in code',len(data),'in data')
    k=0
    for a in sorted({a for s in(0,1) for a,(size,t,w) in C[s].items() if t.split()[0]=='tas'}):      # the console's memory does not take what TAS writes
        o=W(a); assert o&0xffc0==0x4ac0 and o&63 in(0x10,0x28,0x2d,0x2e,0x38),hex(o); p[a:a+2]=(0xa000|o&63).to_bytes(2,'big'); k+=1
    print('TAS replaced',k); assert k==43
    J=lambda k:b'\x4e\xf9'+struct.pack('>I',0x50000+6*k)
    p[0:8]=struct.pack('>II',0xffffc000,0x50000); p[0x28:0x2c]=struct.pack('>I',0x50000+6*9); p[0x70:0x74]=struct.pack('>I',0x50000+6*7); p[0x78:0x7c]=struct.pack('>I',0x50006)
    put(0x4a2,4,'6022')                                    # the check of the custom chip that compares
    put(0x654,4,'60024e71'); put(0x658,6,J(5))
    put(0x76c,6,J(2)); put(0x77c,6,J(3)); put(0x98a,2,'4e75')
    for a in(0xbce6,0xbe22): put(a,8,b'\x4e\xb9'+struct.pack('>I',0x50000+60)+b'\x4e\x71')      # none left: leave it, as the arcade meant to
    put(0xa6b2,6,J(6)); put(0xa6ce,6,J(4)); put(0x234e8,6,J(8))
    put(0x40b29,9,b'C OPTIONS')                    # on the title screen and between games
    return p
if __name__=='__main__':
    R=pickle.load(open('build/cut.pkl','rb')); T=tiles(np.frombuffer(open('build/rgn_gfx1.bin','rb').read(),np.uint8)); assert len({t.tobytes() for t in T[6*4096:]})<3; T=T[:6*4096]
    img=bytearray(b'\xff'*0x3d0000); img[:0x4e000]=patched()[:0x4e000]
    BASE=0x60000; out=bytearray(64)
    def add(b,al=2):
        out.extend(bytes(-len(out)%al)); a=BASE+len(out); out.extend(b); return a
    # graphics: record 0 stands for none
    keys=list(R); n=len(keys)+1; GFX=add(bytes(16*n),16); G={k:16*(i+1) for i,k in enumerate(keys)}; art=bytearray(); gt=bytearray(16); size=lambda w,h:((w-1)<<2|(h-1))<<8
    for k in keys:
        m,c=R[k]; t=pack(tilesof(m,c)) if c else b''; hh,ww=k[2],k[1]*2
        if (len(art)&0x1ffff)+len(t)>0x20000: art+=bytes(-len(art)&0x1ffff)
        o=0x240000+len(art); art+=t; pt=b''
        for f in range(4):      # one ready list for each way it can be turned: 1 upside down, 2 left-right
            q=0
            for x,y,w,h in c: pt+=struct.pack('>hHHh',(hh-y-h*8 if f&1 else y)+128,size(w,h),q,(ww-x-w*8 if f&2 else x)+128); q+=w*h
        gt+=struct.pack('>HHHHIHH',ww,hh,len(t)//32,len(c),add(pt),o>>17,(o&0x1ffff)>>1)
    assert len(gt)==16*n and n<=1600; out[GFX-BASE:GFX-BASE+len(gt)]=gt; assert 0x240000+len(art)<=0x380000
    rec=np.zeros((0x48500-LO)//2,'>u2')
    for a,k in records().items(): rec[(a-LO)//2]=G[k]
    REC=add(rec.tobytes()); BL=add(np.bitwise_or.reduce(np.bitwise_or.reduce(1<<T.astype(np.uint16),1),1).astype(np.uint8).tobytes()); assert T.max()<8
    tt=b''
    for l in title():
        g=[G[k] for k in l]; assert g==list(range(g[0],g[0]+16*len(g),16)) and len(g)==14,g; tt+=struct.pack('>IHH',l[0][0],g[0],0)
    TI=add(tt,4)
    # colours
    F=pickle.load(open('build/fit.pkl','rb')); N=len(F)//2; shared={}; ft=b''
    def once(b):
        if b not in shared: shared[b]=add(b)
        return shared[b]
    for i,o in enumerate(F):
        cr=[]
        for l in range(4): cr+=[0]+list(o['cols'][l])
        lut=np.array(o['lut'],np.uint8).copy(); s=lut[1024:].reshape(64,16); s[:,0]=0; s[:,15]=0; lut[0]=0
        lv=[(0,0)]+[(e,63-k|(0x8000 if e in o['late'] else 0x4000 if e in o['early'] else 0)) for k,v in enumerate(o['live']) for e in v]
        m=np.array(o['map'],np.uint8).reshape(-1)
        if i>=N: assert (m&15==m>>4).all(); m=((m[0::2]&15)<<4)|(m[1::2]&15)
        ft+=struct.pack('>6I',once(struct.pack('>64H',*cr)),once(bytes(int(v) for v in o['line'])),once(lut.tobytes()),once(m.tobytes()),once(b''.join(struct.pack('>HH',*x) for x in lv)+b'\xff\xff'),once(np.asarray(o['ref'],'>u2').tobytes()))
    FI=add(ft,4)
    from fit import arclab,_ml,MDW,SCALE
    al=(arclab(np.arange(4096))+arclab(np.arange(4096)|0x7000))/2; CT=add(MDW[((al[:,None]-(_ml*SCALE)[None])**2).sum(-1).argmin(1)].astype('>u2').tobytes())
    out[:28]=struct.pack('>7I',GFX,REC,BL,FI,CT,TI,N); assert len(out)<=0x120000
    img[BASE:BASE+len(out)]=out; img[0x180000:0x240000]=pack(T); img[0x240000:0x240000+len(art)]=art
    img[0x380000:0x3d0000]=open('build/rgn_soundcpu.bin','rb').read()[:0x50000]
    h=open('build/host.bin','rb').read(); assert len(h)<0xffe0; img[0x50000:0x50000+len(h)]=h
    img[0x5fff0:0x60000]=NAME; t=np.frombuffer(bytes(img[0x380000:0x3d0000]),'>u2').sum()&0xffff; img[0x5ffee:0x5fff0]=int(t).to_bytes(2,'big')      # the launcher checks both
    open('build/game.bin','wb').write(img); print('tables %d K, sprites %d K, fits %d, console code %d'%(len(out)//1024,len(art)//1024,N,len(h)))
