"""after LINES=1 replays: how often a line asks for more than 320 sprite dots, by scene"""
import sys,collections; sys.path.insert(0,'tools'); from keys import NAMES
A=collections.Counter(); B=collections.defaultdict(list)
for r in sys.argv[1:]:
    F=[l.split() for l in open(f'build/play/{r}/frames.txt')]; last=int(F[-1][2])
    for l in F:
        if int(l[2])<last: A[int(l[-1])]+=1
    for l in open(f'build/play/{r}/lines.txt'):
        q=l.split()
        if int(F[int(q[0])-1][2])<last: B[int(q[2])].append((int(q[4]),int(q[6]),int(q[8])))
for k in sorted(A):
    v=B[k]; hi=sum(x[2]<200 for x in v); print(NAMES[k],A[k],'over %.1f%%, above the bottom text %.1f%%, lines %.0f, most %d'%(100*len(v)/A[k],100*hi/A[k],sum(x[0] for x in v)/max(1,len(v)),max([x[1] for x in v] or [0])))
