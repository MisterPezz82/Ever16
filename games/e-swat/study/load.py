"""how much of the console's sprite limits each captured picture needs, text included"""
import sys; sys.path[:0]=['tools']
from capture import *; import pickle,collections,multiprocessing as mp
from gfx import records
def job(n):
    R=pickle.load(open('build/cut.pkl','rb')); by=collections.defaultdict(list)
    for k in R: by[k[1]//2].append(k)
    C=Cap(n); o=[]
    for i in range(C.n):
        c=C[i]; line=np.zeros(224,int); tl=np.zeros(224,int); cnt=0; tiles=0; seen=set()
        for a in sprites(c['sp']):
            bot,top=int(a[0])>>8,int(a[0])&255
            if bot<=top: continue
            p=int(a[2])&255; neg=p>127; p=256-p if neg else p; f=(a[2]>>8)&1; ad=(int(a[4])>>8&15)<<16|(int(a[3])+(-p if neg else p)-(p-1 if f else 0))&0xffff
            for k in by[p]:
                d=ad-(k[0]>>1)
                if d%p==0 and 0<=d//p<k[2]:
                    r=d//p; y0=top-(k[2]-1-r if neg else r); x0=(int(a[1])&511)-0xb8
                    if (k,int(a[4])&63) not in seen: seen.add((k,int(a[4])&63)); tiles+=(sum(w*h for x,y,w,h in R[k][1])+7)&~7
                    for x,y,w,h in R[k][1]:
                        yy=y0+(k[2]-y-h*8 if neg else y); xx=x0+(p*4-x-w*8 if f else x)
                        if xx>-w*8 and xx<320 and yy<224 and yy>-h*8: cnt+=1; line[max(0,yy):max(0,yy+h*8)]+=w*8
                    break
        t=c['t'][:28*64].reshape(28,64)[:,24:]; b=T[(t&0x1ff)+c['bank'][0]*4096].any((2,3)); runs=0; units=0
        for r in range(28):
            x=0
            while x<40:
                if b[r,x]:
                    w=4 if b[r,x:x+4][3:].any() else max(j for j in range(min(4,40-x)) if b[r,x+j])+1; runs+=1; tl[r*8:r*8+8]+=w*8; x+=w
                else: x+=1
        units=sum(b[max(0,u*2-1):u*2+1,q*4:q*4+4].any() for u in range(15) for q in range(10))
        tot=line+tl; o.append((cnt,tiles,line.max(),tot.max(),(tot>320).sum(),(line>320).sum(),runs,units,int(b.sum()),i))
    return n,np.array(o)
if __name__=='__main__':
    with mp.Pool(16) as p:
        for n,o in p.imap(job,['demo']+[str(i) for i in range(15)]):
            print(n,'pieces',o[:,0].max(),'tiles',o[:,1].max(),'line',o[:,2].max(),'with text',o[:,3].max(),'frames over %.2f, without text %.2f'%((o[:,4]>0).mean(),(o[:,5]>0).mean()),'runs',o[:,6].max(),'units',o[:,7].max(),'cells',o[:,8].max(),'worst',o[o[:,3].argmax()][-1],'pieces+runs',(o[:,0]+o[:,6]).max(), 'units dist',np.percentile(o[:,7],[50,90,99]))
