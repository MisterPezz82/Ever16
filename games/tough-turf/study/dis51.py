"""dis51.py: the 8751's program, followed from reset and the interrupt vectors"""
M=open('build/rgn_mcu.bin','rb').read()
S={0x81:'SP',0x82:'DPL',0x83:'DPH',0x87:'PCON',0x88:'TCON',0x89:'TMOD',0x8a:'TL0',0x8b:'TL1',0x8c:'TH0',0x8d:'TH1',0x90:'P1',0x98:'SCON',0xa0:'P2',0xa8:'IE',0xb0:'P3',0xb8:'IP',0xd0:'PSW',0xe0:'A',0xf0:'B',0x80:'P0'}
d=lambda v:S.get(v,'%02x'%v)
def bit(v): return ('%s.%d'%(d(v&0xf8),v&7)) if v>=0x80 else '%02x.%d'%(0x20+(v>>3),v&7)
R=['@R0','@R1']+['R%d'%i for i in range(8)]
def ins(a):
    o,b,c=M[a],M[a+1&4095],M[a+2&4095]; rel=lambda v,n:(a+n+(v-256 if v>127 else v))&0xffff; h,l=o>>4,o&15
    if l==1: t=(a+2&0xf800)|(o>>5)<<8|b; return 2,('ACALL' if o&16 else 'AJMP')+' %04x'%t,t,not o&16
    T={0:(1,'NOP'),2:(3,'LJMP'),3:(1,'RR A'),4:(1,'INC A'),0x12:(3,'LCALL'),0x13:(1,'RRC A'),0x14:(1,'DEC A'),0x22:(1,'RET'),0x32:(1,'RETI'),0x23:(1,'RL A'),0x33:(1,'RLC A'),0xe4:(1,'CLR A'),0xf4:(1,'CPL A'),0xc4:(1,'SWAP A'),0xd4:(1,'DA A'),0x73:(1,'JMP @A+DPTR'),0x83:(1,'MOVC A,@A+PC'),0x93:(1,'MOVC A,@A+DPTR'),0x84:(1,'DIV AB'),0xa4:(1,'MUL AB'),0xa3:(1,'INC DPTR'),0xe0:(1,'MOVX A,@DPTR'),0xe2:(1,'MOVX A,@R0'),0xe3:(1,'MOVX A,@R1'),0xf0:(1,'MOVX @DPTR,A'),0xf2:(1,'MOVX @R0,A'),0xf3:(1,'MOVX @R1,A'),0xc3:(1,'CLR C'),0xd3:(1,'SETB C'),0xb3:(1,'CPL C')}
    if o in(2,0x12): return 3,T[o][1]+' %02x%02x'%(b,c),b<<8|c,o==2
    if o in T: return T[o][0],T[o][1],None,o in(0x22,0x32,0x73)
    if o in(0x10,0x20,0x30): return 3,{0x10:'JBC',0x20:'JB',0x30:'JNB'}[o]+' %s,%04x'%(bit(b),rel(c,3)),rel(c,3),0
    if o in(0x40,0x50,0x60,0x70,0x80): return 2,{4:'JC',5:'JNC',6:'JZ',7:'JNZ',8:'SJMP'}[h]+' %04x'%rel(b,2),rel(b,2),o==0x80
    if o==0x90: return 3,'MOV DPTR,#%02x%02x'%(b,c),None,0
    if o in(0x72,0x82,0xa0,0xb0,0xa2,0x92,0xb2,0xc2,0xd2): return 2,{0x72:'ORL C,',0x82:'ANL C,',0xa0:'ORL C,/',0xb0:'ANL C,/',0xa2:'MOV C,',0x92:'MOV bit=C ',0xb2:'CPL ',0xc2:'CLR ',0xd2:'SETB '}[o]+bit(b),None,0
    if o in(0xc0,0xd0): return 2,('PUSH ' if o==0xc0 else 'POP ')+d(b),None,0
    if h in(4,5,6) and l in(2,3): n={4:'ORL',5:'ANL',6:'XRL'}[h]; return (2,n+' %s,A'%d(b),None,0) if l==2 else (3,n+' %s,#%02x'%(d(b),c),None,0)
    x=R[l-6] if l>=6 else None
    if h==0xb: 
        if l==4: return 3,'CJNE A,#%02x,%04x'%(b,rel(c,3)),rel(c,3),0
        if l==5: return 3,'CJNE A,%s,%04x'%(d(b),rel(c,3)),rel(c,3),0
        return 3,'CJNE %s,#%02x,%04x'%(x,b,rel(c,3)),rel(c,3),0
    if h==0xd:
        if l==5: return 3,'DJNZ %s,%04x'%(d(b),rel(c,3)),rel(c,3),0
        if l>7: return 2,'DJNZ %s,%04x'%(x,rel(b,2)),rel(b,2),0
        return 1,'XCHD A,'+x,None,0
    if h==7:
        if l==4: return 2,'MOV A,#%02x'%b,None,0
        if l==5: return 3,'MOV %s,#%02x'%(d(b),c),None,0
        return 2,'MOV %s,#%02x'%(x,b),None,0
    if h==8:
        if l==5: return 3,'MOV %s,%s'%(d(c),d(b)),None,0
        return 2,'MOV %s,%s'%(d(b),x),None,0
    if h==0xa: return 2,'MOV %s,%s'%(x,d(b)),None,0
    n={0:'INC',1:'DEC',2:'ADD A,',3:'ADDC A,',4:'ORL A,',5:'ANL A,',6:'XRL A,',9:'SUBB A,',0xc:'XCH A,',0xe:'MOV A,',0xf:'MOV '}[h]
    if l==4: return 2,n+'#%02x'%b,None,0
    if l==5: return 2,(n+d(b) if h!=15 else 'MOV %s,A'%d(b)) if h>1 else n+' '+d(b),None,0
    return 1,(n+x if h!=15 else 'MOV %s,A'%x) if h>1 else n+' '+x,None,0
todo=[0,3,0xb,0x13,0x1b,0x23]; seen={}
while todo:
    a=todo.pop()
    while a<4096 and a not in seen:
        n,t,j,stop=ins(a); seen[a]=(n,t)
        if j is not None and j<4096: todo.append(j)
        if stop: break
        a+=n
p=None
for a in sorted(seen):
    n,t=seen[a]
    if p is not None and a!=p: print('---')
    print('%04x %-9s %s'%(a,M[a:a+n].hex(),t)); p=a+n
