import numpy as np,sys
sys.path.insert(0,'tools')
from s16 import *
SZ=[16384,4096,65536,4096,2048]; TOT=sum(SZ)
class Cap:
    def __init__(s,path): s.b=np.memmap(path,np.uint8,'r'); s.n=len(s.b)//TOT
    def __getitem__(s,i):
        o=i*TOT; r=[]
        for z in SZ: r.append(bytes(s.b[o:o+z])); o+=z
        wr=r[0]; return dict(w=wr,t=words(r[1]),tr=words(r[2]),pal=words(r[3]),sp=words(r[4]),scene=wr[0x2ceb],bank=(wr[0x2daa],wr[0x2dab]))
T=tiles(np.frombuffer(open('build/rgn_gfx1.bin','rb').read(),np.uint8)); SP=words(open('build/rgn_sprites.bin','rb').read())
def visible(c,which):
    """tile words of a 41x28 window"""
    t=c['t']; page=int(t[(0xe80+2*which)//2]); sx=int(t[(0xe98+2*which)//2]); sy=int(t[(0xe90+2*which)//2])
    x0=((0xc0-sx)&0x3ff)>>3; y0=(sy&511)>>3
    X,Y=np.meshgrid((x0+np.arange(41))&127,(y0+np.arange(28+(sy&7>0)))&63)
    pg=(page>>(4*((Y>>5)*2+(X>>6))))&15
    return c['tr'][pg*2048+(Y&31)*64+(X&63)]
def realcode(w,bank): return np.where(w&0x1000,bank[1],bank[0])*4096+(w&0xfff)
def sprites(c):
    r=[]
    for i in range(128):
        a=c['sp'][i*8:i*8+8]
        if a[2]&0x8000: break
        r.append(a)
    return r
