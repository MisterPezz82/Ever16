"""flash.py folder first last: pictures where something goes dark for one frame only"""
import sys; sys.path[:0]=['tools']; from cmpsheet import *
d,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); L=[snap(f'{d}/s{f:05d}.png').astype(int).sum(2) for f in range(a,b+1)]
for i in range(1,len(L)-1):
    n=((L[i]<30)&(L[i-1]>120)&(L[i+1]>120)).mean()
    if n>.01: print('frame',a+i,'%.1f%% of the picture dark for one frame'%(n*100))
print('looked at',len(L))
# smaller ones: any dark patch that the pictures before and after both fill
for i in range(1,len(L)-1):
    n=((L[i]<30)&(L[i-1]>120)&(L[i+1]>120)).mean()
    if n>.003: print(a+i,'%.2f%%'%(n*100),end=' ')
