"""sprite dots per line from a dump: lines.py play-dir sat-address"""
import sys,struct
M=open(sys.argv[1]+'/ram.bin','rb').read()[131076+2048:]; a=int(sys.argv[2],16)&0xffff
S=[]; k=0
for i in range(80):
    y,sz,t,x=struct.unpack('>4H',M[a+i*8:a+i*8+8]); w=((sz>>10)&3)*8+8; h=((sz>>8)&3)*8+8; S.append((x-128,y-128,w,h,t))
    if not sz&127: break
L=[sum(s[2] for s in S if s[1]<=l<s[1]+s[3]) for l in range(224)]
print(len(S),'sprites; lines over 320:',[(l,L[l]) for l in range(224) if L[l]>320])
for s in S: 
    if s[1]<=140<s[1]+s[3]: print(s[:4],hex(s[4]))
