"""is what lies under the arcade's black side bars right? python study/strips.py rec ... For each scene and layer: cells of the strips (screen dots 0-15 and 304-319), over all pictures: the share that holds
something else than when the arcade shows the same cell (left: when it was last in view, right: when it next comes into view), and the share never in view at all"""
import sys; sys.path[:0]=['tools']; from recs import *; from keys import *; import collections,multiprocessing as mp
R=np.arange(29)
def cells(t,l,x0,x1):
    page,sx,sy=(int(t[(a+2*l)//2]) for a in(0xe80,0xe98,0xe90)); xs=np.unique((np.arange(x0,x1)+((0xc0-sx)&0x3ff))>>3)&127; ys=np.unique((np.arange(224)+sy)>>3)&63
    Y,X=np.meshgrid(ys,xs,indexing='ij'); pg=(page>>(4*((Y>>5)*2+(X>>6))))&15; return (pg*2048+(Y&31)*64+(X&63)).ravel()
def job(n):
    r=Rec(n); k=None; A=collections.defaultdict(lambda:np.zeros(6)); ex={}; last=[np.full(32768,-1) for _ in(0,1)]; pend=[{},{}]; ok=None; f=0
    while r.step():
        f+=1; c=r.get(); q=key(c,k)
        if q!=k: k=q; last=[np.full(32768,-1) for _ in(0,1)]; pend=[{},{}]
        if k is None or not shows(c) or not 1<=k<=28: continue
        if f%2: continue
        for l in(0,1):
            tr=c['tr']; V=cells(c['t'],l,16,304); a=A[k,l]
            if pend[l]:
                P=pend[l]; m=set(V.tolist())&P.keys()
                for x in m:
                    v=int(tr[x]); w=P.pop(x)
                    for val,(cnt,g) in w.items():
                        a[3]+=cnt; 
                        if val!=v: a[4]+=cnt; ex.setdefault((k,l,'right'),[]).append(g)
            last[l][V]=tr[V]; vis=np.zeros(32768,bool); vis[V]=1
            for x in cells(c['t'],l,0,16).tolist():
                if vis[x]: continue
                a[0]+=1; v=last[l][x]
                if v<0: a[2]+=1; ex.setdefault((k,l,'left never'),[]).append(f)
                elif v!=tr[x]: a[1]+=1; ex.setdefault((k,l,'left'),[]).append(f)
            for x in cells(c['t'],l,304,320).tolist():
                if vis[x]: continue
                a[5]+=1; d=pend[l].setdefault(x,{}); v=int(tr[x]); e=d.get(v,(0,f)); d[v]=(e[0]+1,e[1])
    return n,dict(A),{q:(len(v),v[len(v)//2]) for q,v in ex.items()}
if __name__=='__main__':
    with mp.Pool(5) as p:
        for n,A,ex in p.imap_unordered(job,sys.argv[1:]):
            for (k,l),a in sorted(A.items()): print(n,NAMES[k],'front back'.split()[l],'left wrong %.2f%% never seen %.2f%% | right wrong %.2f%% never seen %.2f%%'%(100*a[1]/max(a[0],1),100*a[2]/max(a[0],1),100*a[4]/max(a[5],1),100*(a[5]-a[3])/max(a[5],1)),{q[2]:v for q,v in ex.items() if q[:2]==(k,l)},flush=True)
