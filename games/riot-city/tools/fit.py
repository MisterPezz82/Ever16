"""Choose four 15-colour console palettes for every set of arcade palettes, weighted by what is seen on screen."""
import sys; sys.path.insert(0,'tools')
from capread import *
import multiprocessing as mp,pickle,json
P=open('build/prog.bin','rb').read()
L=lambda a:int.from_bytes(P[a:a+4],'big'); W=lambda a:int.from_bytes(P[a:a+2],'big')
def lab(c):           # c: 0..1 rgb
    c=np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)
    m=c@np.array([[.4122214708,.2119034982,.0883024619],[.5363325363,.6806995451,.2817188376],[.0514459929,.1073969566,.6299787005]])
    return np.cbrt(m)@np.array([[.2104542553,1.9779984951,.0259040371],[.793617785,-2.428592205,.7827717662],[-.0040720468,.4505937099,-.808675766]])
LV=np.array([0,52,87,116,144,172,206,255])/255     # the console's own output levels
MD=np.array([[r,g,b] for b in range(8) for g in range(8) for r in range(8)]); MDLAB=lab(LV[MD]); MDW=np.array([(b<<9)|(g<<5)|(r<<1) for r,g,b in MD])
def arclab(w): return lab(rgb(w)/31*0.98)
SCALE=np.array([1.,2.2,2.2])
def palset(b0,b1,script=-1):
    pal=np.zeros(2048,int); tab,pt=L(0x2800c),L(0x28008)
    for h,b in((0,b0),(1,b1)):
        for i in range(64):
            for k in range(8): pal[h*512+i*8+k]=W(pt+16*P[tab+64*b+i]+2*k)
    ev=[]
    if script>=0:
        a=L(L(0x28014)+4*script)
        while True:
            op=P[a]; a+=1
            if op==0: break
            if op==1:
                src=pt if P[a] else L(0x28010); s,d=P[a+1],P[a+2]; a+=3
                for k in range(8): pal[d*8+k]=W(src+16*s+2*k)
            elif op==2:
                t=P[a]; v=W(a+1); a+=3
                if t==0: pal[0:1024:8]=v
                elif t==1: x=pal[0:1024:8]; x[x==0]=v
                else:
                    d,n=P[a],P[a+1]; a+=2
                    for k in range(n+1): pal[(d+k)*8]=v
            else: ev.append(op); break
    st=L(0x2801c)
    for i in range(64):
        for k in range(16): pal[1024+i*16+k]=W(st+32*P[L(0x28018)+i]+2*k)
    return pal,ev
SPRP=palset(0,1,-1)[0][1024:]
SC8=palset(0,5,-1)[0][107*8:110*8]
def usage(job):
    n,sel=job; C=Cap(f'build/cap/{n}/cap.bin'); u={}
    for i in sel:
        c=C[i]
        if not c['w'][0x2dac]&0x20: continue
        # frame() wants files, so give it this capture
        o,inf=frame_of(c); pal0=c['pal'].copy(); pal0[1024:]=SPRP; 
        if c['scene']==8 and c['bank']==(0,5): pal0[107*8:110*8]=SC8
        key=(c['bank'],pal0[:1024].tobytes(),int(c['scene']) if n!='attract' or c['bank'][0]==0 and c['bank'][1]!=1 else 255)
        h=u.setdefault(key,[np.zeros(2048),np.zeros(1024),0,pal0])
        fgv=(inf['fp']!=0)&~inf['vis']&(inf['tp']==0); bgv=(inf['fp']==0)&~inf['vis']&(inf['tp']==0)
        h[0][:1024]+=np.bincount(inf['fg'][fgv],minlength=1024)[:1024]+np.bincount(inf['bg'][bgv],minlength=1024)[:1024]
        h[0][:1024]+=np.bincount(inf['tc'][inf['tp']!=0],minlength=1024)[:1024]
        h[0][1024:]+=np.bincount(inf['img'][inf['vis']],minlength=1024)[:1024]; h[2]+=1
    return n,u
import s16
def frame_of(c):
    s16_open=dict(textram=c['t'],tileram=c['tr'],paletteram=c['pal'],sprites=c['sp'])
    t=c['t']; r=lambda o:t[o//2]
    fg,fp,fpr=layer(T,c['tr'],r(0xe80),r(0xe98),r(0xe90),c['bank']); bg,bp,bpr=layer(T,c['tr'],r(0xe82),r(0xe9a),r(0xe92),c['bank'])
    Y,X=np.meshgrid(np.arange(224),np.arange(320)+192,indexing='ij'); w=t[(Y>>3)*64+(X>>3)]; w=np.where((w&0x7fff)==0x0201,0,w)
    tp=T[(w&0x1ff)+c['bank'][0]*4096,Y&7,X&7]; tc=((w>>9)&7)*8+tp
    pri=np.where(bpr==1,2,1); pri=np.where(fp!=0,np.where(fpr==1,4,2),pri); pri=np.where(tp!=0,np.where(w>>15&1,8,4),pri)
    img=np.full((224,320),-1); sp=np.zeros((224,320),int)
    for a in sprites(c): draw(img,sp,SP,a)
    vis=(img>=0)&((1<<sp)>pri); return None,dict(fg=fg,bg=bg,fp=fp,tp=tp,tc=tc,img=img,vis=vis)
def solve(args):
    name,pal,h,seed=args
    rng=np.random.default_rng(seed); al=arclab(pal)*SCALE; ml=MDLAB*SCALE
    D=((al[:,None]-ml[None])**2).sum(-1)              # 2048 x 512
    w=np.zeros(2048); w[:]=np.asarray(h)**0.7
    # groups: tile palettes 0-127 (8 entries), sprite palettes 128-191 (entries 1-14)
    G=[np.arange(64)]+[np.arange(p*8,p*8+8) for p in range(1,128)]+[1024+np.arange(p*16+1,p*16+15) for p in range(64)]
    act=[g for g in range(192) if not 1<=g<8 and w[G[g]].sum()>0]; best=None
    cost=np.array([w[G[g]].sum() for g in act])
    for trial in range(5):
        line={g:int(rng.integers(4)) for g in act}
        cols=[None]*4
        for it in range(14):
            for l in range(4):
                idx=np.concatenate([G[g] for g in act if line[g]==l] or [np.array([0])]); ww=w[idx]; d=D[idx]
                # greedy choice, then exchange
                cur=np.full(len(idx),1.0); ch=[]
                for k in range(15):
                    gain=(ww[:,None]*np.minimum(cur[:,None],d)).sum(0); b=int(gain.argmin()); ch.append(b); cur=np.minimum(cur,d[:,b])
                for r in range(3):
                    for k in range(15):
                        rest=[c for j,c in enumerate(ch) if j!=k]; cur=d[:,rest].min(1); ch[k]=int((ww[:,None]*np.minimum(cur[:,None],d)).sum(0).argmin())
                cols[l]=ch
            E=np.array([[(w[G[g]]*D[G[g]][:,cols[l]].min(1)).sum() for l in range(4)] for g in act]); new=E.argmin(1); moved=sum(line[g]!=new[i] for i,g in enumerate(act))
            for i,g in enumerate(act): line[g]=int(new[i])
            tot=E.min(1).sum()
            if best is None or tot<best[0]: best=(tot,[list(c) for c in cols],dict(line))
            if not moved: break
    tot,cols,line=best; lut=np.zeros(2048,int); ln=np.zeros(192,int)
    for g in range(192):
        if 1<=g<8: ln[g]=ln[0]; continue
        e=[D[G[g]][:,cols[l]].min(1).sum() for l in range(4)]; l=line.get(g,int(np.argmin(e))); ln[g]=l; lut[G[g]]=D[G[g]][:,cols[l]].argmin(1)+1
    xl=[];xt=[]
    for p in range(64,69):
        d=((arclab(np.array([W(L(0x2801c)+32*p+2*k) for k in range(16)]))*SCALE)[:,None]-ml[None])**2; d=d.sum(-1); e=[d[1:15][:,cols[l]].min(1).sum() for l in range(4)]; l=int(np.argmin(e)); xl.append(l); q=d[:,cols[l]].argmin(1)+1; xt.append(q)
    return name,dict(xline=xl,xlut=np.array(xt),cols=[[int(MDW[c]) for c in cl] for cl in cols],lut=lut,line=ln,err=float(np.sqrt(tot/w.sum())),act=len(act))
if __name__=='__main__':
    jobs=[]
    for n in list(range(18))+['attract']:
        N=Cap(f'build/cap/{n}/cap.bin').n; idx=list(range(0,N,5 if n!='attract' else 2)); jobs+=[(n,idx[i::2]) for i in range(2)]
    with mp.Pool(20) as pool:
        U={}
        for n,u in pool.imap_unordered(usage,jobs):
            for k,v in u.items():
                if k in U: U[k][0]+=v[0]; U[k][2]+=v[2]
                else: U[k]=v
        # palette sets that the captures did not reach
        extra=[(0,1,-1),(0,3,10),(0,1,13),(0,1,0)]+[(P[L(L(0x28034)+4*s)],P[L(L(0x28034)+4*s)+1],(lambda q:-1 if q==0xffff else q)(W(L(L(0x28034)+4*s)+2))) for s in range(18)]
        glob=sum(v[0]/max(v[2],1) for v in U.values())/len(U); have={k[1] for k in U}
        for e in extra:
            p,ev=palset(*e); b=p[:1024].astype(np.int64).tobytes()
            hit=[k for k in U if np.array_equal(np.frombuffer(k[1],U[k][3].dtype)[:1024],p[:1024])]; print(e,'seen' if hit else 'NOT SEEN',ev)
            if not hit: U[(e[:2],p[:1024].astype(np.int32).tobytes(),255)]=[np.concatenate([np.full(1024,20.)+glob[:1024],glob[1024:]]),0,1,p.astype(np.int32)]
        todo=[]
        for i,(k,v) in enumerate(U.items()):
            h=v[0]/max(v[2],1); h[1024:]+=0.05*glob[1024:]; h[:64]+=0.3*glob[:64]; todo.append((i,v[3],h,i))
        keys=list(U); R={}
        for i,r in pool.imap_unordered(solve,todo): R[i]=r
    out=[dict(scene=keys[i][2],bank=[int(x) for x in keys[i][0]],pal=U[keys[i]][3],n=U[keys[i]][2],**R[i]) for i in range(len(keys))]
    pickle.dump(out,open('build/fit.pkl','wb'))
    for i,o in enumerate(out): print(i,o['bank'],o['scene'],'captures',o['n'],'active',o['act'],'err %.4f'%o['err'])
