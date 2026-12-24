# hot.sh run routine [n]: the busiest lines of a routine, from its profile
cd "$(dirname "$0")/.."; m68k-linux-gnu-objdump -d -l --no-show-raw-insn build/host.elf > build/dis.txt; python3 - "$@" <<'P'
import sys,re,collections
r,fn=sys.argv[1:3]; n=int((sys.argv[3:] or [45])[0]); prof={}; t=0
for l in open(f'build/play/{r}/prof.txt'): a,c=l.split(); prof[int(a,16)&0xffffff]=int(c); t+=int(c)
cur=None; line=None; C=collections.Counter()
for l in open('build/dis.txt'):
    m=re.match(r'^([0-9a-f]+) <(\S+)>:',l)
    if m: cur=m[2]; continue
    m=re.match(r'^/?\S*?([\w.]+):(\d+)',l)
    if m: line=(m[1],int(m[2])); continue
    m=re.match(r'^\s*([0-9a-f]+):\t',l)
    if m and cur==fn: C[line]+=prof.get(int(m[1],16)&0xffffff,0)
src={f:open(f'host/{f}',encoding='utf8').read().split('\n') for f in('game.c','crt.S')}
for k,c in C.most_common(n): print('%.2f%% %s:%d %s'%(100*c/t,*k,src.get(k[0],['']*9999)[k[1]-1].strip()[:130]))
P
