"""where the scenes change in a recording: state, pages, tile palettes (a short hash of the 128 rows' first ones), how much text of what codes"""
import sys,zlib; sys.path[:0]=['tools']; from recs import *
for n in sys.argv[1:]:
    r=Rec(n); last=None; f0=0
    while r.step():
        c=r.get(); w=c['w']; t=c['t']; on=int(w[0xc])>>8>>5&1; B=lambda a:(int(w[a//2])>>(0 if a&1 else 8))&255
        d=lambda a:B(0x200+a-0xd600)
        tx=t[:28*64].reshape(28,64)[:,24:]&0x1ff; u,q=np.unique(tx[tx!=0],return_counts=True); big=int(q.sum())
        pal=zlib.crc32((c['pal'][64:1024]).astype(np.uint16).tobytes())&0xffff
        k=(on,B(0x26)&0x01,B(0x2f),d(0xd780),d(0xd781),'%04x/%04x'%(int(t[0xe80//2]),int(t[0xe82//2])),(int(t[0xe98//2]),int(t[0xe9a//2])) if 0 else '', 'DISS' if big>250 else '')
        if k!=last: print(n,r.f,'on%d att%d ph%d m%d s%d %s %s %s'%k,'pal %04x text %d'%(pal,big),[(hex(int(a)),int(b)) for a,b in sorted(zip(u,q),key=lambda x:-x[1])[:4]] if big>100 else ''); last=k
