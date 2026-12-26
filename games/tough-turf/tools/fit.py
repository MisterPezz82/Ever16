"""Console colours for every arcade screen: python tools/fit.py TRIALS   (needs build/usage.pkl; writes build/fit.pkl)"""
import sys; sys.path[:0]=['tools']
import numpy as np,pickle,subprocess,struct,collections
from concurrent.futures import ThreadPoolExecutor
from usage import NAMES
from s16 import rgb
LV=np.array([0,52,87,116,144,172,206,255])/255     # the console's own output levels
MD=np.array([[r,g,b] for b in range(8) for g in range(8) for r in range(8)]); MDW=np.array([(b<<9)|(g<<5)|(r<<1) for r,g,b in MD]); SCALE=np.array([1.,2.2,2.2])
def lin(c): return np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)
def lab_lin(m):
    m=m@np.array([[.4122214708,.2119034982,.0883024619],[.5363325363,.6806995451,.2817188376],[.0514459929,.1073969566,.6299787005]]); return np.cbrt(m)@np.array([[.2104542553,1.9779984951,.0259040371],[.793617785,-2.428592205,.7827717662],[-.0040720468,.4505937099,-.808675766]])
def arclab(w): return lab_lin(lin(rgb(np.asarray(w))/31*0.98))*SCALE
_li=lin(LV[MD]); _ml=lab_lin(_li); MIX=lab_lin((_li[:,None]+_li[None])/2)*SCALE; _d=_ml[:,None]-_ml[None]
PEN=_d[...,0]**2+0.35*(_d[...,1]**2+_d[...,2]**2); PEN[np.abs(_d[...,0])>0.2]=1e9; PEN[np.sqrt((_d[...,1:]**2).sum(-1))>0.16]=1e9; np.fill_diagonal(PEN,0)
BOOST={0:{59:3,26:4,57:4,30:8},8:{83:8,84:6,103:4,124:25,75:8,76:8,86:8},9:{30:4,32:12,29:2},4:{93:4,112:4,111:2,83:2},5:{98:3,24:2},6:{82:3,56:2},14:{98:3},15:{82:2}}       # what came out worst (study/worst.py) counts for more
# stage 5: a conveyor belt and the molten metal, whose colours go round all the time. Each has a place of its own in the console's palette, which is all that has to change
LIVE={4:[[713,593],[714,594],[715,595],[716,596],[754],[755],[756],[758]]}
STILL={4:[362,467,531,627,745,746,747,748,750,753,757,763,774,779]}       # these flicker by a hair or on a few dots: left as they are
STILL[13]=STILL[4]+[e for v in LIVE[4] for e in v]
ALONE={8:0.1}       # the ending: no fighters and hardly any letters, so what other scenes show counts this much less here
SOFT={0:[242,243],9:[242,243]}       # warm greys and creams that may blend sooner than the rest: the doors of stage 1
NF=len(NAMES); LAM,MU=0.15,2.5; MUS={}      # MUS: another MU for a scene
def contents(U):
    """the game puts its sprite palettes in any free place, so they are told apart by what is in them: all it was seen to use, and all its program points at"""
    P=open('build/prog.bin','rb').read(); C=collections.OrderedDict(); G=collections.Counter()
    for f,L in U.items():
        for p,h,_ in L:
            for k in np.nonzero(h[1024:2032].reshape(63,16)[:,1:15].sum(1))[0]: G[p[1025+k*16:1039+k*16].astype('>u2').tobytes()]+=float(h[1025+k*16:1039+k*16].sum())/len(L)/len(U)
    for c in list(G)+[P[v:v+28] for v in range(0x150b8,0x15678,32)]: C.setdefault(c,len(C))       # the program's own table
    return C,G
def chash(c):
    h=0
    for i in range(0,28,2): h=(((h<<3)|(h>>13))+(c[i]<<8|c[i+1]))&0xffff
    return h
def slots(e): return 0 if e<64 else e//8 if e<1024 else 128+(e-1024)//16
def moving(f,L):
    """colours that keep changing: [(use, entries)], those that always change together share a place"""
    seq=collections.defaultdict(list)
    for p,h,(n,i) in L: seq[n].append((i,p))
    P=[np.array([p for _,p in sorted(s,key=lambda x:x[0])]) for s in seq.values()]; ch=sum((p[1:]!=p[:-1]).sum(0) for p in P); H=sum(h for _,h,_ in L)/len(L)
    A=np.concatenate(P); T=collections.defaultdict(list)
    for e in [x for x in np.nonzero(ch>0.2*len(L))[0] if 64<=x<1024 and H[x]>8]: T[A[:,e].tobytes()].append(int(e))
    r=sorted(((float(H[v].sum()),v) for v in T.values()),reverse=True); return [x for x in r if x[0]>0]
def job(f,L,glob,CO,GC,boost={}):
    M=moving(f,L); live=LIVE.get(f,[]); late=STILL.get(f,[])
    both=set()
    skip={e for v in live for e in v}; forced={slots(e) for e in skip}; assert 0 not in forced,(NAMES[f],live)
    W=[collections.Counter() for _ in range(192)]; n=len(L)
    use=L[::max(1,len(L)//400)]; S=collections.defaultdict(collections.Counter)
    for p,h,_ in use:
        for e in np.nonzero(h[:1024])[0]: W[slots(e)][(int(e),int(p[e])&0x7fff)]+=h[e]/len(use)
        for k in np.nonzero(h[1024:2032].reshape(63,16)[:,1:15].sum(1))[0]:
            c=1000+CO[p[1025+k*16:1039+k*16].astype('>u2').tobytes()]
            for e in range(1025+k*16,1039+k*16):
                if h[e]: S[c][(e%16,int(p[e])&0x7fff)]+=h[e]/len(use)
    full=[p for p,_,_ in L if (p[64:1024]&0xfff!=0).mean()>0.6]; ref=collections.Counter(p.tobytes() for p in (full if len(full)>20 else [p for p,_,_ in L])).most_common(1)[0][0];      # not one from before the scenery's colours are there
    ref=np.frombuffer(ref,np.uint16).astype(int)
    for c,w in GC.items():
        for i in range(14): S[1000+CO[c]][(i+1,(c[2*i]<<8|c[2*i+1])&0x7fff)]+=0.05*w/14*ALONE.get(f,1)
    for e in range(64): W[0][(e,int(ref[e])&0x7fff)]+=0.3*glob[e]*ALONE.get(f,1)
    if f in MUS:
        for k in W[12]:
            if k[0]==96: W[12][k]*=4
    G=[]
    for g in range(192):
        c=collections.Counter()
        for (e,v),w in W[g].items():
            if e in skip or (e>=1024 and e%16 in(0,15)): continue
            c[v]+=w
        if g in forced or c: G.append((g,3 if g in forced else -1,[(v,w*boost.get(g,1)) for v,w in list(c.items())[:400]]))
    for g,q in sorted(S.items()):
        c=collections.Counter()
        for (_,v),w in q.items(): c[v]+=w
        G.append((g,-1,[(v,w*boost.get(g,1)) for v,w in c.items()]))
    return dict(f=f,G=G,live=live,late=late,early=both,ref=ref,dropped=[(round(u),len(v)) for u,v in M if not set(v)&({e for g in live for e in g}|set(late))])
def run(a): return subprocess.run(['wsl','-e','build/solve','build/solve.bin',*map(str,a)],capture_output=True,text=True).stdout
def finish(o,cols,glines,lam,CO):
    MU=MUS.get(o['f'],globals()['MU'])
    """lookups for four lines of colours: low 4 bits for one dot, high 4 bits for its neighbour"""
    ij=[(i,j) for i in range(15) for j in range(i,15)]; NL=len(o['live']); allc=np.arange(4096); al=arclab((allc)|0x0000); lo=arclab(allc); hi=arclab(allc|0x7000); mid=(lo+hi)/2
    def best(t,l,u):
        k=[(i,j) for i,j in ij if l<3 or j<15-NL]; a=np.array([cols[l][i] for i,_ in k]); b=np.array([cols[l][j] for _,j in k]); p=np.where(a==b,0,1e9 if lam<0 else PEN[a,b]*lam)*u
        d=((t[:,None]-MIX[a,b][None])**2).sum(-1)+p; q=d.argmin(1); return np.array([(k[x][0]+1)|(k[x][1]+1)<<4 for x in q]),d[np.arange(len(t)),q]
    amap=np.array([best(mid,l,MU)[0] for l in range(4)],np.uint8)
    if o['f']==8:       # behind the credits the picture is in greys: one flat grey for each, or lines next to each other blend differently and it shows as chequered blocks
        gr=[[i for i in range(15) if len(set(MD[cols[l][i]].tolist()))==1] for l in range(4)]
        for l in range(4):
            for w in range(16):
                if len(gr[l])>3: i=min(gr[l],key=lambda i:((mid[w*0x111]-MIX[cols[l][i],cols[l][i]])**2).sum()); amap[l,w*0x111]=(i+1)*17
    t=arclab(o['ref']&0x7fff); lut=np.zeros(2048,int); line=np.zeros(192,int); known={g:l for (g,_,_),l in zip(o['G'],glines)}
    C=np.zeros((4,2048)); B=np.zeros((4,2048),int)
    for l in range(4): B[l,:1024],C[l,:1024]=best(t[:1024],l,MU); B[l,1024:],C[l,1024:]=best(t[1024:],l,1.)
    cl_=np.array([known.get(1000+k,-1) for k in range(len(CO))])
    for c,k in CO.items():
        if cl_[k]<0: t2=arclab(np.frombuffer(c,'>u2').astype(int)&0x7fff); cl_[k]=min(range(4),key=lambda l:best(t2,l,1.)[1].sum())
    for g in range(128,191):
        c=(o['ref'][1025+(g-128)*16:1039+(g-128)*16]).astype('>u2').tobytes()
        if c in CO: known[g]=int(cl_[CO[c]])
    for g in range(192):
        ix=np.arange(64) if g==0 else np.arange(g*8,g*8+8) if g<128 else 1024+(g-128)*16+np.arange(1,15)
        if 1<=g<8: line[g]=line[0]; continue
        l=known.get(g,int(C[:,ix].sum(1).argmin())); line[g]=l; lut[ix]=B[l,ix]
    if lam>0:
        for e in SOFT.get(o['f'],()): lut[e]=best(t[e:e+1],int(line[slots(e)]),MU*0.2)[0][0]
    if o['f']==8:
        for e in range(64,1024):
            w=int(o['ref'][e])&0xfff
            if w%0x111==0: lut[e]=amap[int(line[slots(e)]),w]
    for k,v in enumerate(o['live']):
        for e in v: lut[e]=(15-k)*17
    blk=[min(range(15),key=lambda i:_ml[cl[i]][0]) for cl in cols]; line[191]=min(range(4),key=lambda l:_ml[cols[l][blk[l]]][0]); shadow=blk[line[191]]+1       # shadows: every other dot black
    return dict(shadow=shadow,cols=[[int(MDW[c]) for c in cl] for cl in cols],line=line,lut=lut,map=amap,cline=cl_.tolist())
if __name__=='__main__':
    U=pickle.load(open('build/usage.pkl','rb')); tr=int(sys.argv[1]); mean={f:sum(h for _,h,_ in L)/len(L) for f,L in U.items()}; glob=sum(mean.values())/len(mean)
    CO,GC=contents(U); assert len({chash(c) for c in CO})==len(CO); print('sprite palettes',len(CO),'seen',len(GC)); J=[job(f,U[f],glob,CO,GC,BOOST.get(f,{})) for f in range(NF)]; first=len(J); K={f:first+k for k,f in enumerate(sorted(BOOST))}; J+=[job(f,U[f],glob,CO,GC) for f in K]      # K: the same without the extra weight, for plain colours
    for o in J[:NF]: print(NAMES[o['f']],'groups',len(o['G']),'colours',sum(len(g[2]) for g in o['G']),'live',[len(v) for v in o['live']],'left out',o['dropped'][:8])
    s=lambda x:np.asarray(x,'<f4').tobytes(); body=[]
    for o in J:
        b=struct.pack('<ii',len(o['G']),len(o['live']))+b''.join(struct.pack('<ii',len(c),fl) for _,fl,c in o['G'])
        for g,_,c in o['G']:
            if c: t=arclab([v for v,_ in c]); b+=s(np.concatenate([t,np.array([w for _,w in c])[:,None]**0.7,np.full((len(c),1),float(g<128))],1))
        body.append(b)
    head=s(np.concatenate([MIX,PEN[...,None]],-1)); off=len(head)+4*len(J); offs=[]
    for b in body: offs.append(off); off+=len(b)
    open('build/solve.bin','wb').write(head+struct.pack('<%di'%len(J),*offs)+b''.join(body))
    subprocess.run(['wsl','-e','gcc','-O3','-march=native','-ffast-math','-o','build/solve','tools/solve.c','-lm'],check=True)
    A=[(i,tr*5 if i in BOOST else tr,LAM,MUS.get(i,MU)) for i in range(NF)]+[(K.get(i,i),tr,-1,1) for i in range(NF)]
    with ThreadPoolExecutor(7) as ex: R=list(ex.map(run,A))
    out=[]
    for (i,_,lam,_),r in zip(A,R):
        v=r.split(); cols=np.array(v[1:61],int).reshape(4,15).tolist(); out.append(dict(name=NAMES[i%NF],live=J[i]['live'],late=J[i]['late'],early=J[i]['early'],ref=J[i]['ref'],err=float(v[0])**.5,**finish(J[i],cols,[int(x) for x in v[61:]],lam,CO)))
    pickle.dump(out,open('build/fit.pkl','wb')); pickle.dump(list(CO),open('build/contents.pkl','wb')); print('blended',' '.join('%s %.3f'%(o['name'],o['err']) for o in out[:NF])); print('plain  ',' '.join('%s %.3f'%(o['name'],o['err']) for o in out[NF:]))
