"""blackstrip.py run ...: pictures of a replay with a black strip at the left or right edge (all but the odd dot black over the height of the scenery, next to scenery)"""
import sys,glob,re; import numpy as np; from PIL import Image
for run in sys.argv[1:]:
    fr={int(l.split()[0]):int(l.split()[2]) for l in open(f'build/play/{run}/frames.txt') if len(l.split())>2}; out=[]; n=0
    for f in sorted(glob.glob(f'build/play/{run}/s*.png')):
        k=int(re.findall(r's(\d+)\.png',f)[0]); a=np.asarray(Image.open(f).convert('RGB').resize((320,224),0)).max(2)[24:200]>0; n+=1; c=a.mean(0)
        L=c[:5].max()<.12 and c[8:40].mean()>.4; R=c[315:].max()<.12 and c[280:312].mean()>.4
        if L or R: out.append((k,fr.get(k),'L' if L else 'R'))
    print(run,n,'pictures, with a strip:',len(out),out[:3],out[-3:] if len(out)>3 else '')
