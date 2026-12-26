"""inplay.py: over all recordings of the last tools/many.sh and the ones kept as build/play/old_*: late pictures in and outside changes of scene, and how often the arcade waited in play"""
import re,pickle
D=pickle.load(open('build/dissolve.pkl','rb')); near={}
for d in D: near.setdefault(d['rec'],set()).update(range(d['f']-12,d['last']+40))
T={}
for l in open('build/many.log'):
    n=l.split()[0]; R=[]
    for k,p in(('old','build/play/old_'),('new','build/play/')):
        X=[(int(re.search(r'rec (\d+)',x)[1]),int(re.search(r'late (\d+)',x)[1]),int(re.search(r'fit (\d+)',x)[1])) for x in open(p+n+'/frames.txt')]; mx=X[-1][0]; pr=0; la=0; o=[0,0,0]
        for r,a,f in X:
            if r>=mx and r>0: break
            c=r in near.get(n,()); o[c]+=a-la; la=a; o[2]+=r==pr and r>0 and not c and f>=8; pr=r
        R+=o; T[k]=[u+v for u,v in zip(T.get(k,[0]*3),o)]
    print(n,'late in play %d, changes %d, waits in play %d -> %d %d %d'%tuple(R))
print('all: late in play, late in changes, waits in play',T)
