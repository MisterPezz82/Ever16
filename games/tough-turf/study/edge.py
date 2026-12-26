"""edge.py rec step frame ...: the arcade's camera and the tile words of the columns at the edges of the picture"""
import sys; sys.path[:0]=['tools']; from recs import *
def cam(c,l):
    t=c['t']; return int(t[(0xe80+2*l)//2]),(0xc0-int(t[(0xe98+2*l)//2]))&1023,int(t[(0xe90+2*l)//2])&511
def word(c,l,col,row):
    pg,_,_=cam(c,l); g=(pg>>(4*(((row&63)>>5)*2+((col&127)>>6))))&15; return int(c['tr'][g*2048+(row&31)*64+(col&63)])
if __name__=='__main__':
    r=Rec(sys.argv[1])
    for f in map(int,sys.argv[2:]):
        r.to(f); c=r.get(); print(f,'stage',int(c['w'][0])+1)
        for l in 0,1:
            p,x,y=cam(c,l); print('  layer',l,'pages %04x x %d y %d'%(p,x,y))
            for k in (-1,0,1,2,39,40): print('   ',k,' '.join('%04x'%word(c,l,(x>>3)+k,(y>>3)+q) for q in range(0,28,2)))
