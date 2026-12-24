"""the most background tiles in view, and the text and sprite load, screen by screen"""
import sys; sys.path[:0]=['study','tools']
from capture import *; import glob,os,load,collections,multiprocessing as mp
blank=~T.any((1,2))
def cells(c,l):
    r=lambda o:int(c['t'][(o+2*l)//2]); page,sx,sy=r(0xe80),r(0xe98),r(0xe90)
    x0=((0xc0-sx)&0x3ff)>>3; y0=(sy&511)>>3; X,Y=np.meshgrid((x0+np.arange(41))&127,(y0+np.arange(29))&63); q=(Y>>5)*2+(X>>6); return c['tr'][((page>>(4*q))&15)*2048+(Y&31)*64+(X&63)]
def job(n):
    C=Cap(n); o=load.job(n)[1]; best=collections.defaultdict(lambda:[0]*7)
    for i in range(0,C.n):
        c=C[i]; s=set()
        for l in(0,1):
            w=cells(c,l)&0x1fff; b=blank[(np.array(c['bank'])[w>>12]*4096+(w&4095))%len(T)]; s|={(l,int(x)) for x,q in zip(w.ravel(),b.ravel()) if not q or l and (x>>6&127)}
        k=(hex(c['mode']),c['area'] if c['mode'] in(0x1c,0x20,0x24,0x28,0x2c) else -1); r=o[i]; v=[len(s),r[0],r[1],r[7],r[0]+r[7],r[2],r[3]]; best[k]=[max(a,int(b)) for a,b in zip(best[k],v)]
    return dict(best)
if __name__=='__main__':
    B={}
    with mp.Pool(20) as p:
        for d in p.imap_unordered(job,[os.path.basename(f)[:-4] for f in sorted(glob.glob('build/cap/*.bin')) if not f.endswith('f.bin')]):
            for k,v in d.items(): B[k]=[max(a,b) for a,b in zip(B.get(k,[0]*7),v)]
    print('mode area: tiles, pieces, sprite tiles, text units, pieces+units, sprite dots a line, with text')
    for k in sorted(B): print(k,B[k])
