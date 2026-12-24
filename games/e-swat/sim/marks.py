"""marks.py run [from to]: console clocks spent in each part, average and the 95th percentile (a picture is 128,000)"""
import sys,collections
nm={2:'build',3:'colours',4:'map+text',5:'map end',6:'sprites',7:'emit',9:'objects',1:'interrupt',10:'idle'}
for run in sys.argv[1].split(','):
    A,B=(int(x) for x in (sys.argv[2:4] or (800,10**9))); d=collections.defaultdict(list)
    for l in open(f'build/play/{run}/marks.txt'):
        q=l.split()
        if len(q)==3 and q[1].isdigit() and A<=int(q[0])<B: d[int(q[1])].append(int(q[2]))
    print(run,' '.join('%s %d/%d'%(nm[k],sum(v)//len(v),sorted(v)[len(v)*95//100]) for k,v in sorted(d.items()) if k in nm))
