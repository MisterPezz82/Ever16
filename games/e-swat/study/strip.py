"""For the score row on a layer: vertical positions, cells in front of characters, objects' priorities, special rows and the layers' use of rows 25-27, by stage and mode"""
import sys,glob,collections; sys.path[:0]=['tools','sim']
from compare import *
from multiprocessing import Pool
def one(f):
    w=open(f,'rb').read()[73732:]; g=lambda a:int.from_bytes(w[a:a+2],'big'); A,c=model(f); r=[]
    for l in(0,1):
        a,p,h,_=layer(c,l); z=(p!=0); r+=[int((z&(h==1))[:200].sum()),int((z&(h==1))[200:].sum()),int(z[200:].sum())]
    n=min(g(0x87d4),100); pr=collections.Counter(w[0x87d6+i*18+14] for i in range(n))
    return w[0xc467],g(0xc45c)*3+g(0xc45a),(g(0xcd04),g(0xcd06)),bool(g(0xcd00)&0x8000),r,pr
if __name__=='__main__':
    fs=glob.glob('build/play/[LC][0-9]*/d*.bin')+glob.glob('build/play/m*/d*.bin')+glob.glob('build/play/attract/d*.bin')
    with Pool(12) as p: R=p.map(one,fs,chunksize=20)
    for k in sorted({x[:2] for x in R}):
        q=[x for x in R if x[:2]==k]; s=np.array([x[4] for x in q]); pr=sum((x[5] for x in q),collections.Counter())
        print('mode %x stage %d n %d'%(*k,len(q)),'v',collections.Counter(x[2] for x in q).most_common(3),'rows apart',sum(x[3] for x in q),'front: hi above %d, hi in strip %d, strip %d | back: hi above %d, hi in strip %d, strip %d'%tuple(s.max(0)),'objects by priority',dict(sorted(pr.items())))
