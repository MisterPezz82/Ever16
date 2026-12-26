"""same.py recA recB: first frame, and how often, the two recordings differ (B may be a frame or two behind: best shift for each stretch)"""
import sys; sys.path[:0]=['tools']; import numpy as np
def load(n):
    b=open(f'{n}/rec.bin','rb').read(); p=0; m=np.zeros((601,128),np.uint8); H=[]
    while p+2<=len(b):
        k=int.from_bytes(b[p:p+2],'big')
        if p+2+130*k>len(b): break
        a=np.frombuffer(b,np.uint8,130*k,p+2).reshape(k,130); m[a[:,0].astype(int)*256+a[:,1]]=a[:,2:]; p+=2+130*k
        x=m[595,0:2].copy(); m[595,0:2]=0       # where the addition leaves the fade for the console
        H.append((hash(m[:512].tobytes()),hash(m[512:544].tobytes()),hash(m[544:576].tobytes()),hash(m[576:592].tobytes()),hash(m[592:596].tobytes()),hash(m[596:600].tobytes()))); m[595,0:2]=x
    return H
A,B=load(sys.argv[1]),load(sys.argv[2]); N=min(len(A),len(B)); 
for i,n in enumerate(('tiles','text','colours','sprites','state 200800','players')):
    d=[f for f in range(N) if A[f][i]!=B[f][i]]; e=[f for f in range(2,N-2) if all(A[f][i]!=B[f+s][i] for s in(-1,0,1))]
    print(n,'frames',N,'differ',len(d),d[:5],'even one frame off',len(e),e[:5])
