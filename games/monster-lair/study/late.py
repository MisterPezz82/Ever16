"""late.py [folder] rec ...: how often the picture was late in build/play, per 100 frames of the recording from frame FROM"""
import re,sys,os
F=int(os.environ.get('FROM','0'))
for n in sys.argv[1:]:
    p=0; o={}; last=0
    for l in open(f'build/play/{n}/frames.txt'):
        r=int(re.search(r'rec (\d+)',l).group(1)); a=int(re.search(r'late (\d+)',l).group(1))
        if r>=F: o[r//100]=o.get(r//100,0)+a-p; last=r
        p=a
    print(n,' '.join(f'{k*100}:{v}' for k,v in sorted(o.items())))
