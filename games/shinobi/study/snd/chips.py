"""chips.py run skip: what the board's own processor writes to its chips, against MAME's. Order and values"""
import sys,difflib
s,k=sys.argv[1:3]; A=[l.split() for l in open(f'build/snd/{s}/mine_{k}.txt')]; A=[(float(x[0])/1e6,x[2],x[3]) for x in A if len(x)==4 and x[1]=='w']
end=A[-1][0]; B=[l.split() for l in open(f'build/snd/{s}/log.txt') if ' w ' in l]; B=[(float(x[0])/1e6,x[2],x[3]) for x in B if len(x)==4]; B=[x for x in B if float(k)<=x[0]<=end]
port=lambda L,p:[x for x in L if x[1] in p]
for n,p in(('music chip',('00','01')),('speech control',('40',)),('speech data',('80',))):
    a,b=port(A,p),port(B,p); a=[x for x in a if x[0]>float(k)+0.05]; print(s,k,n,'writes',len(a),'MAME',len(b))
    sa,sb=[x[2] for x in a],[x[2] for x in b]
    if sa and sb: m=difflib.SequenceMatcher(None,sa[:6000],sb[:6000],autojunk=False).ratio() if len(sa)<9000 else 0; print('   same',round(m,3),sorted(set(sa))[:12],sorted(set(sb))[:12] if len(set(sb))<13 else '')
