"""changes.py out.png [N] run:rec[:from-to]...: each change of scene of the recording, N pictures of it: the arcade's above, below the console's nearest one of the same step. frames from-to are the recording's"""
import sys,re,pickle; sys.path[:0]=['tools','study']; from cmpsheet import *; from need import key,NAMES
from PIL import ImageDraw
out=sys.argv[1]; A=sys.argv[2:]; N=int(A.pop(0)) if A[0].isdigit() else 8
D=pickle.load(open('build/dissolve.pkl','rb')); rows=[]; seen=set()
for a in A:
    p=a.split(':'); run,rec=p[:2]; lo,hi=map(int,p[2].split('-')) if len(p)>2 else (0,1e9)
    fr={}
    for l in open(f'build/play/{run}/frames.txt'):
        r=int(re.search(r'rec (\d+)',l)[1]); n=int(l.split()[0]); fr[r]=n        # the last picture before the arcade goes on
    runs=[]
    for d in D:
        if d['rec']!=rec: continue
        s=[d['start']]+d['seq']; ch=[int((s[i+1]!=s[i]).sum()) for i in range(len(s)-1)]; i=0
        while i<len(ch):
            if 0<ch[i]<1000:
                j=i
                while j<len(ch) and 0<ch[j]<1000: j+=1
                if j-i>8: runs.append(d['f']+i)
                i=j
            else: i+=1
    r=Rec(rec)
    for f in runs:
        if not lo<=f<=hi: continue
        row=[]; name=None
        for k in range(N):
            g=f-1+round(k*23/(N-1)); r.to(g); c=r.get(); name=name or key(c); n=next((fr[x] for x in range(g,g-4,-1) if x in fr),0)
            # what is in the arcade's memory at step g is on the console's screen one or two pictures after it was told of it
            a=soft(picture(c)); best=None
            for m in range((n or 0)-1,(n or 0)+4):
                try: q=snap(f'build/play/{run}/s{m:05d}.png')
                except Exception: continue
                e=np.abs(soft(q)-a).mean()
                if best is None or e<best[0]: best=(e,q)
            if best is None: break
            row.append((picture(c),*best))
        if len(row)==N: rows.append((f'{rec} {f} scene {name}',row)); print(rec,f,name,' '.join('%.1f'%x[1] for x in row))
O=Image.new('RGB',(N*324,len(rows)*462),(90,90,90)); T_=ImageDraw.Draw(O)
for i,(t,row) in enumerate(rows):
    for k,(m,e,q) in enumerate(row): O.paste(Image.fromarray(m),(k*324,i*462)); O.paste(Image.fromarray(q),(k*324,i*462+226))
    T_.text((4,i*462+451),t,fill=(255,255,255))
O.save(out)
