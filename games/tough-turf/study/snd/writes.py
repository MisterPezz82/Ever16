"""the notes and speech commands our Z80 sends its chips, against MAME's, in order"""
import sys,difflib
s,skip,ln=sys.argv[1],sys.argv[2],float(sys.argv[3]); k=float(skip)*1e6
def rd(p,lo,hi):
    r=[];a=None
    for l in open(p):
        w=l.split()
        if len(w)<4 or w[1]!='w': continue
        t=float(w[0])
        if w[2]=='00': a=w[3]
        elif w[2]=='01' and a!='14' and lo<=t<hi: r.append(('fm',a,w[3]))
        elif w[2]=='40' and lo<=t<hi: r.append(('ctl',w[3]))
    return r
A=rd(f'build/snd/{s}/log.txt',k,k+ln*1e6); B=rd(f'build/snd/{s}/mine_{skip}.txt',k,k+ln*1e6)
m=difflib.SequenceMatcher(None,A,B,autojunk=False) if len(A)<6000 else None
print(s,skip,'MAME',len(A),'mine',len(B),'alike %.4f'%m.ratio() if m else '', 'speech MAME',[x[1] for x in A if x[0]=='ctl'],'mine',[x[1] for x in B if x[0]=='ctl'])
