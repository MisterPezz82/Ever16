import numpy as np
for n in 'A B C E F ape s1'.split():
    a=np.loadtxt(f'build/speed/{n}.txt'); k=(a[:,1]==44)&(a[:,0]>1500)
    if n!='s1': k&=a[:,2]>=(1281 if n!='ape' else 1500)
    b=a[k]
    if len(b)<100: print(n,'not reached',a[:,2].max()); continue
    f=1/60.054; w=[b[i:i+600,3].mean() for i in range(0,max(1,len(b)-600),60)]
    print(n,'frames',len(b),'steps a frame %.3f'%b[:,3].mean(),'worst ten seconds %.3f'%min(w),'frames without a step %d'%(b[:,3]==0).sum(),'work %.2f of the time'%(b[:,4].sum()/len(b)/f),'objects mean %.0f max %d'%(b[:,5].mean(),b[:,5].max()))
