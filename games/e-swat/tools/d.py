"""d.py from-to ...: show traced code (python tools/d.py 1540-1600 [i:7dc-900])"""
import sys,re
F={}
def load(s):
    if s in F: return F[s]
    r={}
    for l in open('build/%s.dis'%s):
        p=l.rstrip('\n').split('\t')
        if len(p)>=3 and re.match(r' *[0-9a-f]+:$',p[0]): r[int(p[0].strip()[:-1],16)]=p[2].strip().replace('0xffff','~')
    F[s]=r; return r
for a in sys.argv[1:]:
    s='main'
    if a[:2]=='i:': s='irq'; a=a[2:]
    lo,hi=[int(x,16) for x in a.split('-')]; r=load(s); o=['%x: %s'%(k,v) for k,v in r.items() if lo<=k<hi and v!='nop']
    print('\n'.join(' | '.join(o[i:i+4]) for i in range(0,len(o),4))); print('--')
