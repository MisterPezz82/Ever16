import sys; sys.path[:0]=['tools']; from recs import *
for n in sys.argv[1:]:
    r=Rec(n); last=None; print('==',n)
    while r.step():
        v=r.m; t=v[512:544].ravel(); k=(hex(v[544,0]),' '.join('%x'%x for x in t[27*64+24+12:27*64+24+24]),'%x %x'%(t[0x740],t[0x741]),'on' if v[592,3]&0x20 else 'off')
        if k!=last: print(r.f,*k); last=k
