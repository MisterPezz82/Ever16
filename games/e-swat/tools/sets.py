"""The arcade's palette sets: which one each picture uses, and which colours move"""
import sys; sys.path[:0]=['tools']
from capture import *; import glob,os
D=open('build/data.bin','rb').read(); W=lambda a:int.from_bytes(D[a:a+2],'big')
NS=W(0x4a076)//2
def tileset(n):
    a=0x4a076+2*n; a+=W(a); q=a+2; b=q-2+0; b=a+W(a); r=np.full(1024,-1); i=0
    while D[q]!=255 and i<128: r[i*8:i*8+8]=[W(b+D[q]*16+2*k) for k in range(8)]; q+=1; i+=1
    return r,i
TS=[tileset(n) for n in range(NS)]
def which(p):
    best=(-1,-1)
    for n,(r,c) in enumerate(TS):
        m=(r[:c*8]==p[:c*8]).reshape(-1,8).all(1).mean() if c else 0
        if m>best[0]: best=(m,n)
    return best[1],best[0]
if __name__=='__main__':
    print(NS,[c for r,c in TS]); import collections
    A=collections.defaultdict(collections.Counter)
    for f in sorted(glob.glob('build/cap/*.bin')):
        n=os.path.basename(f)[:-4]; C=Cap(n); cc=collections.Counter()
        for i in range(0,C.n,1 if not n.endswith('f') else 10):
            c=C[i]; s,m=which(c['pal']); cc[(s,hex(c['mode']),round(m,2))]+=1; A[s][(hex(c['mode']),c['area'] if c['mode'] in(0x1c,0x20,0x24,0x28,0x2c) else -1)]+=1
    for s in sorted(A): print(s,TS[s][1],dict(A[s]))
