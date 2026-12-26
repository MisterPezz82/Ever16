"""python study/look.py out.png WHAT rec:frame ...   WHAT: notext (the picture without the text layer), hud (text rows 0-5 as cells), pri (front layer cells of priority 1 in red)"""
import sys; sys.path[:0]=['tools']; from recs import *; from PIL import Image
out,what=sys.argv[1:3]; P=[]
for a in sys.argv[3:]:
    n,f=a.split(':'); r=Rec(n); r.to(int(f)); c=r.get()
    if what=='notext': c['t'][:1792]=0
    p=picture(c)
    if what=='pri': i,d=frame(c); k=(d['fp']!=0)&(d['fpr']==1); p[k,0]=255
    if what=='gap': i,d=frame(c); k=(d['fp']!=0)&(d['tp']==0); k[48:]=False; p[k]=[255,0,255]
    P.append(p)
n=3; H=(len(P)+n-1)//n; o=np.zeros((H*226,n*324,3),np.uint8)
for i,p in enumerate(P): o[i//n*226:i//n*226+224,i%n*324:i%n*324+320]=p
Image.fromarray(o).save(out)
