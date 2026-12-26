"""bytes.py TAG scene...: speech commands and note commands of the board (mine_0TAG.txt) against MAME's, first 29.5 s"""
import difflib,sys
def ev(p):
    s=[];n=[];a=None
    for l in open(p):
        w=l.split()
        if len(w)==4 and w[1]=='w' and float(w[0])<29.5e6:
            if w[2]=='40': s.append(w[3])
            elif w[2]=='00': a=w[3]
            elif w[2]=='01' and a=='08': n.append(w[3])
    return s,n
for s in sys.argv[2:]:
    A=ev(f'build/snd/{s}/log.txt'); B=ev(f'build/snd/{s}/mine_0{sys.argv[1]}.txt'); print(s,'speech',len(A[0]),len(B[0]),'same' if A[0]==B[0] else 'DIFFERENT','notes',len(A[1]),len(B[1]),'alike %.4f'%difflib.SequenceMatcher(None,A[1],B[1],autojunk=False).ratio())
