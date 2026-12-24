"""Console colours for every arcade screen: python tools/fit2.py usage | solve LAMBDA TRIALS out.pkl [BACKGROUND: times the penalty there]"""
import sys; sys.path[:0]=['tools','study']
import fit as F0
from fit import *
import subprocess,os
OLD='../RiotCity-0.1-lab/build/cap'
def lin(c): return np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)
def lab_lin(m): 
    m=m@np.array([[.4122214708,.2119034982,.0883024619],[.5363325363,.6806995451,.2817188376],[.0514459929,.1073969566,.6299787005]]); return np.cbrt(m)@np.array([[.2104542553,1.9779984951,.0259040371],[.793617785,-2.428592205,.7827717662],[-.0040720468,.4505937099,-.808675766]])
def usage(job):
    path,n,sel=job; C=Cap(path); u={}
    for i in sel:
        c=C[i]
        if not c['w'][0x2dac]&0x20: continue
        t=c['t']; Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); hide=(t[(Y>>3)*64+(X>>3)]&0x7fff)==0x201
        o,inf=frame_of(c); pal0=c['pal'].copy(); pal0[1024:]=SPRP
        if c['scene']==8 and c['bank']==(0,5): pal0[107*8:110*8]=SC8
        sc=int(c['scene']) if c['bank'][1]!=1 or n.isdigit() else 255
        if c['bank'][0]!=0: sc=255
        h=u.setdefault((c['bank'],pal0[:1024].tobytes(),sc),[np.zeros(2048),np.zeros(1024),0,pal0,[]]); ok=~hide
        fgv=(inf['fp']!=0)&~inf['vis']&(inf['tp']==0)&ok; bgv=(inf['fp']==0)&~inf['vis']&(inf['tp']==0)&ok
        h[0][:1024]+=np.bincount(inf['fg'][fgv],minlength=1024)[:1024]+np.bincount(inf['bg'][bgv],minlength=1024)[:1024]+np.bincount(inf['tc'][(inf['tp']!=0)&ok],minlength=1024)[:1024]
        h[0][1024:]+=np.bincount(inf['img'][inf['vis']&ok],minlength=1024)[:1024]; h[2]+=1; h[4].append((path,i))
    return u
def do_usage():
    jobs=[]
    for n in [str(i) for i in range(18)]+['attract','die']:
        p=f'{OLD}/{n}/cap.bin'; N=Cap(p).n; idx=list(range(0,N,5 if n not in('attract','die') else 2)); jobs+=[(p,n,idx[i::4]) for i in range(4)]
    for n in('attract','st1'):
        p=f'build/arc/{n}/cap.bin'; N=Cap(p).n; idx=list(range(0,N,2)); jobs+=[(p,n,idx[i::4]) for i in range(4)]
    U={}
    with mp.Pool(16) as pool:
        for u in pool.imap_unordered(usage,jobs):
            for k,v in u.items():
                if k in U: U[k][0]+=v[0]; U[k][2]+=v[2]; U[k][4]+=v[4]
                else: U[k]=v
    extra=[(0,1,-1),(0,3,10),(0,1,13),(0,1,0)]+[(P[L(L(0x28034)+4*s)],P[L(L(0x28034)+4*s)+1],(lambda q:-1 if q==0xffff else q)(W(L(L(0x28034)+4*s)+2))) for s in range(18)]
    glob=sum(v[0]/max(v[2],1) for v in U.values())/len(U)
    for e in extra:
        p,ev=palset(*e); hit=[k for k in U if np.array_equal(U[k][3][:1024],p[:1024])]
        if not hit: print(e,'NOT SEEN'); U[(e[:2],p[:1024].astype(np.int32).tobytes(),255)]=[np.concatenate([np.full(1024,20.)+glob[:1024],glob[1024:]]),0,1,p.astype(np.int32),[]]
    out=[]
    for k,v in U.items():
        h=v[0]/max(v[2],1); h[1024:]+=0.05*glob[1024:]; h[:64]+=0.3*glob[:64]; out.append(dict(scene=k[2],bank=[int(x) for x in k[0]],pal=v[3],h=h,n=v[2],where=v[4]))
    out.sort(key=lambda o:(o['scene'],o['bank'])); pickle.dump(out,open('build/usage.pkl','wb'))
    for i,o in enumerate(out): print(i,o['scene'],o['bank'],o['n'],o['where'][:1])
def tables():
    li=lin(LV[MD]); ml=lab_lin(li); mix=lab_lin((li[:,None]+li[None])/2); d=ml[:,None]-ml[None]
    pen=d[...,0]**2+0.35*(d[...,1]**2+d[...,2]**2); pen[np.abs(d[...,0])>0.2]=1e9; pen[np.sqrt((d[...,1:]**2).sum(-1))>0.16]=1e9; np.fill_diagonal(pen,0)
    return ml*SCALE,mix*SCALE,pen
def targets(o):
    x=np.concatenate([[W(L(0x2801c)+32*p+2*k) for k in range(16)] for p in range(64,69)]); return np.concatenate([arclab(o['pal']),arclab(x)])*SCALE
def finish(o,cols,mix,pen,lam,mu=1):
    """the lookups and lines for four lines of colours"""
    t=targets(o); w=np.concatenate([o['h']**0.7,np.zeros(80)]); u=np.where(np.arange(len(t))<1024,mu,1.)[:,None]; C=np.zeros((4,len(t))); AB=np.zeros((4,len(t)),int)
    ij=[(i,j) for i in range(15) for j in range(i,15)]
    for l in range(4):
        a=np.array([cols[l][i] for i,_ in ij]); b=np.array([cols[l][j] for _,j in ij]); p=np.where(a==b,0,1e9 if lam<0 else pen[a,b]*lam)
        c=((t[:,None]-mix[a,b][None])**2).sum(-1)+p[None]*u; k=c.argmin(1); C[l]=c[np.arange(len(t)),k]; AB[l]=[(ij[x][0]+1)|(ij[x][1]+1)<<4 for x in k]
    lut=np.zeros(2048,int); ln=np.zeros(192,int); xl=[]; xt=[]
    for g in range(192):
        ix=np.arange(64) if g==0 else np.arange(g*8,g*8+8) if g<128 else 1024+np.arange((g-128)*16+1,(g-128)*16+15)
        if 1<=g<8: ln[g]=ln[0]; continue
        ww=w[ix] if w[ix].sum()>0 else np.ones(len(ix)); l=int((C[:,ix]*ww).sum(1).argmin()); ln[g]=l; lut[ix]=AB[l][ix]
    for p in range(5): ix=2048+p*16+np.arange(16); l=int(C[:,ix[1:15]].sum(1).argmin()); xl.append(l); xt.append(AB[l][ix])
    return dict(line=ln,lut=lut,xline=xl,xlut=np.array(xt),cols=[[int(MDW[c]) for c in cl] for cl in cols])
def run(a): return a[0],subprocess.run(['wsl','-e','build/solve','build/solve.bin',str(a[0]),str(a[1]),str(BLACK),str(a[2]),str(a[3])],capture_output=True,text=True).stdout
BLACK=int(np.where((MD==0).all(1))[0][0])
if __name__=='__main__':
    if sys.argv[1]=='usage': do_usage(); sys.exit()
    lam,tr,dst=float(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; mu=float(sys.argv[5]) if len(sys.argv)>5 else 1.; U=pickle.load(open('build/usage.pkl','rb')); ml,mix,pen=tables(); s=lambda x:np.asarray(x,'<f4').tobytes()
    open('build/solve.bin','wb').write(s(np.concatenate([mix,pen[...,None]],-1))+b''.join(s(targets(o))+s(np.concatenate([o['h']**0.7,np.zeros(80)])) for o in U))
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(18) as ex: R=dict(ex.map(run,[(i,tr,lam,mu) for i in range(len(U))]))
    out=[]
    for i,o in enumerate(U):
        v=R[i].split(); cols=np.array(v[1:],int).reshape(4,15).tolist(); out.append(dict(o,err=float(v[0])**.5,**finish(o,cols,mix,pen,lam,mu)))
    pickle.dump(out,open(dst,'wb')); print(dst,'mean err %.4f'%np.mean([o['err'] for o in out]),' '.join('%.3f'%o['err'] for o in out))
