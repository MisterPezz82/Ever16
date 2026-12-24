import sys; sys.path.insert(0,'tools')
from capture import *; from PIL import Image; import collections,multiprocessing as mp
def job(n):
    C=Cap(n); r=dict(n=n,zoom=collections.Counter(),pages=collections.Counter(),rs=0,sh=0,tiles=[],pals=set(),pr=collections.Counter(),alt=0,dots=[],tex=[],banks=set(),vs=set(),spr=[],bad=0,fpr=0,bpr=0,cols=set())
    for i in range(C.n):
        c=C[i]; t=c['t']; r['banks'].add(c['bank']); r['pages'][(hex(t[0xe80//2]),hex(t[0xe82//2]))]+=1; r['vs'].add((int(t[0xe90//2]),int(t[0xe92//2])))
        if (t[0xe98//2]|t[0xe9a//2]|t[0xe90//2]|t[0xe92//2])&0x8000: r['rs']+=1
        L=collections.Counter(); k=0
        for a in sprites(c['sp']):
            if a[5]&0x3ff: r['zoom'][int(a[5])&0x3ff]+=1
            r['pr'][(int(a[4])>>6)&3]+=1; k+=1; r['sh']+=(a[4]&63)==63; r['cols'].add(int(a[4])&63)
            p=int(a[2])&255; p=min(p,256-p)
            for y in range(int(a[0])&255,min(224,int(a[0])>>8)): L[y]+=p*4
        r['spr'].append(k); r['dots'].append(max(L.values()) if L else 0); r['pals'].add(c['pal'].tobytes())
        u=set()
        for l in(0,1):
            cl,px,pr,code=layer(c,l); s=set(zip((code[::4,::4]).ravel().tolist(),cl[::4,::4].ravel().tolist())); r['fpr' if l==0 else 'bpr']+=int(pr.any()); u|={x[0] for x in s}
        r['tiles'].append(len(u)); r['tex'].append(int(((t[:28*64].reshape(28,64)[:,24:]&0x1ff)>0x20).sum()))
    r['pals']=len(r['pals']); return r
if __name__=='__main__':
    with mp.Pool(16) as p:
        for r in p.imap(job,['demo']+[str(i) for i in range(15)]):
            print(r['n'],'zoom',dict(r['zoom'].most_common(4)),'pages',r['pages'].most_common(3),'rs',r['rs'],'sh',r['sh'],'maxtiles',max(r['tiles']),'pals',r['pals'],'pr',dict(r['pr']),'dots',sorted(r['dots'])[-5::2],'text',max(r['tex']),'banks',r['banks'],'vs',len(r['vs']),'spr',max(r['spr']),'fpr',r['fpr'],r['bpr'],'cols',len(r['cols']))
