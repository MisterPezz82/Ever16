"""which choice of console colours a picture gets: 0 title, 1-14 the rounds, 15-28 their flying parts, 29 player select, rankings and names, 30 the ending. host/game.c does the same"""
NAMES=['title']+['round %d'%i for i in range(1,15)]+['flying %d'%i for i in range(1,15)]+['select','ending']
ALL=['demo']+['r%d'%i for i in range(1,15)]+['mortal','mortal1','end','one3','m6','m9f','m12','name','name2']
ROW27=512*64+27*64+24+16
def key(c,was=None):
    x=c['x']; rd=int(x[0x112//2])>>8; fl=int(x[0x110//2])>>8
    if int(c['pal'][0])&0x7fff==0xfa0: return 0
    if rd==14: return 30
    if int(c['t'][7*64+24+20])&0x1ff==0xc3: return 29      # the edge of the ranking table's box: after a game it comes with the round still on record, over cleared tiles
    if int(c['t'][27*64+24+16])&0x1ff==0x92: return (15 if fl&0x80 else 1)+rd
    p=int(c['pal'][0])&0x7fff
    return 29 if p==0 else was
def shows(c): return bool(int(c['w'][3])&0x2000)
