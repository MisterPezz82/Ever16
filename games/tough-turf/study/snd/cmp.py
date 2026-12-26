import numpy as np,wave,sys
def wav(s):
    w=wave.open('build/snd/%s/a.wav'%s); assert w.getframerate()==62500; return np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,2)[:,0].astype(float)
t0=5.0
for s in ('0','8','13'):
    W=wav(s); q=np.fromfile('build/snd/%s/opm.raw'%s,np.int16).reshape(-1,2).astype(float); m=q.sum(1); n=len(m); base=int(t0*62500)
    a=np.nonzero(np.abs(m)>50)[0]; 
    if len(a)==0: print(s,'silent'); continue
    # find the delay on a loud second, then judge second by second
    k=a[0]+62500; seg=m[k:k+32768]; ref=W[base+k-4000:base+k+32768+4000]; c=np.correlate(ref-ref.mean(),seg-seg.mean(),'valid') if 0 else np.fft.irfft(np.fft.rfft(ref-ref.mean(),1<<17)*np.conj(np.fft.rfft(seg-seg.mean(),1<<17)))[:8001]; d=int(np.argmax(c))-4000
    out=[]
    for i in range(0,n-62500,31250):
        x=m[i:i+31250]; y=W[base+i+d:base+i+d+31250]
        if len(y)<31250 or x.std()<30: out.append('  -  '); continue
        g=(x@y)/(x@x); out.append('%.4f/%.3f'%(np.corrcoef(x,y)[0,1],g))
    print(s,'delay',d,'same/gain each half second:',' '.join(out))
