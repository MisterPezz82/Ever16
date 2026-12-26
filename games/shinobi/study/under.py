"""under.py: what lies under each change of scene (build/dissolve.pkl over all recordings): scrolls of the two layers, and cells of the front layer: empty, solid, with holes over an empty or a full back cell"""
import sys; sys.path[:0]=['tools','study']; from need import *; import collections,pickle
O0=np.array([(T[i]!=0).sum() for i in range(8192)])
def cells(c,l):
    t=c['t']; page,sx,sy=(int(t[(a+2*l)//2]) for a in(0xe80,0xe98,0xe90)); x0=(0xc0-sx)&0x3ff; Y=(((sy>>3)+np.arange(29))&63)[:,None]; X=(((x0>>3)+np.arange(41))&127)[None]
    pg=(page>>(4*((Y>>5)*2+(X>>6))))&15; return c['tr'][pg*2048+(Y&31)*64+(X&63)],x0,sy&511
def job(a):
    n,F=a; r=Rec(n); out=[]
    for f0,f1,d in F:
        S=set(); st=None; ch=0; big=[0]*6; last=None; ks=set()
        while r.f<f1 and r.step():
            if r.f<f0: continue
            c=r.get(); f,x0,y0=cells(c,0); b,x1,y1=cells(c,1); ks.add(key(c)); S.add((x0&7,y0&7,x1&7,y1&7,)); 
            if last is not None: ch+=int((f!=last[0]).sum()+(b!=last[1]).sum()>0); 
            if last is not None and (x0,y0,x1,y1)!=last[2]: ch+=1000
            last=(f,b,(x0,y0,x1,y1)); of,ob=O0[f&0x1fff],O0[b&0x1fff]; q=[(of==0).sum(),(of==64).sum(),((of>0)&(of<64)&(ob==0)).sum(),((of>0)&(of<64)&(ob>0)).sum(),len(np.unique(f[(of>0)&(of<64)&(ob>0)])),((f>>15)&(of>0)).sum()]
            if q[1]+q[2]+q[3]>big[1]+big[2]+big[3]: big=[int(v) for v in q]
        out.append((sorted(map(str,ks)),n,f0,d,sorted(S)[:3],ch,big))
    return out
if __name__=='__main__':
    D=pickle.load(open('build/dissolve.pkl','rb')); J=collections.defaultdict(list)
    for d in D: J[d['rec']].append((d['f'],d['last'],'in' if (d['start']>0).sum() else 'out'))
    with mp.Pool(3) as p: R=[x for o in p.imap(job,J.items()) for x in o]
    seen=collections.Counter()
    for x in sorted(R,key=lambda x:(x[0],x[3])):
        k=(tuple(x[0]),x[3],x[6][1]//100); seen[k]+=1
        if seen[k]==1: print(x)
