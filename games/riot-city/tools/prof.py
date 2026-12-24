import sys,subprocess,bisect,collections
S=[(int(l.split()[0],16),l.split()[2]) for l in open('build/allsyms.txt') if l.split()[1] in 'tT']
S+=[(a,n) for a,n in ((0x3ca,'WAIT'),(0x3d0,'game0'),(0x189a,'vbl'),(0x1a80,'game1'),(0x2000,'g2'),(0x3000,'g3'),(0x3d7e,'sort+script'),(0x3fce,'g4'),(0x5000,'g5'),(0x6000,'g6'),(0x6aea,'hit'),(0x6e34,'g6e'),(0x8000,'g8'),(0xa000,'ga'),(0xc000,'gc'),(0xe000,'ge'),(0x10000,'gx'))]
S.sort(); A=[s[0] for s in S]; c=collections.Counter(); h=collections.Counter()
for l in open(sys.argv[1]+'/prof.txt'):
    p,n=l.split(); p=int(p,16); c[S[bisect.bisect_right(A,p)-1][1]]+=int(n); h[p>>5<<5]+=int(n)
t=sum(c.values()); print(' '.join('%s %.1f%%'%(k,100*v/t) for k,v in c.most_common(22))); print('hot',' '.join('%x:%.1f'%(k,100*v/t) for k,v in h.most_common(14)))
