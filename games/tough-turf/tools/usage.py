"""What each scene shows on screen, for the console colours: build/usage.pkl {scene: [(palette, dots of each colour, (recording, frame))]}"""
import sys; sys.path[:0]=['tools','study']
from need import key; from scenes import ALL; from recs import *; import pickle,collections,multiprocessing as mp
NAMES=['stage %d'%i for i in range(1,9)]+['ending']+['title %d'%i for i in range(1,9)]+['title end']
def titles():
    """the text and its colours of the title and of the ranking. Either comes up over the last picture of any stage, so they are laid over pictures of all of them"""
    r=Rec('demo'); o=[]
    for f in(2300,1950): r.to(f) if f>r.f else (r.__init__('demo'),r.to(f)); c=r.get(); o.append((c['t'][:2048-128].copy(),c['pal'][:64].copy()))
    o[1][1][56:]=o[0][1][56:]; return o      # the ranking does not use the logo's colours
def job(n):
    r=Rec(n); O=collections.defaultdict(list); tt=titles(); k=0
    def put(c): i,d=frame(c); i=np.where(d['sh'],0,i); O[key(c)].append((c['pal'].astype(np.uint16),np.bincount(i.ravel(),minlength=2048)[:2048].astype(np.uint32),(n,r.f)))
    while r.to(r.f+(7 if n in('s7','o7') else 11)):
        c=r.get()
        if not c['o']&0x20: continue
        put(c); k+=1
        if k%12==0 and (key(c)<9 or int(c['w'][2])&0xff):
            for t,p in tt: e=dict(c); e['t']=c['t'].copy(); e['t'][:len(t)]=t; e['pal']=c['pal'].copy(); e['pal'][:64]=p; put(e)
    return dict(O)
if __name__=='__main__':
    U=collections.defaultdict(list)
    with mp.Pool(7) as p:
        for O in p.imap(job,ALL):
            for k,v in O.items(): U[k]+=v
    # fades hold every part of a colour down to one level: the console does that itself (level() in host/game.c), so they need no colours of their own
    lev=lambda q:rgb(q[64:1024].astype(int))
    for k,L in U.items():
        C=collections.Counter(p[64:1024].tobytes() for p,_,_ in L); full=[rgb(np.frombuffer(b,np.uint16).astype(int)) for b,n in C.items() if n>=0.04*len(L)]; dim={}
        for b in C:       # some colours twinkle on their own meanwhile
            q=rgb(np.frombuffer(b,np.uint16).astype(int)); s=[(q==np.minimum(f,l)).all(1).mean() for f in full for l in range(1,32)]; dim[b]=max(s)>0.95 and max(s)>max(s[30::31])
        U[k]=[x for x in L if not dim[x[0][64:1024].tobytes()]]; print(NAMES[k],len(L),'pictures',len(L)-len(U[k]),'of them fading, palettes',len(C),'left',len({x[0][64:1024].tobytes() for x in U[k]}))
    pickle.dump(dict(U),open('build/usage.pkl','wb')); print({NAMES[k]:len(v) for k,v in sorted(U.items())})
