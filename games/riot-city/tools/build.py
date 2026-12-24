"""Make the console game file from the owner's own ROM set. Layout (offsets in the file):
 000000 patched game program   040000 console code   080000 game data (as the arcade has it)   0c0000 tables   100000 arcade tiles, 4 bits a dot   200000 sprite tiles   340000 sound"""
import sys; sys.path.insert(0,'tools')
import struct,pickle,re,subprocess
from gfx import *; from cut import tilesof
from s16 import tiles
def pack(t):            # n x 8 x 8 colour numbers -> console tile bytes
    t=np.asarray(t,np.uint8); return ((t[...,0::2]<<4)|t[...,1::2]).tobytes()
def patched():
    p=bytearray(P); log=[]
    def put(a,room,new):        # room: how many bytes of the arcade program may be replaced here
        new=bytes.fromhex(new) if isinstance(new,str) else new
        assert len(new)<=room,hex(a); p[a:a+len(new)]=new; log.append((a,len(new)))
    # every address of arcade hardware f0-fb moves to 20-2b in the cartridge
    dis=open('build/prog.dis').read(); seen=set()
    for m in re.finditer(r'(?m)^ *([0-9a-f]+):\t((?:[0-9a-f]{4} )+) *\t(.*)$',dis):
        a=int(m[1],16)
        if a>=0x28000: break
        if re.search(r'0xf[0-9a-b][0-9a-f]{4}\b|#(164[45]\d{4}|16384000)\b',m[3]): seen.add(a)
    ok=lambda v:v in(0xf00021,0xf00007,0xf20001,0xf20003,0xf80001,0xf81001,0xf81003,0xf81007,0xf82001,0xf82003) or 0xf40000<=v<0xf40800 or 0xf60000<=v<0xf61000 or 0xfa0000<=v<0xfb1000
    done=0; odd=[]
    for i in range(0,0x28000,2):
        v=L(i)
        if ok(v):
            near=any(i-k in seen for k in(2,4,6,8))
            if near: p[i+1]=0x20|(p[i+1]&15); done+=1
            else: odd.append((hex(i),hex(v)))
    print('hardware addresses moved',done,'left alone',odd)
    for i in (0x17f7a,0x17f7e,0x17f8c,0x17f90): assert L(i)>>16==0xfb; p[i+1]=0x2b      # where the two status bars go
    J=lambda n:b'\x4e\xf9'+struct.pack('>I',0x40000+6*n)
    p[0:8]=struct.pack('>II',0xffffc200,0x40000); p[0x78:0x7c]=struct.pack('>I',0x40006); p[0x70:0x74]=struct.pack('>I',0x4002a)
    put(0x3154,6,J(2)); put(0x3d94,6,J(6)); put(0x3fce,6,J(3)); put(0x329e,6,J(4)); put(0x6aea,6,J(5)); put(0x2744,6,J(8))
    i=bytes(p).index(b'\x09\x4e\x00FREE PLAY \xff')+3; p[i:i+10]=b'C: OPTIONS'       # on the title screen and between games
    return p
def fits(path):
    F=pickle.load(open(path,'rb')); out=b''
    for o in F:
        assert o['cols'][0][0]==0      # the first line's colour 1 is black: the borders use it
        h=0xffff
        for i,w in enumerate(o['pal'][:1024]):
            if 856<=i<880: continue
            h=((h<<1)|(h>>15))&0xffff; h^=int(w)
        cr=[]
        for l in range(4): cr+=[0]+o['cols'][l]
        lut=np.array(o['lut'],np.uint8); s=lut[1024:].reshape(64,16); s[:,0]=0; s[:,15]=0
        x=np.array(o['xlut'],np.uint8); x[:,0]=0; x[:,15]=0
        b=struct.pack('>HH64H',h,o['scene'],*cr)+bytes(int(v) for v in o['line'])+bytes(o['xline'])+bytes(3)+lut.tobytes()+x.tobytes(); assert len(b)==FITLEN; out+=b
        o['h']=h
    return len(F),out
FITLEN=4+128+192+8+2048+80
if __name__=='__main__':
    F,R=pickle.load(open('build/cut.pkl','rb')); T=tiles(np.frombuffer(open('build/rgn_gfx1.bin','rb').read(),np.uint8))
    img=bytearray(b'\xff'*0x390000); p=patched(); img[:0x40000]=p[:0x40000]; img[0x80000:0xc0000]=p[0x40000:]
    G={}; gt=b''; pt=b''; art=bytearray(); base=0xc0000; GFX=base+0xd80; PCS=GFX+16*len(R)     # the pose index sits at base+20, both at places the assembler code knows
    for k in R:
        m,c=R[k]; G[k]=len(G); q=desc(k[0]); t=pack(tilesof(m,c)) if c else b''
        if (len(art)&0x1ffff)+len(t)>0x20000: art+=bytes(-len(art)&0x1ffff)
        o=0x200000+len(art); gt+=struct.pack('>HHHHIHH',q['w'],q['h'],len(t)//32,len(c),PCS+len(pt),o>>17,(o&0x1ffff)>>1); art+=t; n=0
        size=lambda w,h:((w-1)<<2|(h-1))<<8
        for f in range(4):      # one ready list for each way it can be turned: 1 upside down, 2 left-right
            n=0
            ps=[]
            for x,y,w,h in c: ps.append((x,y,w,h,n)); n+=w*h
            if k[1:]==(12,49530): ps.sort(key=lambda a:a[:2]==(67,0))       # the telephone's receiver: the part under the hand last, see apart_first() in game.c
            for x,y,w,h,n in ps: pt+=struct.pack('>hHHh',(q['h']-y-h*8 if f&1 else y)+128,size(w,h),n,(q['w']-x-w*8 if f&2 else x)+128)
    FR=base+0x20; ids=range(0,0x354*4,4); FP=PCS+len(pt); assert FR+4*len(ids)<=GFX; ft=b''; fr=b''
    for i in ids:
        ps=[x for x in F.get(i,[]) if (x[3],x[4]>>8&15,x[2]) in G]; ft+=struct.pack('>I',FP+len(fr)); fr+=struct.pack('>H',len(ps))
        for y,x,ad,d,at in ps:
            g=G[(d,at>>8&15,ad)]; q=desc(d); fr+=struct.pack('>hhhhHH',y,-y-q['h'],x,-x-q['w'],g*16,at)
    BL=(FP+len(fr)+15)&~15; blank=~T.any((1,2)); bl=np.packbits(blank).tobytes(); FI=BL+len(bl); nf,ftb=fits('build/fit.pkl'); nf1,ftb1=fits('build/f_single.pkl'); assert nf1==nf and len(ftb1)<=0x30000
    tb=struct.pack('>8I',GFX,FR,BL,FI,nf,FITLEN,0x50000,0)+ft; tb+=bytes(GFX-base-len(tb))+gt+pt+fr; tb+=bytes(BL-base-len(tb))+bl+ftb; assert len(tb)<=0x40000
    img[base:base+len(tb)]=tb; img[0x50000:0x50000+len(ftb1)]=ftb1; img[0x100000:0x200000]=pack(T); assert len(art)<=0x140000; img[0x200000:0x200000+len(art)]=art
    s=open('build/rgn_soundcpu.bin','rb').read(); img[0x340000:0x340000+len(s)]=s
    h=open('build/host.bin','rb').read(); assert len(h)<0xffe0; img[0x40000:0x40000+len(h)]=h
    img[0x4fff0:0x50000]=b'RIOT CITY MD 0.8'; t=np.frombuffer(bytes(img[0x340000:0x340000+327680]),'>u2').sum()&0xffff; img[0x4ffee:0x4fff0]=int(t).to_bytes(2,'big')      # the launcher checks both
    open('build/game.bin','wb').write(img); print('tables %d K, sprites %d K, fits %d, console code %d'%(len(tb)//1024,len(art)//1024,nf,len(h)))
