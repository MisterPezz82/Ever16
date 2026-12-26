# the whole board's output against MAME's, with music and speech together
import numpy as np,wave,sys
s=sys.argv[1]; skip=float(sys.argv[2]); w=wave.open('build/snd/%s/a.wav'%s); W=np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,2)[:,0].astype(float); r=np.fromfile('build/snd/%s/board_%s.raw'%(s,sys.argv[2]),np.int16)[:-5]; r=r[:len(r)//3*3].reshape(-1,3)[:,2].astype(float)
print(s,'peak',np.abs(r).max(),'rms',round(r.std())); b0=int(skip*62500); H=6250; out=[]
E=[0,250,500,1000,2000,4000,8000]
def sp(x): f=np.abs(np.fft.rfft((x-x.mean())*np.hanning(len(x))))**2; hz=np.arange(len(f))*62500/len(x); return np.array([10*np.log10(f[(hz>=E[i])&(hz<E[i+1])].sum()+1) for i in range(6)])
D=[]
for i in range(12500,len(r)-62500//4,62500//4):
    x=r[i:i+15625]; y=W[b0+i:b0+i+15625]
    if y.std()>20: D.append(sp(x)-sp(y))
D=np.array(D); print('level against MAME by band (dB), average',D.mean(0).round(1),'spread',D.std(0).round(1))
