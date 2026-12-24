"""bottomcmp.py runs...: the three rows of the score (from line 200) against the arcade's drawing: worst pictures by mean difference"""
import sys,glob; sys.path[:0]=['tools','sim']
import numpy as np
from PIL import Image
from compare import model,lab
for r in sys.argv[1:]:
    o=[]
    for f in sorted(glob.glob(f'build/play/{r}/d*.bin'))[::2]:
        try: i=np.asarray(Image.open(f[:-3]+'png').convert('RGB').resize((320,224),0))
        except Exception: continue
        d=np.abs(lab(model(f)[0][196:])-lab(i[196:])).sum(2); o.append((round(float((d>.35).mean()),3),f[-9:-4]))
    print(r,'share of the rows far off, worst:',sorted(o,reverse=True)[:4])
