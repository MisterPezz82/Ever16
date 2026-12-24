"""which layers a recording uses, and what stands in the rows of the score"""
import sys; sys.path.insert(0,'tools'); from recs import *; import multiprocessing as mp,collections
def job(n):
    r=Rec(n); o=collections.Counter(); k=0; sc=set(); shp=collections.Counter(); pri=collections.Counter(); col=set(); tr=collections.Counter()
    while r.to(r.f+60):
        if r.f<(1300 if n[0] in'rb' and n not in('r0','b0') else 1000 if n=='b0' else 600): continue
        c=r.get(); i,d=frame(c); k+=1; f=d['fp']!=0; b=d['bp']!=0; t=d['tp']!=0
        o['fg cover']+=f.mean(); o['fg cover hud']+=(f[:16].mean()+f[216:].mean())/2; o['bg dots']+=b.mean(); o['both']+=(f&b).mean(); o['fg pri']+=(f&(d['fpr']==1)).mean(); o['bg pri']+=(d['bpr']==1).mean(); o['text']+=t.mean(); o['text pri']+=(t&(d['tpr']==1)).mean(); o['shadow']+=d['sh'].mean()
        for y in np.unique(np.nonzero(t)[0]>>3): tr[int(y)]+=1
        for s in spritelist(c): pri[s[8]]+=1; col.add(s[7])
        sc.add(tuple(int(c['t'][a//2]) for a in(0xe80,0xe82,0xe98,0xe9a,0xe90,0xe92))[:2]); shp[len(set((int(c['t'][0xe98//2])-int(c['t'][0xe9a//2]),int(c['t'][0xe90//2])-int(c['t'][0xe92//2])) for _ in[0]))]+=1
        same=(c['t'][0xe98//2]==c['t'][0xe9a//2]) and c['t'][0xe90//2]==c['t'][0xe92//2]; o['same scroll']+=same
    return n,k,{a:round(v/max(k,1),3) for a,v in o.items()},dict(pri),len(col),[(hex(a),hex(b)) for a,b in list(sc)[:6]],dict(sorted(tr.items()))
if __name__=='__main__':
    with mp.Pool(16) as p:
        for x in p.imap(job,sys.argv[1:]): print(*x)
