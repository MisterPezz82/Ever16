"""dissolve.py rec...: every change of scene in the recordings: which cells the arcade changes in which picture, and whether the pattern is always the same"""
import sys; sys.path[:0]=['tools','study']; from need import *; import collections,pickle
G={0xea:1,0xd1:2,0xd3:3,0xd4:4}; lut=np.zeros(512,np.uint8)
for k,v in G.items(): lut[k]=v
def job(n):
    r=Rec(n); out=[]; cur=None; prev=None
    while r.step():
        c=r.get(); g=lut[c['t'][:28*64].reshape(28,64)[:,24:]&0x1ff]; k=int((g>0).sum())
        ch=0 if prev is None else int((g!=prev).sum())
        if ch: 
            if cur is None: cur=dict(rec=n,f=r.f,start=prev.copy() if prev is not None else None,seq=[],key=key(c))
            cur['seq'].append(g.copy()); cur['last']=r.f
        elif cur is not None and r.f-cur['last']>3: out.append(cur); cur=None
        elif cur is not None: cur['seq'].append(g.copy())
        prev=g
    return out
if __name__=='__main__':
    names=sys.argv[1:] or ALL
    with mp.Pool(3) as p: D=[d for o in p.imap(job,names) for d in o]
    pickle.dump(D,open('build/dissolve.pkl','wb'))
    S=collections.Counter()
    for d in D:
        a=int((d['start']>0).sum()); b=int((d['seq'][-1]>0).sum()); s=[d['start']]+d['seq']; ch=[int((s[i+1]!=s[i]).sum()) for i in range(len(s)-1)]
        while ch and ch[-1]==0: ch.pop()
        h=hash(b''.join(x.tobytes() for x in d['seq'][:len(ch)])); S[(a,b,len(ch),max(ch),h)]+=1
        if S[(a,b,len(ch),max(ch),h)]==1: print(d['rec'],d['f'],'scene',d['key'],'covered',a,'->',b,'pictures',len(ch),'cells',ch)
    for k,v in S.items(): print(k,v)
