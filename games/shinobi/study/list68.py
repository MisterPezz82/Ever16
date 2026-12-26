"""list68.py FROM TO ...: the arcade program between two addresses (hex), from build/prog.dis; with one address, 0x60 bytes from it"""
import sys,re
D={}
for l in open('build/prog.dis',errors='replace'):
    m=re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*(?:\t(.*))?$',l)
    if m: D[int(m[1],16)]=(m[2],m[3] or '')
K=sorted(D); a=[int(x,16) for x in sys.argv[1:]]
import bisect
for i in range(0,len(a),2):
    lo=a[i]; hi=a[i+1] if i+1<len(a) else lo+0x60
    for k in K[bisect.bisect_left(K,lo):bisect.bisect_left(K,hi)]: print('%x: %s'%(k,D[k][1].replace('\t',' ').replace('0x','')))
    print('---')
