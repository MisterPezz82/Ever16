"""Every sprite picture the game's own tables name. A record's address in the program is its name."""
import sys; sys.path.insert(0,'tools')
import numpy as np
from s16 import words
D=open('build/data.bin','rb').read(); SP=words(open('build/rgn_sprites.bin','rb').read()); LO,HI=0x43f00,0x484f8
W=lambda a:int.from_bytes(D[a:a+2],'big'); L=lambda a:int.from_bytes(D[a:a+4],'big')
def head(a,b=False):
    o=1 if b else 0; h,w=D[a+o],D[a+(3 if b else 1)]; z=a+(4 if b else 2)
    return (h,w) if h>0 and w>0 and w%2==0 and W(z)==((h-1)*w&0xffff) else None
ok=lambda v,h,w:v+h*w<=0x1c0000+w and not v&1 or 0x1c0000<=v<0x1c4000 and not v&1
def tables():
    """the region cut into tables: list tables {a:(h,w,n)} and single records {a:(yo,h,xo,w)}"""
    from functools import lru_cache
    sys.setrecursionlimit(20000)
    @lru_cache(None)
    def best(a):
        """most bytes explained from here on"""
        if a>=HI-12: return (0,None)
        r=(best(a+2)[0]-1,None)
        q=head(a,True)
        if q and ok(L(a+6),*q): t=best(a+12); r=max(r,(t[0]+12,'B'),key=lambda x:x[0])
        q=head(a)
        if q and ok(L(a+4),*q):
            n=0
            while n<64 and ok(L(a+4+6*n),*q) and a+10+6*n<HI:
                n+=1; t=best(a+4+6*n); s=t[0]+4+6*n-(3 if n>1 else 0)*0
                if s>r[0]: r=(s,n)
        return r
    for a in range(HI,LO-2,-2): best(a)
    A={};B={};a=LO;gap=[]
    while a<HI-12:
        k=best(a)[1]
        if k is None: gap.append(a); a+=2
        elif k=='B': B[a]=(D[a],)+(D[a+1],D[a+2],D[a+3]); a+=12
        else: A[a]=(*head(a),k); a+=4+6*k
    return A,B,gap
def records():
    """record address -> (start byte, bytes a row, rows). For a list the address is that of the picture's own 6 bytes, less 2, as the arcade code reads it"""
    A,B,_=tables(); r={}
    for a,(h,w,n) in A.items():
        for i in range(n): r[a+4+6*i]=(L(a+4+6*i),w,h)
    for a,(yo,h,xo,w) in B.items(): r[a+6]=(L(a+6),w,h)
    r[0x47fea]=(L(0x47fea),0x16,0x4b)       # the one record whose length does not match its size
    return r
def title():
    """the title's letters slide in: the game counts their start address up and down in its own memory. letter -> pictures for each word of shift"""
    o=[]
    for i in range(5):
        a=L(0x40bf0+4*i); h,w,s=D[a],D[a+1],L(a+4); o.append([(s+2*k,w,h) for k in range(14)])
    return o
def graphic(k):
    s,w,h=k; m=np.zeros((h,w*2),np.uint8); s>>=1; p=w>>1
    for y in range(h):
        for i in range(p):
            j=s&~0xffff|(s+y*p+i)&0xffff     # the arcade never leaves the bank
            v=int(SP[j]); q=[v>>12,v>>8&15,v>>4&15,v&15]
            for t in range(4): m[y,i*4+t]=0 if q[t]==15 else q[t]
            if q[3]==15 and i: break
    return m
if __name__=='__main__':
    A,B,gap=tables(); print(len(A),len(B),'gap words',len(gap)); g=[]
    for x in gap:
        if g and g[-1][1]==x: g[-1][1]=x+2
        else: g.append([x,x+2])
    print([(hex(a),b-a) for a,b in g]); R=records(); K=set(R.values())|{k for l in title() for k in l}; print('records',len(R),'pictures',len(K),'area KB',sum(w*2*h for s,w,h in K)//2048)
    print([(hex(a),v) for a,v in A.items() if v[2]>1])
    from capture import *
    miss={}; seen=0; starts={}
    for k in K: starts.setdefault((k[0]>>1),[]).append(k)
    pos={}
    for n in ['demo']+[str(i) for i in range(15)]:
        C=Cap(n)
        for i in range(C.n):
            c=C[i]
            for a in sprites(c['sp']):
                bot,top=int(a[0])>>8,int(a[0])&255
                if bot<=top: continue
                p=int(a[2])&255; p=p-256 if p>127 else p; f=(a[2]>>8)&1; ad=(int(a[4])>>8&15)<<16|(int(a[3])+p-(abs(p)-1 if f else 0))&0xffff; seen+=1     # the address wraps inside its bank
                key=(p,ad)
                if key in pos: continue
                pos[key]=any(k[1]//2==abs(p) and (ad-(k[0]>>1))%abs(p)==0 and 0<=(ad-(k[0]>>1))//abs(p)<k[2] for k in K)
                if not pos[key]: miss[key]=(n,i,bot-top,int(a[4])&63)
    print('sprites seen',seen,'kinds',len(pos),'without a record',len(miss),list(miss.items())[:20])
