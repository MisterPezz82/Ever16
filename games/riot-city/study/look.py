import sys; sys.path.insert(0,'tools')
from fit import *
from PIL import Image
def mdview(c,o):
    _,f=frame_of(c); lut,ln=o['lut'],o['line']; cr=np.zeros((4,16,3)); 
    for l in range(4):
        for k,w in enumerate(o['cols'][l]): cr[l,k+1]=LV[[w>>1&7,w>>5&7,w>>9&7]]
    def col(ix,sp):
        g=np.where(sp,128+(ix-1024)//16,ix//8); return cr[ln[g],lut[ix]]
    out=col(f['bg'],0); m=f['fp']!=0; out[m]=col(f['fg'],0)[m]; m=f['tp']!=0; out[m]=col(f['tc'],0)[m]; m=f['vis']; out[m]=col(np.maximum(f['img'],0)+1024,1)[m]
    return (out*255).astype(np.uint8)
def arcview(c):
    import s16
    _,f=frame_of(c); p=c['pal']; out=p[f['bg']]; out=np.where(f['fp']!=0,p[f['fg']],out); out=np.where(f['tp']!=0,p[f['tc']],out); out=np.where(f['vis'],p[1024+np.maximum(f['img'],0)],out); return (rgb(out)*255//31).astype(np.uint8)
def pick(c,F):
    for o in F:
        if tuple(o['bank'])==tuple(c['bank']) and o['scene'] in(255,c['scene']) : 
            if np.array_equal(o['pal'][:856],c['pal'][:856]): return o
if __name__=='__main__':
    F=pickle.load(open('build/fit.pkl','rb')); rows=[]
    for n,i in[(0,60),(1,90),(2,120),(4,130),(6,150),(8,120),(10,150),(13,120),(15,100),(16,60),(17,150),('attract',130)]:
        c=Cap(f'build/cap/{n}/cap.bin')[i]; o=pick(c,F); rows.append(np.concatenate([arcview(c),mdview(c,o) if o else arcview(c)*0],1))
    n=len(rows)//2; Image.fromarray(np.concatenate([np.concatenate(rows[:n],0),np.concatenate(rows[n:],0)],1)).save('study/look.png')
