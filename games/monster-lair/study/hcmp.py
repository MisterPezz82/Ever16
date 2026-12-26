import sys
a,b=[open('build/out/hash_%s.txt'%n).read().split('\n')[:-1] for n in sys.argv[1:3]]
d=[i for i,(x,y) in enumerate(zip(a,b)) if x!=y]; print(len(a),len(b),'differ',len(d),d[:10])
for i in d[:2]+d[-1:]: print(a[i],'|',b[i])
