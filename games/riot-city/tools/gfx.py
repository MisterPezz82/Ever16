"""Turn the arcade's animation frames into Mega Drive sprite pieces."""
import numpy as np,sys,pickle
sys.path.insert(0,'tools')
from s16 import words
P=open('build/prog.bin','rb').read(); SP=words(open('build/rgn_sprites.bin','rb').read())
L=lambda a:int.from_bytes(P[a:a+4],'big'); W=lambda a:int.from_bytes(P[a:a+2],'big'); S=lambda a:int.from_bytes(P[a:a+2],'big',signed=True)
FT,DT=L(0x28028),L(0x2802c)
def frames():
    """id (byte offset in the pointer table) -> list of parts (y, x, addr, desc, attr)"""
    r={}; a=FT
    while a-FT<0x8000:
        x=L(a)
        if not 0x28000<=x<0x80000 or x&1: break
        n=W(x)+1
        if n>40: break
        r[a-FT]=[(S(x+2+10*i),S(x+4+10*i),W(x+6+10*i),S(x+8+10*i),W(x+10+10*i)) for i in range(n)]; a+=4
    return r
def desc(o):
    q=DT+o
    return dict(h=W(q),w=W(q+2),ad=[W(q+4+2*i) for i in range(4)],pi=[W(q+12+2*i) for i in range(4)])
def pixels(bank,addr,pitch,flip,h):
    p=pitch&255; p=p-256 if p>127 else p; rows=[]
    if bank*65536>=len(SP): return None
    for y in range(h):
        addr=(addr+p)&0xffff; a=addr; row=[]
        while len(row)<256:
            v=int(SP[bank*65536+a]); a=(a-1 if flip else a+1)&0xffff; q=[v>>12,v>>8&15,v>>4&15,v&15]
            if flip:q=q[::-1]
            row+=q
            if q[3]==15: break
        rows.append([0 if v==15 else v for v in row])
    w=max(map(len,rows)); m=np.zeros((h,w),np.uint8)
    for y,r in enumerate(rows): m[y,:len(r)]=r
    return m
def graphic(key,flip=0):
    d,bank,ad=key; q=desc(d); w2=q['pi'][flip]
    return pixels(bank,(ad+q['ad'][flip])&0xffff,w2,w2>>8&1,q['h'])
if __name__=='__main__':
    F=frames(); print('frames',len(F),'last id',hex(max(F))); keys={}
    for i,ps in F.items():
        for y,x,ad,d,at in ps: keys.setdefault((d,at>>8&15,ad),[]).append(at&255)
    print('graphics',len(keys)); import collections
    print('parts',sorted(collections.Counter(len(p) for p in F.values()).items()))
    print('prio bits in attr',collections.Counter((a>>6) for v in keys.values() for a in v),'flips in attr',collections.Counter((x[4]>>12) for p in F.values() for x in p))
    bad=0; tot=0
    for k in list(keys)[::9]:
        m=[graphic(k,f) for f in range(4)]
        if m[0] is None: bad+=1; continue
        q=desc(k[0]); 
        ok=[]
        for f in range(1,4):
            a=np.zeros((q['h'],256),np.uint8); a[:,:m[0].shape[1]]=m[0]; b=np.zeros((q['h'],256),np.uint8); b[:,:m[f].shape[1]]=m[f]
            t=a[::-1] if f&1 else a
            if f&2:
                best=min(((t[:,:w][:,::-1]!=b[:,:w]).sum(),w) for w in range(q['w']-2,q['w']+3) if w>0); ok.append(best)
            else: ok.append(((t!=b).sum(),0))
        tot+=1
        if any(o[0] for o in ok): print(k,'h',q['h'],'w',q['w'],'pix',m[0].shape,'flips diff',ok)
    print('bad',bad,'of',tot)
