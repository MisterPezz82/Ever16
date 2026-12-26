"""rows 0-5: what the gaps of the score panel lose if the window hides the front layer, and if the back layer's rows there take the front layer's cells (with the front's x, the back's y)"""
import sys; sys.path[:0]=['tools','study']; from recs import *; from keys import *; import collections,multiprocessing as mp
def job(n):
    r=Rec(n); O=collections.defaultdict(list); was=None
    while r.to(r.f+41):
        c=r.get(); was=k=key(c,was)
        if k is None or not shows(c): continue
        t=c['t']; g=~(text(c)[1]>0)[:48,16:304]; P=c['pal']&0x7fff
        fc,fp,_=layer(c,0); bc,bp,_=layer(c,1); real=np.where(fp>0,fc+fp,bc+bp)[:48,16:304]; plain=(bc+bp)[:48,16:304]
        s0,s1=int(t[0x748]),int(t[0x749]); t[0x748]=(s0&~7)|(s1&7); fc,fp,_=layer(c,0); t[0x748]=s0; moved=np.where(fp>0,fc+fp,bc+bp)[:48,16:304]; onlyf=(fc+fp)[:48,16:304]
        e=lambda a:int(((P[a]!=P[real])&g).sum()); O[k].append((e(plain),e(onlyf),s0&511,s1&511,int(t[0x740]),int(t[0x741])))
    return dict(O)
if __name__=='__main__':
    A=collections.defaultdict(list)
    with mp.Pool(6) as p:
        for o in p.imap_unordered(job,ALL):
            for k,v in o.items(): A[k]+=v
    for k in sorted(A): a=np.array(A[k]); print(NAMES[k],len(a),'back only %d/%d'%(a[:,0].mean(),a[:,0].max()),'front cells %d/%d'%(a[:,1].mean(),a[:,1].max()),'y0',np.unique(a[:,2])[[0,-1]],'y1',np.unique(a[:,3])[[0,-1]],'pages',[(hex(x),hex(y)) for x,y in {(p,q) for p,q in a[:,4:].tolist()}])
