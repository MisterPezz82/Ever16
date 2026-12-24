"""addfit.py SCENE TRIALS rec...: console colours for one more scene, put behind the others in build/fit.pkl, which stay as they are"""
import sys; sys.path[:0]=['tools','study']
import fit,pickle,subprocess,struct,collections; import numpy as np; from fit import *; from recs import *; from need import key
if __name__=='__main__':
    S,tr=int(sys.argv[1]),int(sys.argv[2]); L=[]
    for n in sys.argv[3:]:
        r=Rec(n)
        while r.f<2600 and r.to(r.f+4):
            c=r.get()
            if not int(c['w'][0x10])&0x20 or key(c)!=S: continue
            i,d=frame(c); i=np.where(d['sh'],0,i); L.append((c['pal'].astype(np.uint16),np.bincount(i.ravel(),minlength=2048)[:2048].astype(np.uint32),(n,r.f)))
    print('pictures',len(L)); F=pickle.load(open('build/fit.pkl','rb')); N=len(F)//2; F=F[:N][:S]+F[N:][:S]; N=S
    CO=collections.OrderedDict((c,k) for k,c in enumerate(pickle.load(open('build/contents.pkl','rb')))); G=collections.Counter(); H=sum(h for _,h,_ in L)/len(L)
    o=job(S,L,H,CO,G); print('groups',len(o['G']),'live',o['live'])
    s=lambda x:np.asarray(x,'<f4').tobytes(); b=struct.pack('<ii',len(o['G']),len(o['live']))+b''.join(struct.pack('<ii',len(c),fl) for _,fl,c in o['G'])
    for g,_,c in o['G']:
        if c: t=arclab([v for v,_ in c]); b+=s(np.concatenate([t,np.array([w for _,w in c])[:,None]**0.7,np.full((len(c),1),float(g<128))],1))
    head=s(np.concatenate([MIX,PEN[...,None]],-1)); open('build/solve.bin','wb').write(head+struct.pack('<i',len(head)+4)+b)
    subprocess.run(['wsl','-e','gcc','-O3','-march=native','-ffast-math','-o','build/solve','tools/solve.c','-lm'],check=True); R=[]
    for lam in (-1,-1):      # few enough colours for four lines: nothing to blend
        v=run((0,tr,lam,MU if lam>0 else 1)).split(); cols=np.array(v[1:61],int).reshape(4,15).tolist(); R.append(dict(name='scene %d'%S,live=o['live'],late=o['late'],early=o['early'],ref=o['ref'],err=float(v[0])**.5,**finish(o,cols,[int(x) for x in v[61:]],lam,CO))); print('error %.3f'%R[-1]['err'])
    pickle.dump(F[:N]+R[:1]+F[N:]+R[1:],open('build/fit.pkl','wb'))
