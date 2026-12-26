"""which words of the World program are code and which data, read off the bootleg of the Japanese one"""
import numpy as np,sys
from collections import defaultdict
r=lambda n:np.frombuffer(open(n,'rb').read(),'>u2').astype(int)
o,d,b=r('build/op.bin'),r('build/data.bin'),r('build/wb32d/rgn_maincpu.bin')
def align(K=6):
    ix=defaultdict(list)
    for v,t in((o,0),(d,1)):
        for i in range(len(v)-K):
            w=tuple(v[i:i+K])
            if len(set(w))>3: ix[w].append(i)
    T=np.full(len(o),-1); src=np.full(len(o),-1); j=0; cur=None
    while j<len(b)-K:
        if cur is not None:
            i=j+cur
            if 0<=i<len(o) and (b[j]==o[i] or b[j]==d[i]):
                T[i]=2 if o[i]==d[i] else 0 if b[j]==o[i] else 1; src[i]=j; j+=1; continue
        c=ix.get(tuple(b[j:j+K]))
        if c and len(c)<4: cur=min((i-j for i in c),key=lambda x:abs(x-(cur or 0))); continue
        j+=1
    return T,src
if __name__=='__main__':
    T,src=align(); np.save('build/align.npy',T); np.save('build/src.npy',src)
    # runs, words the same in both views bridged
    run=[]; last=None
    for i,t in enumerate(T):
        if t==2: continue
        if t!=last: run.append([t,i,i]); last=t
        run[-1][2]=i
    print(len(run)); print(np.bincount(T+1))
    for t,a,e in run: print({-1:'?',0:'code',1:'data'}[t],hex(2*a),hex(2*e),e-a+1)
