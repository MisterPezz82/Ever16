import numpy as np,struct,collections
D=open('build/data.bin','rb').read(); W=lambda a:int.from_bytes(D[a:a+2],'big'); L=lambda a:int.from_bytes(D[a:a+4],'big')
N=0x1c0000
A={};B={}
for a in range(0,0x7ffe0,2):
    h,w=D[a],D[a+1]
    if h>1 and w and W(a+2)==((h-1)*w&0xffff) and w%2==0:
        n=0; q=a+4
        while L(q)<N and L(q)>=0 and n<64 and (L(q)>>16)<0x40: 
            n+=1;q+=6
        if n: A[a]=(h,w,n)
    yo,h,xo,w=D[a:a+4]
    if h>1 and w and w%2==0 and W(a+4)==((h-1)*w&0xffff) and L(a+6)<N: B[a]=(yo,h,xo,w,L(a+6),W(a+10))
print(len(A),len(B))
print([ (hex(a),v) for a,v in list(A.items())[:40]]); print([ (hex(a),v) for a,v in list(B.items())[:40]])
r=lambda k:(hex(min(k)),hex(max(k)))
print(r(A),r(B)); big=lambda S:sorted(collections.Counter(a>>12 for a in S).items())
print('A',[(hex(k),n) for k,n in big(A)]); print('B',[(hex(k),n) for k,n in big(B)])
