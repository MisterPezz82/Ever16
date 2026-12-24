import sys; sys.path[:0]=['tools','study']; from recs import *; import collections
for n in sys.argv[1:]:
    r=Rec(n); prev=None; D=collections.defaultdict(collections.Counter); K=collections.Counter(); print('==',n)
    for f in range(2000,2060,12):
        r.to(f); c=r.get(); S=list(spritelist(c)); print(f,len(S),' '.join(f"{x},{t}:{art(b,ad,p,fl,bt-t).shape[1]}x{bt-t}c{col}" for t,bt,x,b,ad,p,fl,col,pr in S))
    # distinct relative arrangements of the big parts with one palette
    G=collections.Counter(); fr=0
    while r.to(r.f+4):
        c=r.get(); S=[(x,t,(b,ad,p,fl,bt-t),col) for t,bt,x,b,ad,p,fl,col,pr in spritelist(c)]; by=collections.defaultdict(list); fr+=1
        for s in S: by[s[3]].append(s)
        big=max(by.values(),key=lambda v:sum(art(*s[2]).size for s in v)); x0,y0=big[0][0],big[0][1]; G[(big[0][3],tuple((s[0]-x0,s[1]-y0,s[2]) for s in big))]+=1
    print(n,'frames',fr,'distinct arrangements',len(G),[ (v,k[0],len(k[1])) for k,v in G.most_common(6)])
