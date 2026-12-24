"""if the score is drawn as sprites: how many sprites and dots the console would need, with the arcade's own. And how often the layers are apart"""
import sys; sys.path.insert(0,'tools'); from recs import *; import multiprocessing as mp
def cells(m):
    """greedy cut in cells of 8: list of (y,x,w,h)"""
    H,W=m.shape; r=[]; y=0
    while y<H:
        if not m[y].any(): y+=1; continue
        s=m[y:y+32]; c=s.any(0); x=0
        while x<W:
            if not c[x]: x+=1; continue
            q=s[:,x:x+32]; w=(np.nonzero(q.any(0))[0].max()>>3)+1; h=(np.nonzero(q.any(1))[0].max()>>3)+1; r.append((y,x,w,h)); x+=w*8
        y+=32
    return r
_k={}
def job(n):
    r=Rec(n); st=1400 if n not in('r0','demo','mortal') else 900; N=[];D=[];HT=[];HB=[];TS=[];ap=[]; S=[]
    while r.to(r.f+20):
        if r.f<st: continue
        c=r.get(); L=np.zeros(224+64,int); cnt=0
        for top,bot,x,b,ad,p,fl,col,pr in spritelist(c):
            k=(b,ad,p,fl,bot-top)
            if k not in _k: _k[k]=cells(art(b,ad,p,fl,bot-top)>0)
            for y,xx,w,h in _k[k]:
                if x+xx<=-w*8 or x+xx>=320 or y+top>=224: continue
                cnt+=1; L[y+top:y+top+h*8]+=w*8
        L=L[:224]; T=text(c)[1]>0; tc=cells(T[8:24])+cells(T[208:216]); tl=T.reshape(224,40,8).any(2)
        td=np.zeros(224,int)
        for y0,h in((8,2),(208,1)):
            for y,xx,w,hh in cells(T[y0:y0+8*h]): td[y0+y:y0+y+hh*8]+=w*8
        N.append(cnt); S.append(len(tc)); D.append(L.max()); HT.append((L+td)[8:24].max()); HB.append((L+td)[208:216].max()); t=c['t']
        ap.append((((int(t[0xe98//2])-int(t[0xe9a//2]))+512&1023)-512,((int(t[0xe90//2])-int(t[0xe92//2]))+256&511)-256))
    f=lambda v:'%4d/%4d/%4d %3d%%'%(*np.percentile(v,(50,95,100)),100*np.mean(np.array(v)>320))
    ap=np.array(ap); return f"{n:6} n{len(N):4} game sprites {np.percentile(N,(50,95,100))} text sprites {max(S)} over80 {np.mean(np.array(N)+np.array(S)>80):.2f} | play line {f(D)} | top band {f(HT)} | bottom {f(HB)} | apart x {ap[:,0].min()}..{ap[:,0].max()} y {ap[:,1].min()}..{ap[:,1].max()} moves {len(np.unique(ap,axis=0))}"
if __name__=='__main__':
    with mp.Pool(16) as p:
        for x in p.imap(job,(sys.argv[1:] or 'r0 r2 r3 r4 r5 r6 r7 b0 b2 b3 b4 b5 b6 b7 demo'.split())): print(x)
