import sys; sys.path[:0]=['tools']; from recs import *; from PIL import Image,ImageDraw
n,f=sys.argv[1].split(':'); r=Rec(n); r.to(int(f)); c=r.get(); P=c['pal']; o=np.zeros((16*18,32*18+30,3),np.uint8); pal=int(sys.argv[2])
C=(rgb(P[:64])*8.2).astype(np.uint8)
for i in range(512): o[(i//32)*18:(i//32)*18+16,30+(i%32)*18:46+(i%32)*18]=np.kron(C[pal*8+T[i]],np.ones((2,2,1),np.uint8))
im=Image.fromarray(o); d=ImageDraw.Draw(im)
for i in range(16): d.text((0,i*18),'%x'%(i*32),(255,255,255))
im.save('build/out/font.png')
t=c['t']; print('bars',{hex(int(t[y*64+24+x])) for y in range(28) for x in(0,1,38,39)}); print([[ '%04x'%int(P[p*8+k]) for k in range(8)] for p in range(8)])
for y in range(28): print(' '.join('%04x'%int(v) for v in t[y*64+24:y*64+64]))
