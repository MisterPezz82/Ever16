"""lines.py runs...: sprites and dots on each line against the console's limits (20 sprites, 320 dots a line), from the dumps. -v FILE lists one"""
import sys,glob,collections
Y={l.split()[2]:int(l.split()[0],16)&0xffff for l in open('build/syms.txt') if len(l.split())==3}
def load(f):
    w=open(f,'rb').read()[73732:]; g=lambda a:int.from_bytes(w[a:a+2],'big'); n=g(Y['nsat']); S=[]
    for i in range(min(n,80)):
        a=Y['sat']+i*8; y,s,t,x=g(a)-128,g(a+2),g(a+4),g(a+6)-128; S.append((y,x,((s>>10&3)+1)*8,((s>>8&3)+1)*8,t))
    return w,g,S
def lines(S):
    d=[0]*224; c=[0]*224; lost=collections.Counter()
    for i,(y,x,w,h,t) in enumerate(S):
        for l in range(max(y,0),min(y+h,224)):
            c[l]+=1; d[l]+=w
            if d[l]>320 or c[l]>20: lost[i]+=1
    return d,c,lost
if __name__=='__main__':
    if sys.argv[1]=='-v':
        w,g,S=load(sys.argv[2]); d,c,lost=lines(S); print(len(S),'sprites'); [print(i,s[:4],hex(s[4]),'LOST %d lines'%lost[i] if lost[i] else '') for i,s in enumerate(S)]
        print([(l,d[l],c[l]) for l in range(224) if d[l]>280 or c[l]>18]); sys.exit()
    for r in sys.argv[1:]:
        n=k=0; worst=[]
        for f in sorted(glob.glob(f'build/play/{r}/d*.bin')):
            w,g,S=load(f)
            if w[0xc467]!=0x2c: continue
            d,c,lost=lines(S); n+=1; k+=bool(lost); worst.append((sum(max(0,x-320) for x in d),max(d),max(c),f[-9:-4]))
        print(r,n,'pictures,',k,'over the limit; dots lost, most dots, most sprites on a line:',sorted(worst,reverse=True)[:4])
