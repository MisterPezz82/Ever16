import struct,collections,sys
S={l.split()[2]:int(l.split()[0],16)&0xffff for l in open('build/syms.txt')}
d=open(sys.argv[1]+'/ram.bin','rb').read(); T=struct.unpack('>32768H',d[:65536]); W=d[131076+2048:]
u=lambda n,k:struct.unpack('>%dH'%k,W[S[n]:S[n]+2*k])
sk=u('slotkey',800); rf=u('refs',800); sh=u('shadow',4096); cw=u('cellword',4096)
print('used',sum(r>0 for r in rf),'refs sum',sum(rf),'fq',u('fq_in',1),u('fq_out',1),'njobs',u('njobs',1), 'textunits',u('tunits',1),W[S['textmode']])
print('fg words',len(set(cw[:2048])),'bg',len(set(cw[2048:])),'pagesel',['%04x'%x for x in u('pagesel',2)])
bad=[(i,'%04x'%cw[i],sh[i],'%04x'%sk[sh[i]]) for i in range(4096) if sh[i] and sk[sh[i]]&0x1fff!=cw[i]&0x1fff]
print('cells pointing at wrong key',len(bad),bad[:6])
print('bg row 5',['%04x'%x for x in cw[2048+320:2048+340]])
