import sys; sys.path.insert(0,'tools')
from capread import *
def info(c):
    w=c['t'][:0x700].reshape(28,64)[:,24:]; b=c['bank'][0]*4096
    blank=~T.any((1,2)); t=(w&0x1ff); mask=(w&0x7fff)==0x201; vis=~blank[t+b]&(t!=0)
    _,f=frame_of(c); return w,mask,vis,f
from fit import frame_of
if __name__=='__main__':
    C=Cap(sys.argv[1]); print('tile 0x001 bank0',T[1].tolist()[0],'pri',)
    prev=None
    for i in range(C.n):
        c=C[i]
        if not c['w'][0x2dac]&0x20: continue
        w,mask,vis,f=info(c); tr=vis&~mask; rows=np.where(tr.any(1))[0]; m=mask.astype(int)
        inside=(f['fp']!=0)[40:190,40:280].mean(); units=len({(r//2,q//4) for r,q in zip(*np.where(tr))})
        shape=[''.join('#' if x else '.' for x in m[r]) for r in (0,10,20,27)]
        n=(c['bank'],shape,inside>0)
        s=c['t'][0xe80//2],c['t'][0xe82//2],[int(c['t'][k//2]) for k in(0xe98,0xe90,0xe9a,0xe92)]
        if str(n)!=str(prev): print(i,'scene',c['scene'],'bank',tuple(map(int,c['bank'])),'mask',int(m.sum()),shape,'pal0',hex(c['pal'][1+8*(0x201>>9)]) )
        print('   ',i,'text units',units,'rows',rows.tolist()[:3],rows.tolist()[-2:],'pri',set((w[tr]>>15).tolist()),'fg inside %.2f'%inside,'sprites',len(sprites(c)),'spr px %.2f'%f['vis'].mean(),s[2]); prev=n
