"""ends.py rec ...: the rule by which host/game.c finds an end of a stage's map (first or last page of the layer), against the recordings: is the column it fills empty, and is any other column at an edge of the picture empty in the back layer?"""
import sys; sys.path[:0]=['study']; from edge import *
from collections import Counter
def end(l,p,x,y,st):
    h=p>>8 if (y+112)&256 else p&255
    if x>>3==64 and h>>4==(0 if l else 5): return 1
    if 185<=x<=192 and h&15==(3 if l else 8): return 2
    if st==0 and 81<=x<=88 and h&15==(3 if l else 8): return 3
    return 0
if __name__=='__main__':
    for name in sys.argv[1:]:
        r=Rec(name); bad={}; n=Counter()
        while r.step():
            c=r.get(); st=int(c['w'][0])
            if r.f%3 or not c['o']&0x20 or st>7: continue
            dots=lambda l,p,y,col:sum(bool(T[word((c),l,col,(y>>3)+q)&0x1fff].any()) for q in range(29))
            for l in 0,1:
                p,x,y=cam(c,l); e=end(l,p,x,y,st); n[st+1,l,e]+=1
                f=dots(l,p,y,(0,64,63,50)[e]) if e else 0
                if f: k=(st+1,l,'end',e,'NOT EMPTY',f); bad.setdefault(k,[r.f,0,x,'%x'%p]); bad[k][1]+=3
                if l and not e:
                    for s,col in (1,x>>3),(2,(x+319)>>3):
                        if not dots(1,p,y,col) and dots(1,p,y,col+(1 if s==1 else -1)): k=(st+1,l,'side',s,'EMPTY'); bad.setdefault(k,[r.f,0,x,'%x'%p]); bad[k][1]+=3
        print(name,'ends',{k:v for k,v in sorted(n.items()) if k[2]},'\n    ',bad,flush=True)
