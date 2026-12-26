"""python study/zone7.py rec ...: rounds whose front layer stands behind the panel: how the layers' heights differ from whole cells there, and whether the front layer's row at the panel's lower edge is full"""
import sys; sys.path[:0]=['tools']; from recs import *; import numpy as np, collections
B=np.array([(t==0).all() for t in T])
for n in sys.argv[1:]:
    r=Rec(n); C=collections.Counter(); k=0
    while True:
        if k%20==0:
            c=r.get(); t=c['t']; rd=S(c) if 'S' in globals() else ''
            y0=int(t[0x748])&511; y1=int(t[0x749])&511; page=int(t[0x740]); X=(0xc0-int(t[0x74c]))&0x3ff
            full=[]
            for yy in (44,51):
                y=(y0+yy)&511; q=[]
                for i in range(41):
                    x=(X+i*8)&1023; pg=(page>>(4*((y>>8)*2+(x>>9))))&15; w=int(c['tr'][pg*2048+((y&255)>>3)*64+((x&511)>>3)]); q.append(not B[(w&0x1fff)%len(B)])
                full.append(sum(q))
            C[(y0&7,y1&7,'full' if min(full)>=41 else 'part' if max(full) else 'empty')]+=1
        k+=1
        if not r.step(): break
    print(n,C.most_common(12))
