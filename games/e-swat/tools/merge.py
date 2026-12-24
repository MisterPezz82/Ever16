"""The arcade program as one plain image: code words from the state that runs them, everything else as data reads see it."""
import pickle
C,_=pickle.load(open('build/trace.pkl','rb')); O=[open('build/op_%s.bin'%n,'rb').read() for n in('main','irq')]; p=bytearray(open('build/data.bin','rb').read()); own=bytearray(0x80000)
for s in(0,1):
    for a,(n,t,w) in C[s].items():
        for b in range(a,a+n):
            assert own[b] in(0,s+1),hex(a); own[b]=s+1; p[b]=O[s][b]
for v in range(8,0x100): p[v]=open('build/data.bin','rb').read()[v]
p[0:8]=(0xffff0000).to_bytes(4,'big')+(0x46c).to_bytes(4,'big')
p[0x600]=O[0][0x600] if own[0x600] else p[0x600]
open('build/prog.bin','wb').write(p); open('build/own.bin','wb').write(own); print('code bytes',own.count(1),own.count(2))
# a set for MAME's unencrypted board, to compare the plain program with the real one
import os,shutil
b=[l.split() for l in open('build/boot.txt')]; st={x[1]:bytes.fromhex(x[2]) for x in b}
q=bytearray(p); q[0x400:0x46c]=b'\x4e\x71'*54
q[0x400:0x408]=st['0'][:8]; q[0x40e:0x424]=st['408'][0xe:0x24]; q[0x44e:0x466]=st['448'][0x4e:0x66]; q[4:8]=(0x400).to_bytes(4,'big')
r=open('build/data.bin','rb').read(); os.makedirs('build/rom/eswatd',exist_ok=True)
for f in os.listdir('rom'):
    if f.startswith(('mpr','315','epr-12617')): shutil.copy('rom/'+f,'build/rom/eswatd/'+f)
for f in('epr-12659.a2','epr-12658.a1'):
    d=open('rom/'+f,'rb').read(); o=0 if d[:64]==r[0:128:2] else 1; assert d==r[o::2]
    open('build/rom/eswatd/bootleg_'+f,'wb').write(q[o::2])
