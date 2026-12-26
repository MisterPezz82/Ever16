"""refit.py TRIALS scene ...: new colours for these scenes only (0 stage 1 ... 8 ending, 9 title 1 ...), into build/fit.pkl; every other scene stays as it is. Needs the same build/usage.pkl"""
import sys; sys.path[:0]=['tools']; from fit import *
if __name__=='__main__':
    tr=int(sys.argv[1]); SC=[int(x) for x in sys.argv[2:]]; U=pickle.load(open('build/usage.pkl','rb')); mean={f:sum(h for _,h,_ in L)/len(L) for f,L in U.items()}; glob=sum(mean.values())/len(mean)
    CO,GC=contents(U); assert list(CO)==pickle.load(open('build/contents.pkl','rb')); F=pickle.load(open('build/fit.pkl','rb'))
    J=[job(f,U[f],glob,CO,GC,BOOST.get(f,{})) for f in SC]+[job(f,U[f],glob,CO,GC) for f in SC]
    s=lambda x:np.asarray(x,'<f4').tobytes(); body=[]
    for o in J:
        b=struct.pack('<ii',len(o['G']),len(o['live']))+b''.join(struct.pack('<ii',len(c),fl) for _,fl,c in o['G'])
        for g,_,c in o['G']:
            if c: t=arclab([v for v,_ in c]); b+=s(np.concatenate([t,np.array([w for _,w in c])[:,None]**0.7,np.full((len(c),1),float(g<128))],1))
        body.append(b)
    head=s(np.concatenate([MIX,PEN[...,None]],-1)); off=len(head)+4*len(J); offs=[]
    for b in body: offs.append(off); off+=len(b)
    open('build/solve.bin','wb').write(head+struct.pack('<%di'%len(J),*offs)+b''.join(body)); subprocess.run(['wsl','-e','gcc','-O3','-march=native','-ffast-math','-o','build/solve','tools/solve.c','-lm'],check=True)
    n=len(SC); A=[(i,tr*3,LAM,MU) for i in range(n)]+[(n+i,tr,-1,1) for i in range(n)]
    with ThreadPoolExecutor(3) as ex: R=list(ex.map(run,A))
    for (i,_,lam,_),r in zip(A,R):
        v=r.split(); cols=np.array(v[1:61],int).reshape(4,15).tolist(); f=SC[i%n]; F[f+(0 if i<n else NF)]=dict(name=NAMES[f],live=J[i]['live'],late=J[i]['late'],early=J[i]['early'],ref=J[i]['ref'],err=float(v[0])**.5,**finish(J[i],cols,[int(x) for x in v[61:]],lam,CO)); print(NAMES[f],'plain' if i>=n else 'blended','%.4f'%float(v[0])**1 if 0 else round(float(v[0])**.5,4))
    pickle.dump(F,open('build/fit.pkl','wb'))
