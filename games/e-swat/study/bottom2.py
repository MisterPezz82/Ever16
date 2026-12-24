"""Every stage: what the two layers hold on the lines of the bottom score row (200 on), by the game's mode and camera, and where the police car is. From memory pictures in build/play"""
import sys,glob,collections; sys.path[:0]=['tools','sim']
import numpy as np
from capture import words,layer
from multiprocessing import Pool
def one(f):
    b=open(f,'rb').read()
    if len(b)<73732+0xf000: return
    w=b[73732:]; W=lambda a:int.from_bytes(w[a:a+2],'big'); m=W(0xc466)
    if m not in(0x20,0x24,0x28,0x2c): return
    pal=words(b[:4096]); tr=words(b[4096:69632]); t=words(b[69632:73728]).copy()
    for a,q in((0xe80,0xcd08),(0xe82,0xcd0a),(0xe90,0xcd04),(0xe92,0xcd06),(0xe98,0xcd00),(0xe9a,0xcd02),(0xe9c,0xcd30),(0xe94,0xcd32)): t[a//2]=W(q)
    c=dict(t=t,tr=tr,bank=(b[73729]&7,b[73731]&7),pal=pal,W=W,mode=m,area=0)
    try: L=[layer(c,l) for l in(0,1)]
    except Exception: return
    car=any(w[o]&0x80 and int.from_bytes(w[o+2:o+6],'big')==0x427e and -40<W(o+32)-4096-7<340 for o in range(0xd2d0,0xd550,80))
    return W(0xc45c)*3+W(0xc45a),m,W(0xcd0c),W(0xcd04),W(0xcd06),car,*[int((p[1][200:]!=0).sum()) for p in L],*[int(((p[1]!=0)&(p[2]==1))[200:].sum()) for p in L]
if __name__=='__main__':
    F=[f for d in('[CLm]*','A*','T*') for f in sorted(glob.glob(f'build/play/{d}/d*.bin'))]+sorted(glob.glob('../ESwat-0.2-lab/build/play/[CL]*/d*.bin'))[::2]
    with Pool(10) as p: R=[x for x in p.imap(one,F,32) if x]
    print(len(R),'pictures')
    for a in range(15):
        for car in(True,False):
            q=[x for x in R if x[0]==a and x[5]==car]
            if q: print('%d.%d'%(a//3+1,a%3+1),'car' if car else '   ',len(q),'modes',sorted({hex(x[1]) for x in q}),'camera',min(x[2] for x in q),max(x[2] for x in q),'y front',sorted({x[3] for x in q})[:4],'back',sorted({x[4] for x in q})[:4],'dots at bottom: front %d-%d back %d-%d, before characters front %d back %d'%(min(x[6] for x in q),max(x[6] for x in q),min(x[7] for x in q),max(x[7] for x in q),max(x[8] for x in q),max(x[9] for x in q)))
