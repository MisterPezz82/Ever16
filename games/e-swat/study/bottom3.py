"""As bottom2.py, for the stages with the police car: camera ranges, in steps of 32, where either layer is free at the bottom"""
import sys,glob; sys.path[:0]=['study']
from bottom2 import one,Pool
if __name__=='__main__':
    F=[f for d in('[CLm]*','A*','T*') for f in sorted(glob.glob(f'build/play/{d}/d*.bin'))]+sorted(glob.glob('../ESwat-0.2-lab/build/play/[CL]*/d*.bin'))[::2]
    with Pool(10) as p: R=[x for x in p.imap(one,F,32) if x]
    for a in(0,1,2,6,7,8,9,11,12):
        print('%d.%d'%(a//3+1,a%3+1)); o=[]
        for z in range(0,1760,32):
            q=[x for x in R if x[0]==a and z<=x[2]<z+32]
            if q: o.append((z,('front' if max(x[6] for x in q)==0 else 'front:%d'%max(x[6] for x in q)) ,('back' if max(x[7] for x in q)==0 else 'back:%d'%max(x[7] for x in q)),'CAR' if any(x[5] for x in q) else ''))
        last=None
        for z,f,b,c in o:
            k=('front free' if f=='front' else '')+(' back free' if b=='back' else '')+' '+c+('' if f=='front' or b=='back' else ' '+f)
            if k!=last: print('  from',z,k); last=k
