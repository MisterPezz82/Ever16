"""time.py run from to: where the console's time goes, in 68000 cycles (127,800 a picture). Mean and worst of each step"""
import sys,collections
run,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); N={1:'vblank',2:'build',3:'palettes',4:'back+text',5:'scan+recol',6:'sprites',7:'emit',9:'objects',10:'wait'}
D=collections.defaultdict(list)
for l in open(f'build/play/{run}/marks.txt'):
    if len(l.split())!=3: continue
    f,k,t=map(int,l.split())
    if a<=f<=b: D[k].append(t)
print(run,a,b,' '.join('%s %d/%d'%(N.get(k,k),sum(v)/len(v),max(v)) for k,v in sorted(D.items())))
