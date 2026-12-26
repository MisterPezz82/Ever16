"""console sprite dots on the busiest lines, only what is on the screen, with the text, which is sprites too (as text_lay() of host/game.c lays it out): python study/lines.py SCENE REC..."""
import sys; sys.path[:0]=['tools','study']; from need import *
from recs import T
from cut import NOSE,BODY,TAIL
FULL=np.array([(np.asarray(T[c])>0).any() for c in range(512)]); FULL[[0xea,0xd1,0xd3,0xd4]]=False
def textdots(c):
    t=c['t'][:28*64].reshape(28,64)[:,24:]&0x1ff; f=FULL[t]; line=np.zeros(256,int); cnt=np.zeros(256,int); done=np.zeros((29,44),bool)
    for r in range(28):
        x=0
        while x<40:
            if not f[r,x] or done[r,x]: x+=1; continue
            w=min(4,40-x); h=2 if r<27 and f[r+1,x:x+w].any() else 1
            while not (f[r,x+w-1] and not done[r,x+w-1]) and not (h==2 and f[r+1,x+w-1]): w-=1
            line[r*8:(r+h)*8]+=w*8; cnt[r*8:(r+h)*8]+=1
            if h==2: done[r+1,x:x+w]=True
            x+=w
    return line,cnt
def job(a):
    sc,n=a; R=pickle.load(open('build/cut.pkl','rb')); st={}
    for k in R:
        for y in range(k[2]): st.setdefault((k[0]>>16,(k[0]+y*k[1])&0xffff,k[1]),[]).append((k,y))
    r=Rec(n); O=[]
    while r.to(r.f+5):
        c=r.get()
        if key(c)!=sc: continue
        line,cnt=(np.zeros(256,int),np.zeros(256,int)) if sc==0 else textdots(c); L=[]; tiles={}
        for a in c['sp'].reshape(-1,8):
            if a[2]&0x8000: break
            bot,top=int(a[0])>>8,int(a[0])&255; p=int(a[2])&255; p=p-256 if p>127 else p
            if a[2]&0x4000 or top>=bot or p==0: continue
            f=int(a[2])>>8&1; ap=abs(p); ad=(int(a[3])+p-(ap-1 if f else 0))&0xffff; c_=[(q,y) for q,y in st.get((BANK.get(int(a[4])>>8&15,9),ad,ap),[]) if (q[2]-y if p>0 else y+1)>=bot-top]
            if not c_: continue
            q,y0=min(c_,key=lambda z:z[0][2]); x0=(int(a[1])&511)-0xb8; W=q[1]*4; s=0
            if sc==24 and q in(NOSE,BODY,TAIL): continue        # drawn as background
            for px,py,w,h in R[q][1]:
                yy=max(0,(top-y0+py) if p>0 else bot-(q[2]-1-y0)+q[2]-1-py-h*8+1); xx=x0+(W-px-w*8 if f else px)
                if xx<=-w*8 or xx>=320: continue
                line[yy:yy+h*8]+=w*8; cnt[yy:yy+h*8]+=1; s=1
            if s: L.append((q[1]*4,q[2],x0,top,int(a[4])&63,int(a[4])>>6&3)); tiles[(q,int(a[4])&63)]=sum(w*h for _,_,w,h in R[q][1])
        O.append((line[:224].max(),(line[:224]>320).sum(),cnt[:224].max(),sum((v+7)//8*8 for v in tiles.values()),n,r.f,L))
    return O
if __name__=='__main__':
    for sc in range(28) if sys.argv[1]=='all' else [int(sys.argv[1])]:
        with mp.Pool(3) as p: O=sum(p.map(job,[(sc,n) for n in sys.argv[2:] or ALL]),[])
        if not O: continue
        O.sort(key=lambda o:-o[1]); a=np.array([o[:4] for o in O]); print(sc,NAMES[sc],len(a),'pictures; dots max',a[:,0].max(),'over 320 in %.1f%% of pictures, lines then %.0f'%((a[:,1]>0).mean()*100,a[a[:,1]>0,1].mean() if (a[:,1]>0).any() else 0),'sprites a line',a[:,2].max(),'tiles',a[:,3].max())
        for o in O[:3]: print('    ',*o[:6],o[6][:14] if o[1] else '')
