"""shift.py recA recB s [from]: is frame f of A the same as frame f+s of B? By kind of memory; the tiles are left out of the count of frames that agree in everything"""
import sys; sys.path[:0]=['study']; import runpy
src=open('study/same.py').read().split('\nA,B=')[0]; exec(src)
A,B=load(sys.argv[1]),load(sys.argv[2]); s=int(sys.argv[3]); a=int(sys.argv[4]) if len(sys.argv)>4 else 900; R=[f for f in range(a,min(len(A),len(B))-2)]
for i,n in enumerate(('tiles','text','colours','sprites','state 200800','players')): d=[f for f in R if A[f][i]!=B[f+s][i]]; print(n,'of',len(R),'differ',len(d),d[:6])
