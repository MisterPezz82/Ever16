"""colour.py run rec frame x y w h ...: mean colour of a box, arcade against ours, and our distinct console colours in it"""
import sys; sys.path[:0]=['tools','study']; from cmpsheet import *
run,rec=sys.argv[1:3]
for a in sys.argv[3:]:
    f,x,y,w,h=map(int,a.split(',')); r=Rec(rec); r.to(max(1,f-9)); m=picture(r.get())[y:y+h,x:x+w].reshape(-1,3); o=snap(f'build/play/{run}/s{f:05d}.png')[y:y+h,x:x+w].reshape(-1,3)
    u,n=np.unique(o,axis=0,return_counts=True); v,k=np.unique(m,axis=0,return_counts=True); print(f,'MAME',m.mean(0).round(),[(tuple(map(int,c)),int(q)) for c,q in sorted(zip(v,k),key=lambda z:-z[1])[:3]],'ours',o.mean(0).round(),[(tuple(map(int,c)),int(q)) for c,q in sorted(zip(u,n),key=lambda z:-z[1])[:4]])
