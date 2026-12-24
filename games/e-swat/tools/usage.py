"""What each palette set shows on screen, for the console colours: build/usage.pkl"""
import sys; sys.path[:0]=['tools']
from capture import *; import glob,os,pickle,collections,multiprocessing as mp
from sets import which
NAMES=[f'{i//3+1}.{i%3+1}' for i in range(15)]+['wanted','badge','file','title','plans','ending','ranking']
def fit_of(c):
    """the console fit for a capture, None while a set is only half loaded"""
    s,m=which(c['pal']); mode,a=c['mode'],c['area']; menu=c['pal'][1024:1024+768].tobytes()==MENU
    if mode==0x10: return 19 if m>.9 or s in(17,9) else None
    if m<.9 and s!=18: return None
    if s>=15: return {15:17,16:18,17:19,18:20,19:21}[s] if menu or s==18 else None
    if menu: return {7:15,12:16}.get(s)
    same={4:(4,5),6:(6,8),9:(9,10,11),13:(13,14)}.get(s,(s,)); return a if a in same else None
MENU=None
def menupal():
    c=[x for x in (Cap('0_m0')[i] for i in range(20)) if x['mode']==0][8]; return c['pal'][1024:1024+768].tobytes()
def job(a):
    global MENU
    n,sel=a; MENU=menupal(); C=Cap(n); U={}; mis=collections.Counter()
    for i in sel:
        c=C[i]; f=fit_of(c)
        if f is None: mis['skipped',c['mode']]+=1; continue
        idx,d=frame(c); h=np.bincount(idx.ravel(),minlength=2048)[:2048]; U.setdefault(f,[]).append((c['pal'].astype(np.uint16),h.astype(np.uint32),(n,i)))
        # who is in front on the console, against the arcade
        spr=d['img']>=0; pr=np.zeros((224,320),int)
        tmp=np.full((224,320),-1); draw_p=np.zeros((224,320),int)
        for a_ in sprites(c['sp']): draw(tmp,draw_p,a_)
        for front in(0,1):
            Ahi=(d['fpr']==1)|(front==1); Bhi=(d['bpr']==1)&(front==1); shi=draw_p>=(2 if front else 3)
            sv=np.where(d['tp']!=0,0,np.where(shi,1,np.where((d['fp']!=0)&Ahi,0,np.where(Bhi,0,1))))&spr
            bad=(sv.astype(bool)!=d['vis'])
            for p in range(4): k=int((bad&(draw_p==p)&spr).sum()); mis[f,front,p]+=k
    return U,mis
def main():
    jobs=[]
    for f in sorted(glob.glob('build/cap/*.bin')):
        n=os.path.basename(f)[:-4]; N=Cap(n).n; r=list(range(0,N,10 if n.endswith('f') else 2)); jobs+=[(n,r[i::4]) for i in range(4)]
    U=collections.defaultdict(list); M=collections.Counter()
    with mp.Pool(20) as p:
        for u,m in p.imap_unordered(job,jobs):
            M+=m
            for k,v in u.items(): U[k]+=v
    pickle.dump(dict(U),open('build/usage.pkl','wb')); print({NAMES[k]:len(v) for k,v in sorted(U.items())}); print('skipped',{k:v for k,v in M.items() if k[0]=='skipped'})
    for f in sorted(U): print(NAMES[f],'wrongly in front or behind, dots a picture: plain',[round(M[f,0,p]/len(U[f]),1) for p in range(4)],'front',[round(M[f,1,p]/len(U[f]),1) for p in range(4)])
if __name__=='__main__': main()
