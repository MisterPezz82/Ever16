"""Follow the arcade program from its entry points through both decryption states, and list which words are code."""
import re,subprocess,sys,pickle
A=['build/op_main.bin','build/op_irq.bin']; O=[open(f,'rb').read() for f in A]; D=open('build/data.bin','rb').read()
def parse(txt):
    r={}
    last=None
    for l in txt.splitlines():
        m=re.match(r'^ *([0-9a-f]+):\t((?:[0-9a-f]{4} ?)+) *\t(.*)$',l)
        if m: last=int(m[1],16); r[last]=[len(m[2].split())*2,m[3].strip()]
        else:
            m=re.match(r'^ *([0-9a-f]+):\t((?:[0-9a-f]{4} ?)+) *$',l)
            if m and last is not None: r[last][0]+=len(m[2].split())*2
    return r
dis=[]
for f in A: dis.append(parse(subprocess.run(['m68k-linux-gnu-objdump','-D','-b','binary','-m','m68k:68000',f],capture_output=True,text=True).stdout))
def at(s,a):
    if a not in dis[s]:
        t=parse(subprocess.run(['m68k-linux-gnu-objdump','-D','-b','binary','-m','m68k:68000','--start-address=%d'%a,'--stop-address=%d'%min(a+600,0x80000),A[s]],capture_output=True,text=True).stdout)
        for k in t: dis[s].setdefault(k,t[k])
    return dis[s].get(a)
code=[{},{}]; bad=[]; pcread=[]; tables=[]; indirect=[]; ptrs={}
def run(s,seeds,why):
    todo=[(x,why) for x in seeds]
    while todo:
        a,w=todo.pop()
        while True:
            if a in code[s]: break
            i=at(s,a) if a<0x80000 and not a&1 else None
            if i is None or i[1].startswith('.short'): bad.append((s,hex(a),w,i)); break
            n,t=i; code[s][a]=(n,t,w); op=t.split()[0]; 
            m=re.search(r'0x([0-9a-f]+)$',t)
            if re.match(r'^(b(ra|sr|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le)[sbwl]?|db\w+|jsr|jmp)$',op) and m and '%pc' not in t and '%a' not in t: todo.append((int(m[1],16),hex(a)))
            if '%pc@' in t:
                m=re.search(r'%pc@\(0x([0-9a-f]+)(,?)',t); x=int(m[1],16)
                if op in('jmp','jsr') and not m[2]: todo.append((x,hex(a)))
                elif op in('jmp','jsr'): 
                    tables.append((s,a,x,t)); y=x        # a row of branches
                    while (at(s,y) or [0,'.'])[1].startswith(('bra','jmp','jsr')): todo.append((y,'table '+hex(a))); y+=at(s,y)[0]
                elif op in('pea','lea'):
                    ptrs.setdefault(x,[]).append((s,a,t)); y=x
                    if op=='pea': todo.append((x,'pea '+hex(a)))
                    while (at(s,y) or [0,'.'])[1].startswith(('bra','jmp 0x')): todo.append((y,'row '+hex(a))); y+=at(s,y)[0]
                else: pcread.append((s,a,x,t))
            elif op in('jmp','jsr') and '@' in t: indirect.append((s,a,t))
            m=re.search(r'#(\d+),%(?:a\d|fp)@\((?:2)\)$',t)
            if m and op=='movel' and int(m[1])<0x40000: todo.append((int(m[1]),'handler '+hex(a)))
            for m in re.finditer(r'#(\d+)|0x([0-9a-f]+)',t):
                v=int(m[1]) if m[1] else int(m[2],16)
                if 0x400<=v<0x80000 and op in('movel','lea','pea','moveal'): ptrs.setdefault(v,[]).append((s,a,t))
            if op in('rts','rte','jmp') or re.match(r'^bra[sbwl]?$',op): break
            a+=n
def tryrun(v,why):
    global bad
    keep=set(code[0]); b0=len(bad); run(0,[v],why)
    if len(bad)>b0:
        print('refused',hex(v),why,bad[b0:][:1]); bad=bad[:b0]
        for k in set(code[0])-keep: del code[0][k]
        refused.add(v)
    else: print('from',hex(v),why)
refused=set()
W=lambda a:int.from_bytes(D[a:a+2],'big'); L=lambda a:int.from_bytes(D[a:a+4],'big')
if __name__=='__main__':
    run(0,[0x46c],'reset'); run(1,[0x7dc,0x85e,0x866],'irq'); run(0,[0x7dc+0],'x') if 0 else None
    n=L(0x27aac)>>16; print('objects',n+0)
    for i in range(n): p=L(0x27aae+4*i);  
    for i in range(n): run(0,[L(L(0x27aae+4*i)+2)],'object %d'%i)
    run(0,[int(x,16) for x in '1018e 19506 1b786 1e582 2136 5058 744a 7f34 ae0e af2a e3be e8a6 eba2 10a98 1109c 128a6 15648 1565a 15d52 15d68 15d7a 15d8c 15d9e 15daa 15dec 15e1a 1785a 19546 195b6 195c8 195dc 19676 196e2 1a81e 1e6c2 1e70e 1e76a 234e8 24262 24282 24296 242ba 242d4 242f0 24c3a 24c5e 24c80 24cee 24d14 24d38 24da6 24dc6 24de6'.split()],'by eye')
    pad=lambda v:0xc90<=v<0x25000 and not v&1 and v not in refused and O[0][v-4:v]==b'\x4e\x71\x4e\x71' and at(0,v) and not at(0,v)[1].startswith('.')
    more=1
    while more:
        n0=len(code[0]); own=set()
        for a,(n,_,_) in code[0].items(): own.update(range(a,a+n))
        for a in range(0x400,0x50000,2):
            if a not in own and L(a) not in code[0] and pad(L(a)): tryrun(L(a),'data %x'%a)
        for a,(n,t,_) in list(code[0].items()):
            for m in re.finditer(r'#(\d+)',t):
                v=int(m[1])
                if v>0x1000 and v not in code[0] and pad(v) and t.startswith('movel'): tryrun(v,'imm %x'%a)
        for a in range(0xc90,0x25000,2):
            if O[0][a:a+2]==b'\x60\x00' and O[0][a+4:a+6]==b'\x60\x00':
                for v in(a,a+4):
                    if v not in code[0] and v not in refused and v not in own: tryrun(v,'row')
        more=len(code[0])>n0
    for a in [L(0xa60e+4*i) for i in range(4)]: run(0,[a],'a60e')
    print('code',[len(c) for c in code],'bad',len(bad)); [print(b) for b in bad[:30]]
    print('pcread'); [print(hex(a),hex(x),t) for s,a,x,t in pcread]
    print('tables'); [print(s,hex(a),hex(x),t) for s,a,x,t in tables]
    print('indirect'); [print(s,hex(a),t) for s,a,t in indirect]
    pickle.dump((code,ptrs),open('build/trace.pkl','wb'))
