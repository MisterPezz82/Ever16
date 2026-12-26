"""every sprite of every frame of the recordings against the table: which are not in it"""
import sys; sys.path[:0]=['tools','study']; from recs import *; from gfx import *; import pickle,collections,multiprocessing as mp
def job(n):
    r=Rec(n); D={}
    while r.step():
        if not ((r.rows>=576)&(r.rows<592)).any(): continue
        for a in r.m[576:592].astype(int).reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=a[0]>>8,a[0]&255
            if a[2]&0x4000 or top>=bot: continue
            D.setdefault((a[4]>>8&15,a[3],a[2]&0x1ff,bot-top),[r.f,0,a[4]>>6&3])[1]+=1
    return n,D
if __name__=='__main__':
    R=pickle.load(open('build/cut.pkl','rb')); st=collections.defaultdict(list)
    for k in R:
        for y in range(k[2]): st[k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]].append((k,y))
    with mp.Pool(1) as P:
        for n,D in P.imap_unordered(job,sys.argv[1:]):
            for (b,ad,pf,h),v in D.items():
                p=pf&255; p=p-256 if p>127 else p; ap=abs(p); a2=(ad+p-(ap-1 if pf>>8 else 0))&0xffff; c=[k for k,y in st.get((BANK.get(b,9),a2,ap),[]) if (k[2]-y if p>0 else y+1)>=h]
                if not c: print(n,'frame',v[0],'times',v[1],'bank',b,'addr %04x pitch %d flip %d height %d'%(ad,p,pf>>8,h),'near',[(hex(k[0]),k[1:],y) for k,y in st.get((BANK.get(b,9),a2,ap),[])][:3])
