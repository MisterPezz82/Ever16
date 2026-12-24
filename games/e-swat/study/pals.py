"""which palettes change, and when; which priorities are used"""
import sys; sys.path[:0]=['tools']
from capture import *; import collections,multiprocessing as mp
def job(n):
    C=Cap(n); out=[]; slots=collections.defaultdict(collections.Counter); modes=collections.Counter(); pr=collections.Counter()
    first=None; tile=collections.Counter(); spr=collections.Counter()
    for i in range(C.n):
        c=C[i]; w=c['w']; m=w[0x466]<<8|w[0x467] if False else w[0x467]; key=(int(w[0x466]),int(w[0x467]),int(w[0x45b]),int(w[0x45d])); modes[key]+=1
        p=c['pal']; tile[p[:1024].tobytes()]+=1; spr[p[1024:].tobytes()]+=1
        for s in range(128): slots[s][p[s*8:s*8+8].tobytes()]+=1
        for s in range(64): slots[128+s][p[1024+s*16:1040+s*16].tobytes()]+=1
        for a in sprites(c['sp']): pr[int(a[4])>>6&3]+=1
    return n,C.n,modes,len(tile),len(spr),{s:len(v) for s,v in slots.items() if len(v)>1},pr
if __name__=='__main__':
    with mp.Pool(16) as p:
        for r in p.imap(job,['demo']+[str(i) for i in range(15)]): print(*r)
