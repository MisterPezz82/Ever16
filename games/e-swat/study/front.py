"""Where the front layer has anything on the lines of the bottom score row (200-223), by stage and camera"""
import sys,glob,collections; sys.path[:0]=['tools','sim']
from compare import *
from multiprocessing import Pool
def one(f):
    w=open(f,'rb').read()[73732:]; g=lambda a:int.from_bytes(w[a:a+2],'big')
    if w[0xc467] not in(0x2c,0x28): return
    A,c=model(f); r=[]
    for l in(0,1):
        a,p,_,_=layer(c,l); r.append((int((p[200:216]!=0).sum()),int((p[216:224]!=0).sum())))
    tx=None
    return g(0xc45c)*3+g(0xc45a),g(0xcd0c),r
if __name__=='__main__':
    fs=[f for f in glob.glob('build/play/L*/d*.bin')+glob.glob('build/play/C*/d*.bin')]
    with Pool(12) as p: R=[x for x in p.map(one,fs,chunksize=20) if x]
    for a in range(15):
        q=[x for x in R if x[0]==a]
        if not q: continue
        for l in(0,1):
            u=[x for x in q if sum(x[2][l])]; print(a,'layer',l,'pictures',len(q),'with something',len(u),'cameras %s-%s'%(min(x[1] for x in u),max(x[1] for x in u)) if u else '','dots avg %d'%(sum(sum(x[2][l]) for x in u)/len(u)) if u else '')
