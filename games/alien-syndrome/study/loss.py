"""what the console's limits (320 dots and 20 sprites a line, 80 in all) take away in the boss rooms, as dots of the arcade's picture that would be missing"""
import sys; sys.path[:0]=['tools','study']; from recs import *; from hud import cells; import multiprocessing as mp
_k={}
def info(k):
    if k not in _k: m=art(*k); _k[k]=(m,cells(m>0))
    return _k[k]
P=48
def job(n):
    r=Rec(n); res={v:[] for v in('plain','cull','plane','plane+cull')}; keep={}
    while r.to(r.f+25):
        if r.f<1400: continue
        c=r.get(); S=[(x,top,(b,ad,p,fl,bot-top)) for top,bot,x,b,ad,p,fl,col,pr in spritelist(c)]; own=np.full((224+2*P+80,320+2*P+120),-1)
        for i,(x,y,k) in enumerate(S):
            m=info(k)[0]; q=own[P+y:P+y+m.shape[0],P+x+0:P+x+m.shape[1]]
            if x<-P or q.shape!=m.shape: continue
            q[m>0]=i
        vis=own[P:P+224,P:P+320]; total=(vis>=0).sum(); T=text(c)[1]>0
        tl=np.zeros(224,int); tn=np.zeros(224,int); tc=0
        for y0,h in((8,2),(208,1)):
            for y,xx,w,hh in cells(T[y0:y0+8*h]): tl[y0+y:y0+y+hh*8]+=w*8; tn[y0+y:y0+y+hh*8]+=1; tc+=1
        def run(skip,cull):
            L=tl.copy(); N=tn.copy(); cnt=tc; lost=0
            for i in range(len(S)-1,-1,-1):
                if i==skip: continue
                x,y,k=S[i]; m,cs=info(k)
                for yy,xx,w,h in cs:
                    X,Y=x+xx,y+yy
                    if X<=-w*8 or X>=320 or Y>=224: continue
                    o=own[P+Y:P+Y+h*8,P+X:P+X+w*8]==i if X>-P else np.zeros((1,1),bool)
                    if cull and not o.any(): continue
                    cnt+=1
                    if cnt>80: lost+=(vis[max(Y,0):Y+h*8,max(X,0):X+w*8]==i).sum(); continue
                    for l in range(max(Y,0),min(Y+h*8,224)):
                        N[l]+=1; a=320-L[l]; L[l]+=w*8
                        if N[l]>20: a=0
                        if a<w*8: a=max(a,0); lost+=(vis[l,max(X+a,0):max(X+w*8,0)]==i).sum()
            return lost
        res['plain'].append(run(-1,0)); res['cull'].append(run(-1,1))
        # the plane takes the hindmost big one: nothing it hides may be behind it
        best=(res['plain'][-1],-1); bc=(res['cull'][-1],-1)
        order=sorted(range(min(12,len(S))),key=lambda i:-info(S[i][2])[0].size)[:4]
        for i in order:
            x,y,k=S[i]; m=info(k)[0]; under=np.zeros(own.shape,bool)
            for j in range(i):
                xx,yy,kk=S[j]; mm=info(kk)[0]; q=under[P+yy:P+yy+mm.shape[0],P+xx:P+xx+mm.shape[1]]
                if xx>=-P and q.shape==mm.shape: q|=mm>0
            q=under[P+y:P+y+m.shape[0],P+x:P+x+m.shape[1]]
            if q.shape==m.shape and (q&(m>0)&(own[P+y:P+y+m.shape[0],P+x:P+x+m.shape[1]]==i)).sum()>12: continue
            best=min(best,(run(i,0),i)); bc=min(bc,(run(i,1),i))
        res['plane'].append(best[0]); res['plane+cull'].append(bc[0]); keep[r.f]=(total,)
    t=np.mean([v[0] for v in keep.values()]); return n+' sprite dots %5d lost: '%t+' | '.join('%s %5d/%5d/%5d'%(k,*np.percentile(v,(50,95,100))) for k,v in res.items())
if __name__=='__main__':
    with mp.Pool(12) as p:
        for x in p.imap(job,sys.argv[1:] or 'b0 b2 b3 b3b b4 b5 b5b b6 b7 r7'.split()): print(x)
