"""priorities, what the score panel hides of the front layer, sprite dots a line and tiles needed, by scene"""
import sys; sys.path[:0]=['tools','study']; from recs import *; from keys import *; import collections,multiprocessing as mp,pickle
from gfx import BANK
R=pickle.load(open('build/cut.pkl','rb')); st={}
for k in R:
    for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
def find(a):
    bot,top=int(a[0])>>8,int(a[0])&255; p=int(a[2])&255; p=p-256 if p>127 else p; f=int(a[2])>>8&1; ap=abs(p); ad=(int(a[3])+p-(ap-1 if f else 0))&0xffff
    c=[(k,y) for k,y in st.get((BANK[int(a[4])>>8&15],ad,ap),[]) if (k[2]-y if p>0 else y+1)>=bot-top]
    return min(c,key=lambda z:z[0][2]) if c else None
def job(n):
    r=Rec(n); O={}; was=None
    while r.to(r.f+17):
        c=r.get(); k=was=key(c,was)
        if k is None or not shows(c): continue
        o=O.setdefault(k,collections.defaultdict(list)); i,d=frame(c); fp,bp,tp=d['fp']!=0,d['bp']!=0,d['tp']!=0
        o['n'].append(1); o['fghid'].append(((fp&~tp)[:48,16:304]).sum()); o['tpr0'].append((tp&(d['tpr']==0)).sum()); o['fpr1'].append((fp&(d['fpr']==1)&~tp).sum()); o['bpr1'].append((bp&(d['bpr']==1)&~fp&~tp).sum()); o['fg'].append(fp[48:,16:304].mean())
        o['barsnotext'].append((~tp[:,:16]).sum()+(~tp[:,304:]).sum())
        for q in range(4): o['sp%d'%q].append((d['vis']&(d['sp']==q)).sum())
        # which side of hidden things sprites are: hidden by fg / bg
        h=(d['img']>=0)&~d['vis']&~tp; o['under fg'].append((h&fp).sum()); o['under bg'].append((h&~fp).sum()); o['over fpr1'].append((d['vis']&fp&(d['fpr']==1)).sum()); o['shadow'].append(d['sh'].sum())
        L=np.zeros(300,int); L2=np.zeros(300,int); cnt=0; ents={}; miss=0; m2=0
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255
            if a[2]&0x4000 or top>=bot: continue
            z=find(a)
            if not z: miss+=1; continue
            g,row=z; x=(int(a[1])&511)-0xb8; p=int(a[2])&255; up=p>127; fl=int(a[2])>>8&1; y=bot-g[2] if not up else bot-g[2]
            y=top-row if not up else top-(g[2]-1-row); W=g[1]*4; ps=R[g][1]; ents[(g,int(a[4])&63)]=sum(w*h for _,_,w,h in ps)
            for px,py,w,h in ps:
                X=x+(W-px-w*8 if fl else px); Y=y+(g[2]-py-h*8 if up else py)
                if X<320 and X>-w*8 and Y<224 and Y>-h*8: L[max(Y,0):max(Y+h*8,0)]+=w*8
                if X<304 and X>16-w*8 and Y<224 and Y>-h*8: L2[max(Y,0):max(Y+h*8,0)]+=w*8; cnt+=1
        o['line'].append(L[:224].max()); o['line2'].append(L2[:224].max()); o['over'].append((L2[:224]>304).sum()); o['pieces'].append(cnt); o['miss'].append(miss); o['sprtiles'].append(sum((v+7)//8*8 for v in ents.values())); o['arts'].append(len(ents))
        codes=set(); t=c['t']
        for l in(0,1):
            page,sx,sy=(int(t[(a+2*l)//2]) for a in(0xe80,0xe98,0xe90)); x0=(0xc0-sx)&0x3ff
            Y=((np.arange(29)*8+sy)&511)[:,None]; X=((np.arange(41)*8+x0)&1023)[None]; pg=(page>>(4*((Y>>8)*2+(X>>9))))&15; w=c['tr'][pg*2048+((Y&255)>>3)*64+((X&511)>>3)]&0x1fff
            codes|={(l,int(v)) for v in np.unique(w) if T[v].any()}
        o['bgtiles'].append(len(codes)); u=t[:28*64].reshape(28,64)[:,24:64]; o['texttiles'].append(len({int(v)&0xfff for v in u[:6].ravel() if v&0x1ff})); o['textcells'].append(((u[6:,2:38]&0x1ff)>0).sum())
        # colours used by text
    return {k:dict(o) for k,o in O.items()}
if __name__=='__main__':
    A={}
    with mp.Pool(6) as p:
        for O in p.imap_unordered(job,sys.argv[1:] or ALL):
            for k,o in O.items():
                a=A.setdefault(k,collections.defaultdict(list))
                for x,v in o.items(): a[x]+=v
    pickle.dump({k:dict(v) for k,v in A.items()},open('build/survey.pkl','wb'))
    for k in sorted(A):
        o={x:np.array(v) for x,v in A[k].items()}; f=lambda x:'%s %d/%d/%d'%(x,*np.percentile(o[x],(50,95,100)))
        print(NAMES[k],len(o['n']),' '.join(f(x) for x in('fghid','tpr0','fpr1','bpr1','barsnotext','sp0','sp1','sp2','sp3','under fg','under bg','over fpr1','shadow','bgtiles','sprtiles','arts','pieces','texttiles','textcells')),'line2 %d/%d/%d >304: %.1f%%'%(*np.percentile(o['line2'],(50,95,100)),100*(o['line2']>304).mean()),'>320 raw %.1f%%'%(100*(o['line']>320).mean()),'miss',o['miss'].sum(),'fg %.2f'%o['fg'].mean())
