"""boss rooms: how many sprite dots are left on the worst line when some of the arcade's sprites are drawn on the free plane"""
import sys; sys.path.insert(0,'tools'); from recs import *; from hud import cells; import multiprocessing as mp,collections
_k={}
def info(k):
    if k not in _k: m=art(*k)>0; _k[k]=(m,cells(m))
    return _k[k]
def lines(k,x,y,L):
    for yy,xx,w,h in info(k)[1]:
        if x+xx<=-w*8 or x+xx>=320 or y+yy>=224: continue
        L[max(0,y+yy):y+yy+h*8]+=w*8
def job(n):
    r=Rec(n); A=[];B1=[];BA=[]; big=collections.Counter(); same=[]; scr=set(); cnt=[]
    while r.to(r.f+20):
        if r.f<1400: continue
        c=r.get(); t=c['t']; scr.add((int(t[0xe9a//2]),int(t[0xe92//2]))); S=[(top,x,(b,ad,p,fl,bot-top)) for top,bot,x,b,ad,p,fl,col,pr in spritelist(c)]
        # list order: later is in front?  the arcade draws later over earlier
        per=[]
        for top,x,k in S: L=np.zeros(300,int); lines(k,x,top,L); per.append(L[:224])
        per=np.array(per); tot=per.sum(0); A.append(tot.max())
        best=(tot.max(),None); bs=(tot.max(),())
        def below_ok(I):     # nothing behind them may show in front of them
            for i in I:
                ti,xi,ki=S[i]; mi=info(ki)[0]
                for j in range(i):
                    if j in I: continue
                    tj,xj,kj=S[j]; mj=info(kj)[0]; y0,y1,x0,x1=max(ti,tj),min(ti+mi.shape[0],tj+mj.shape[0]),max(xi,xj),min(xi+mi.shape[1],xj+mj.shape[1])
                    if y1>y0 and x1>x0 and (mi[y0-ti:y1-ti,x0-xi:x1-xi]&mj[y0-tj:y1-tj,x0-xj:x1-xj]).sum()>8: return False
            return True
        for i in range(len(S)):
            m=(tot-per[i]).max()
            if m<best[0] and below_ok({i}): best=(m,i)
        # sets that stand on the same grid of 8 and share no cell
        gr=collections.defaultdict(list)
        for i,(ty,x,k) in enumerate(S): gr[(ty&7,x&7)].append(i)
        for g,I in gr.items():
            I=set(I); 
            while I and not below_ok(I): I=set(sorted(I)[:-1]) 
            if not I: continue
            m=(tot-per[list(I)].sum(0)).max()
            if m<bs[0]: bs=(m,I)
        B1.append(best[0]); BA.append(min(bs[0],best[0]))
        if best[1] is not None: k=S[best[1]][2]; big[(info(k)[0].shape,best[1])]+=1
        cnt.append(len(S))
    f=lambda v:'%3d/%3d/%3d %3d%%'%(*np.percentile(v,(50,95,100)),100*np.mean(np.array(v)>320))
    return n,'all',f(A),'| one on the plane',f(B1),'| aligned set',f(BA),'| sprites',max(cnt),'scrolls',len(scr),big.most_common(4)
if __name__=='__main__':
    with mp.Pool(10) as p:
        for x in p.imap(job,sys.argv[1:] or 'b0 b2 b3 b3b b4 b5 b5b b6 b7 r7'.split()): print(*x)
