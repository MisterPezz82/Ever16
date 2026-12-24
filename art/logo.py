# SPDX-License-Identifier: GPL-3.0-or-later
"""Draws the Ever16 logo, a relative of EverGear's: python logo.py OUTPUT_FOLDER   (needs Pillow)"""
import sys
from PIL import Image
PAL='001 112 123 236 357 577 777 077 047 704 725 740 760 775 315 213'.split()       # Mega Drive colours, three bits each
RGB=[tuple(int(c)*36 for c in p) for p in PAL]
W,H=320,112
def canvas(w,h,c=None): return [[c]*w for _ in range(h)]
pic=canvas(W,H,0)
def box(x,y,w,h,c,p=None):
    p=pic if p is None else p
    for j in range(max(0,y),min(len(p),y+h)):
        for i in range(max(0,x),min(len(p[0]),x+w)): p[j][i]=c
def star(x,y,c): box(x+3,y,1,7,c); box(x,y+3,7,1,c); box(x+2,y+2,3,3,c); box(x+3,y+3,1,1,6)
def soft(x,y,w,h,c,p,inset=(3,1,1)):
    """a box with rounded corners"""
    for j in range(h):
        k=min(j,h-1-j); s=inset[k] if k<len(inset) else 0; box(x+s,y+j,w-2*s,1,c,p)
def cabinet():
    """an arcade cabinet that is pleased to see you, 66 x 98"""
    q=canvas(66,98)
    soft(4,0,58,94,3,q,(4,2,1,1)); soft(5,1,56,92,5,q,(4,2,1,1)); soft(6,2,54,90,4,q,(3,1,1))
    box(8,3,50,1,6,q); box(7,5,1,84,6,q); box(57,20,2,70,3,q)                       # light from the top left
    soft(9,6,48,15,1,q,(1,)); soft(10,7,46,13,9,q,(1,)); box(12,8,42,2,10,q); box(12,17,42,2,11,q)      # marquee
    for x,c in((14,13),(19,12),(45,12),(50,13)): box(x,12,2,3,c,q)
    for i,r in enumerate((4,12,4,4,4,4,14)):
        for b in range(5):
            if r&16>>b: box(26+b,10+i,1,1,6,q)
    for i,r in enumerate((14,17,16,30,17,17,14)):
        for b in range(5):
            if r&16>>b: box(33+b,10+i,1,1,6,q)
    soft(9,24,48,34,3,q,(1,)); box(10,25,46,32,1,q); soft(12,27,42,28,0,q,(2,1)); box(14,27,38,2,2,q)    # screen with a face on it
    for x in(20,42):
        box(x,33,5,9,7,q); box(x+1,33,3,1,5,q); box(x,33,2,3,6,q); box(x+1,41,3,1,8,q)
    for x in(15,46): box(x,44,6,2,10,q)
    box(27,44,2,2,6,q); box(37,44,2,2,6,q); box(29,46,8,2,6,q)
    for y,x,w in((60,3,60),(61,2,62),(62,1,64),(63,0,66),(64,0,66),(65,0,66),(66,0,66),(67,0,66),(68,0,66),(69,1,64)): box(x,y,w,1,3 if y in(60,69) else 5 if y==61 else 15 if y<68 else 2,q)      # control panel, wider than the rest
    for x,c in((8,9),(38,8)):                                                      # two players: a stick and two buttons each
        box(x+2,58,2,7,6,q); box(x,54,6,5,c,q); box(x+1,53,4,7,c,q); box(x+1,54,2,2,6,q)
        for i,d in((11,12),(17,7)): box(x+i,63,4,3,d,q); box(x+i,63,4,1,6,q)
    soft(20,73,26,17,3,q,(1,)); box(21,74,24,15,1,q)                                # coin door
    for x in(24,35): box(x,77,7,6,2,q); box(x+3,78,1,4,12,q); box(x,84,7,2,11,q)
    box(8,94,12,4,2,q); box(46,94,12,4,2,q); box(8,94,12,1,3,q); box(46,94,12,1,3,q)
    return q
def stamp(q,x,y):
    for j,r in enumerate(q):
        for i,c in enumerate(r):
            if c is not None and 0<=y+j<H and 0<=x+i<W: pic[y+j][x+i]=c
G={'E':[31,16,16,30,16,16,31],'V':[17,17,17,17,17,10,4],'R':[30,17,17,30,20,18,17],'1':[6,14,6,6,6,6,15],'6':[14,17,16,30,17,17,14]}
S=6
def word(x0,y0):
    for d in range(4,-1,-1):
        for j,ch in enumerate('EVER16'):
            for y in range(7*S):
                if d: c=14 if j<4 else 9
                elif j<4: c=6 if y<17 else 5 if y<23 else 7 if y<35 else 4
                else: c=13 if y<7 else 12 if y<21 else 11 if y<35 else 10
                for x in range(5):
                    if G[ch][y//S]&16>>x: box(x0+j*36+(7*S-1-y)//4+x*S,y0+y+d,S+1,1,c)
def coin(x,y):
    for j,(a,w) in enumerate(((3,5),(1,9),(1,9),(0,11),(0,11),(0,11),(0,11),(0,11),(1,9),(1,9),(3,5))): box(x+a,y+j,w,1,11); box(x+a+1,y+j,w-2,1,12) if 0<j<10 else None
    box(x+3,y+2,2,6,13); box(x+6,y+3,1,5,11)
for x,y,c in((8,8,4),(6,80,10),(294,6,10),(311,58,4),(282,94,4),(112,96,10),(100,5,4)): star(x,y,c)
for x,y in((22,30),(84,14),(150,8),(210,14),(262,8),(300,30),(306,78),(150,104),(232,98),(10,56),(88,100)): box(x,y,2,2,3)
for x,y,w,c in((176,84,54,4),(190,90,34,10),(162,96,30,8)): box(x,y,w,2,c)
stamp(cabinet(),14,8)
word(86,32); coin(120,84); coin(137,84)
def picture(p,back=None):
    im=Image.new('RGBA',(len(p[0]),len(p)))
    im.putdata([(0,0,0,0) if c is None else RGB[c]+(255,) for r in p for c in r]); return im
out=sys.argv[1]; picture(pic).convert('RGB').resize((W*4,H*4),0).save(out+'/logo.png',optimize=True)
q=canvas(72,104); 
for j,r in enumerate(cabinet()): q[j+3][3:69]=r
picture(q).resize((288,416),0).save(out+'/cabinet.png',optimize=True)
