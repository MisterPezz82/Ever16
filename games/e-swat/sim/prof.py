"""prof.py run: where the processor's time went, by routine"""
import sys,subprocess,bisect,collections
S=[]
for l in open('build/syms.txt'):
    q=l.split()
    if q[1] in 'tT' and len(q)==3: S.append((int(q[0],16)&0xffffff,q[2]))
S.sort(); A=[a for a,_ in S]; c=collections.Counter(); t=0
for l in open(f'build/play/{sys.argv[1]}/prof.txt'):
    p,n=l.split(); p=int(p,16); n=int(n); t+=n; c[('arcade %x'%(p&~255) if p<0x50000 else S[bisect.bisect_right(A,p)-1][1]) if p<0x60000 else '?']+=n
g=sum(n for k,n in c.items() if k.startswith('arcade')); print('arcade %.1f%%'%(100*g/t),' '.join('%s %.1f%%'%(k,100*n/t) for k,n in c.most_common(22)))
