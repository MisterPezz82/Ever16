"""the comparison pictures of release/pictures, from the replays in build/play (tools/many.sh ... EVERY=250): python study/sheets.py. Per round one moment of the platform part, of the way through the air and of the boss"""
import subprocess,sys,os,re; os.makedirs('release/pictures',exist_ok=True)
def states(n):
    S=[]; 
    for l in open(f'build/rec/{n}/frames.txt'):
        m=re.match(r'(\d+) round (\d+) c910 (..) .* c006 (..)',l)
        if m: S.append((int(m[1]),int(m[2]),int(m[3],16),int(m[4],16)))
    return S
def moments(n,rd):
    S=states(n); first=int(re.search(r'FIRST (\d+)',open(f'build/rec/{n}/frames.txt').read())[1]); snaps=[(int(l.split()[0]),int(l.split()[2])) for l in open(f'build/play/{n}/frames.txt') if l[0].isdigit() and int(l.split()[0])%250==0 and os.path.exists(f'build/play/{n}/s{int(l.split()[0]):05d}.png')]
    out=[]
    for part in (0,0x80,0xc0):
        ok=[]
        for i,(f,r,p,sh) in enumerate(S):
            end=S[i+1][0] if i+1<len(S) else f
            if r==rd and p==part and sh: ok+=[a for a,b in snaps if f+150<b+first-1<end-100]
        out.append(ok[len(ok)*(1 if part else 1)//2] if ok else None)
    return out
J=[]
for rd in range(1,15):
    for lab,s in zip(('platforms','in the air','boss'),moments('r%d'%rd,rd)):
        if s: J.append(f'r{rd}:r{rd}:{s}:Round {rd}, {lab}')
        else: print('none',rd,lab)
for k in range(0,len(J),6): subprocess.run([sys.executable,'study/sheet.py',f'release/pictures/Monster Lair - arcade and core {k//6+1}.png',*J[k:k+6]],check=True)
