"""trace.py run from to: what the arcade does (stage, logo, ranking, fade, outputs) and which pictures were late, one line for each stretch"""
import sys,re; sys.path[:0]=['tools']
from recs import *
run,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); r=Rec(run); p=None; pl=0
for l in open(f'build/play/{run}/frames.txt'):
    m=re.match(r'(\d+) rec (\d+) .*late (\d+) frames (\d+).* fit (\d+)',l)
    if not m or not a<=int(m[1])<=b: continue
    n,f,lt,fr,ft=map(int,m.groups()); r.to(f); w=r.m[592:600].reshape(-1); t=r.m[512:544].reshape(-1); fd=int(w[0xc0]); pal=r.m[544:560]
    k=(int(w[0]),'logo %d rank %d'%(t[0x15d]==0xf00,t[0x15e]==0xaac),'fade','no' if not fd&255 else 'up' if fd<0x2000 else 'down','out',hex(r.m[600,0x24]&255),'black' if not (pal[1:]&0x7fff).any() else 'colour','fit',ft)
    s=(k[0],k[1],bool(fd&255),k[5],k[6],k[8],lt!=pl)
    if s!=p: print(n,f,*k,'fade word %04x'%fd,'LATE' if lt!=pl else '')
    p=s; pl=lt
