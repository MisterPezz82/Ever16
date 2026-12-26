"""waits.py run...: runs of pictures in which the arcade waited (rec stands still): emulator frame, recording frame, scene, how many"""
import sys,re
for run in sys.argv[1:]:
    p=None; W=[]
    for l in open(f'build/play/{run}/frames.txt'):
        n=int(l.split()[0]); r=int(re.search(r'rec (\d+)',l)[1]); f=re.search(r'fit (\d+)',l)[1]
        if p==r and r>0:
            if W and n-W[-1][3]<=4: W[-1][2]+=1; W[-1][3]=n
            else: W.append([n,r,1,n,f])
        p=r
    print(run,sum(w[2] for w in W),' '.join(f'{w[0]}/{w[1]}/f{w[4]}:{w[2]}' for w in W))
