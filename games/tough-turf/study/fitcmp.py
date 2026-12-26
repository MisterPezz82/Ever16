"""fitcmp.py old.pkl new.pkl: mean colour error of pictures of each kind, old and new fit, plain ones too"""
import sys; sys.path[:0]=['study']; from framecol import *
T=[('woman','s7',5740),('THE END','s7',8060),('stage 1 doors','s0',1090),('stage 1','s0',3000),('stage 1','s0',5000),('stage 1 end','s0',8250),('stage 1','m0',6000),('stage 1','m3',400 if 0 else 12500),('ranking, stage 1','cont',5990),('ranking','cont',3100),('ranking demo','demo',1990),('title 1','demo',2300)]
for t,r,f in T:
    o=[]
    for p in sys.argv[1:3]: n,R=table(r,f,p); o.append(sum(x[0]*x[-1] for x in R)/sum(x[0] for x in R if sum(x[3])))
    print(f'{t:18}{r} {f} {n:9} old {o[0]:.4f} new {o[1]:.4f}')
