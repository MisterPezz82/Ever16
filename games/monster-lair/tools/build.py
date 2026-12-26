"""Make the console game file from the owner's own ROM set. Layout (offsets in the file):
 000000 console program   010000 tables   180000 arcade tiles, 4 bits a dot   240000 sprite tiles   300000 arcade program, for the FPGA's 68000   380000 sound"""
import sys; sys.path.insert(0,'tools')
import struct,pickle
import numpy as np
from cut import tilesof
from arcview import T
NAME=b'SYSTEM16 PRO 001'; assert len(NAME)==16
def pack(t):            # n x 8 x 8 colour numbers -> console tile bytes
    t=np.asarray(t,np.uint8); return ((t[...,0::2]<<4)|t[...,1::2]).tobytes()
if __name__=='__main__':
    R=pickle.load(open('build/cut.pkl','rb')); T=T[:8192]; assert T.max()<8
    img=bytearray(b'\xff'*0x3d0000); BASE=0x10000; out=bytearray(64)
    def add(b,al=2):
        out.extend(bytes(-len(out)%al)); a=BASE+len(out); out.extend(b); return a
    # graphics: record 0 stands for none
    keys=list(R); n=len(keys)+1; GFX=add(bytes(16*n),16); art=bytearray(); gt=bytearray(16); size=lambda w,h:((w-1)<<2|(h-1))<<8
    for k in keys:
        m,c=R[k]; t=pack(tilesof(m,c)) if c else b''; hh,ww=k[2],k[1]*4
        if (len(art)&0x1ffff)+len(t)>0x20000: art+=bytes(-len(art)&0x1ffff)
        o=0x240000+len(art); art+=t; pt=b''
        for f in range(4):      # one ready list for each way it can be turned: 1 upside down, 2 left-right
            q=0
            for x,y,w,h in c: pt+=struct.pack('>hHHh',(hh-y-h*8 if f&1 else y)+128,size(w,h),q,(ww-x-w*8 if f&2 else x)+128); q+=w*h
        gt+=struct.pack('>HHHHIHH',ww,hh,len(t)//32,len(c),add(pt),o>>17,(o&0x1ffff)>>1)
    assert len(gt)==16*n and n<=810; out[GFX-BASE:GFX-BASE+len(gt)]=gt; assert 0x240000+len(art)<=0x300000
    # which picture, and which of its rows, begins at a word of the sprite memory
    st={}
    for i,(a,p,h) in enumerate(keys):
        for y in range(h): st.setdefault((a>>16)<<16|(a+y*p)&0xffff,[]).append((p,h,y,16*(i+1)))
    look=np.zeros(4<<13,'>u2'); rec=bytearray(8); q=1; sa=sorted(st)        # look: for every 8 words, the first of their records. In a record, 1: another for the same word follows, 2: another for the same 8 words
    for i,a in enumerate(sa):
        b=(a>>17)<<13|(a&0xffff)>>3; l=sorted(st[a]); near=i+1<len(sa) and sa[i+1]>>3==a>>3
        if not look[b]: look[b]=q
        for j,(p,h,y,g) in enumerate(l): rec+=struct.pack('>HBBBBH',g,y,p,h,(j+1<len(l))|2*(near or j+1<len(l)),a&0xffff); q+=1
    assert q<65536; LOOK=add(look.tobytes()); REC=add(rec)
    BL=add(np.bitwise_or.reduce(np.bitwise_or.reduce(1<<T.astype(np.uint16),1),1).astype(np.uint8).tobytes())
    # colours
    F=pickle.load(open('build/fit.pkl','rb')); N=len(F)//2; shared={}; ft=b''
    def once(b):
        if b not in shared: shared[b]=add(b)
        return shared[b]
    for i,o in enumerate(F):
        cr=[]
        for l in range(4): cr+=[0]+list(o['cols'][l])
        lut=np.array(o['lut'],np.uint8).copy(); s=lut[1024:].reshape(64,16); s[63]=0x10|0; s[63,1:]=np.uint8(o['shadow']); s[:,0]=0; s[:,15]=0
        lv=[(e,63-k) for k,v in enumerate(o['live']) for e in v]
        m=np.array(o['map'],np.uint8).reshape(-1)
        if i>=N: assert (m&15==m>>4).all(); m=((m[0::2]&15)<<4)|(m[1::2]&15)
        ft+=struct.pack('>7I',once(struct.pack('>64H',*cr)),once(bytes(int(v) for v in o['line'])),once(lut.tobytes()),once(m.tobytes()),once(b''.join(struct.pack('>HH',*x) for x in lv)+b'\xff\xff'),once(np.asarray(o['ref'],'>u2').tobytes()),once(bytes(o['cline'])))
    FI=add(ft,4)
    from fit import arclab,_ml,MDW,SCALE
    al=(arclab(np.arange(4096))+arclab(np.arange(4096)|0x7000))/2; CT=add(MDW[((al[:,None]-(_ml*SCALE)[None])**2).sum(-1).argmin(1)].astype('>u2').tobytes())
    from fit import chash          # sprite palettes by what is in them: {a sum over the colours, number + 1}, 512 of them, the next free one on a clash
    HT=np.zeros((512,2),'>u2')
    for k,c in enumerate(pickle.load(open('build/contents.pkl','rb'))):
        h=chash(c); i=h&511
        while HT[i,1]: i=(i+1)&511
        HT[i]=h,k+1
    HA=add(HT.tobytes()); out[:32]=struct.pack('>8I',GFX,LOOK,REC,BL,FI,CT,N,HA); assert BASE+len(out)<=0x180000,len(out)
    img[BASE:BASE+len(out)]=out; img[0x180000:0x1c0000]=pack(T); img[0x240000:0x240000+len(art)]=art
    P=open('build/prog.bin','rb').read(); img[0x300000:0x340000]=P.ljust(0x40000,b'\xff')
    # the arcade's free play offers CONTINUE? but still wants a coin for it, so nobody could go on. Start is enough here, no credit is taken off, and CREDIT 0 is not written below
    for at,new in ((0x49dc,'600000464e714e71'),(0x4a34,'4e714e71'),(0x4964,'4e714e714e71'),(0x49c6,'4e714e714e71')): new=bytes.fromhex(new); img[0x300000+at:0x300000+at+len(new)]=new
    img[0x380000:0x3d0000]=open('build/rgn_soundcpu.bin','rb').read()[:0x50000].ljust(0x50000,b'\xff')
    h=open('build/host.bin','rb').read(); assert len(h)<0xffe0; img[:len(h)]=h
    s=int(np.frombuffer(bytes(img[0x380000:0x3d0000]),'>u2').sum()+np.frombuffer(bytes(img[0x300000:0x340000]),'>u2').sum())&0xffff; img[0xffee:0xfff0]=s.to_bytes(2,'big'); img[0xfff0:0x10000]=NAME     # the launcher checks both
    open('build/game.bin','wb').write(img); print('tables %d K, sprites %d K, fits %d, console code %d, sprite rows %d'%(len(out)//1024,len(art)//1024,N,len(h),q))
