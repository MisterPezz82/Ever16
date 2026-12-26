"""sprite dots on the busiest line with the cut in build/cut.pkl: python study/lines.py rec ..."""
import sys; sys.path[:0]=['tools','study']; import survey; from survey import *
if __name__=='__main__':
    with mp.Pool(4) as p: Q=p.map(job,sys.argv[1:])
    for n,O in zip(sys.argv[1:],Q):
        for k,o in O.items():
            if 15<=k<=28: a=np.array(o['line2']); print(n,NAMES[k],'over 304 %.1f%% lines %.2f a picture, pieces %d/%d'%(100*(a>304).mean(),np.mean(o['over']),np.median(o['pieces']),max(o['pieces'])))
