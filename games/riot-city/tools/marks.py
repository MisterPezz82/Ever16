import collections,sys,statistics as S
d=sys.argv[1]; r=[l.split() for l in open(d+'/marks.txt')]; cn=[x for x in r if x[1]=='c']; r=[x for x in r if x[1] not in 'cav']; b=collections.defaultdict(lambda:collections.defaultdict(int))
for f,k,t in r: b[int(f)][int(k)]+=int(t)
N={1:'vblank',2:'build',3:'text',4:'backgnd',5:'place',6:'load',7:'emit+text',8:'textspr',9:'collide',10:'WHOLE',11:'x11'}
fr=[l.split() for l in open(d+'/frames.txt')]
for a in sys.argv[2:]:
    lo,hi=map(int,a.split('-')); print(a,'pictures',int(fr[hi-1][8])-int(fr[lo-1][8]),'of',hi-lo)
    for k in N:
        v=sorted(x[k] for f,x in b.items() if lo<=f<hi and k in x)
        if v: print('  %-10s median %6d  90%% %6d  max %6d'%(N[k],S.median(v),v[int(len(v)*.9)],v[-1]))
    c=[tuple(map(int,x[2:])) for x in cn if lo<=int(x[0])<hi]
    for i,nm in enumerate(('objects','parts','sprites')): v=sorted(x[i] for x in c); v and print('  %-10s median %6d  90%% %6d  max %6d'%(nm,S.median(v),v[int(len(v)*.9)],v[-1]))
