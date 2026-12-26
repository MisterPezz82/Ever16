"""strip.py rec ...: where the arcade's map ends inside the picture. For each stretch of time: columns of dots at the left and right (and rows at top and bottom) with nothing but black in both layers, and whether sprites are in them"""
import sys; sys.path[:0]=['tools']; from recs import *
def layers(c):
    fc,fp,fr=layer(c,0); bc,bp,br=layer(c,1); i=np.where(fp!=0,fc+fp,bc+bp); return (c['pal'][i]&0xfff)!=0,i
def run(v):                       # how many from the start are empty
    k=np.flatnonzero(v); return len(v) if len(k)==0 else int(k[0])
if __name__=='__main__':
    for name in sys.argv[1:]:
        r=Rec(name); last=None; since=0; spr=0; n=0
        while r.step():
            if r.f%4: continue
            c=r.get()
            if not c['o']&0x20: k=None
            else:
                m,i=layers(c); cols,rows=m.any(0),m.any(1); g=c['t'].astype(int); w=c['w']; st=int(w[0]); dm=int(w[2])&255
                k=None if not m.any() else (st,dm,run(cols),run(cols[::-1]),run(rows),run(rows[::-1]))
                if k and (k[2] or k[3]):
                    d=frame(c)[1]['vis']; s=(int(d[:,:k[2]].any()) if k[2] else 0)+(2*int(d[:,320-k[3]:].any()) if k[3] else 0); spr|=s
            if k!=last:
                if last and r.f-since>=4: print(name,since,r.f-1,'stage',last[0]+1,'demo' if last[1] else '','left',last[2],'right',last[3],'top',last[4],'bottom',last[5],'sprites',was)
                last=k; since=r.f; spr=0
                if k and (k[2] or k[3]): spr=s
            was=spr
