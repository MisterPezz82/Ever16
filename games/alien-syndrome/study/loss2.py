"""as loss.py, for two uses of the free plane: the score, or the arcade's biggest sprite (what is behind it goes behind the plane, what is in front in front)"""
import sys; sys.path[:0]=['tools','study']; from loss import *
def job(n):
    r=Rec(n); res={v:[] for v in('text plane','big plane','big2')}; tot=[]; who=__import__('collections').Counter()
    while r.to(r.f+25):
        if r.f<1400: continue
        c=r.get(); S=[(x,top,(b,ad,p,fl,bot-top)) for top,bot,x,b,ad,p,fl,col,pr in spritelist(c)]; own=np.full((224+2*P+80,320+2*P+120),-1)
        for i,(x,y,k) in enumerate(S):
            m=info(k)[0]; q=own[P+y:P+y+m.shape[0],P+x:P+x+m.shape[1]]
            if x<-P or q.shape!=m.shape: continue
            q[m>0]=i
        vis=own[P:P+224,P:P+320]; tot.append((vis>=0).sum()); T=text(c)[1]>0
        def run(skip,txt):
            L=np.zeros(224,int); N=np.zeros(224,int); cnt=0; lost=0
            if txt:
                for y0,h in((8,2),(208,1)):
                    for y,xx,w,hh in cells(T[y0:y0+8*h]): L[y0+y:y0+y+hh*8]+=w*8; N[y0+y:y0+y+hh*8]+=1; cnt+=1
            for i in range(len(S)-1,-1,-1):
                if i in skip: continue
                x,y,k=S[i]
                for yy,xx,w,h in info(k)[1]:
                    X,Y=x+xx,y+yy
                    if X<=-w*8 or X>=320 or Y>=224: continue
                    cnt+=1
                    if cnt>80: lost+=(vis[max(Y,0):Y+h*8,max(X,0):X+w*8]==i).sum(); continue
                    for l in range(max(Y,0),min(Y+h*8,224)):
                        N[l]+=1; a=320-L[l]; L[l]+=w*8
                        if N[l]>20: a=0
                        if a<w*8: a=max(a,0); lost+=(vis[l,max(X+a,0):max(X+w*8,0)]==i).sum()
            return lost
        o=sorted(range(len(S)),key=lambda i:-info(S[i][2])[0].size); who[info(S[o[0]][2])[0].shape]+=1
        res['text plane'].append(run((),0)); res['big plane'].append(run((o[0],),1)); res['big2'].append(run((o[0],),0))
    return n+' dots %5d lost: '%np.mean(tot)+' | '.join('%s %5d/%5d/%5d'%(k,*np.percentile(v,(50,95,100))) for k,v in res.items())+' '+str(who.most_common(3))
if __name__=='__main__':
    with mp.Pool(12) as p:
        for x in p.imap(job,'b0 b2 b3 b3b b4 b5 b5b b6 b7 r7'.split()): print(x)
