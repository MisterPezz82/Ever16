# SPDX-License-Identifier: GPL-3.0-or-later
"""Collects what the converter needs besides the owner's ROMs: python make-data.py GAME WORKSHOP [TESTED FILE]
GAME: riot-city, e-swat, alien-syndrome, shinobi, monster-lair or tough-turf. WORKSHOP: a folder whose build/ holds the results of that game's tools (trace.pkl, fit.pkl and so on).
TESTED FILE: what the converter has to arrive at, if it isn't in WORKSHOP/private under its own name.
Writes data/GAME.json and data/GAME.bin. They hold the console code, addresses to change, and our colour choices. Where the arcade's own
colours or instructions are needed, they hold only the place in the ROMs where the converter finds them."""
import sys,json,zlib,pickle,struct,re,hashlib
from pathlib import Path
import numpy as np
game,shop=sys.argv[1],Path(sys.argv[2])/'build'; batch={'shinobi':'Shinobi.s16','monster-lair':'Monster Lair.s16','tough-turf':'Tough Turf.s16'}; here=Path(__file__).resolve().parent; own=here.parent/'games'/game/'build'
blob=bytearray(); info={}
def put(b): r=[len(blob),len(b)]; blob.extend(b); return r
def runs(l):
    """a rising list of addresses as steps"""
    return [b-a for a,b in zip([0]+l,l)]
P=(shop/'prog.bin').read_bytes(); L=lambda a:int.from_bytes(P[a:a+4],'big')
code={'riot-city':0x40000,'e-swat':0x50000}.get(game,0); f=(own/'fills.bin').read_bytes() if game in('riot-city','e-swat','shinobi') else b''      # the others' console code repeats nothing
info['fills']=[[a-code,b,n] for a,b,n in struct.iter_unpack('>3I',f)]; info['host']=put((own/'host.bin').read_bytes())
if game=='riot-city':
    seen=set()
    for m in re.finditer(r'(?m)^ *([0-9a-f]+):\t((?:[0-9a-f]{4} )+) *\t(.*)$',(shop/'prog.dis').read_text()):
        a=int(m[1],16)
        if a>=0x28000: break
        if re.search(r'0xf[0-9a-b][0-9a-f]{4}\b|#(164[45]\d{4}|16384000)\b',m[3]): seen.add(a)
    ok=lambda v:v in(0xf00021,0xf00007,0xf20001,0xf20003,0xf80001,0xf81001,0xf81003,0xf81007,0xf82001,0xf82003) or 0xf40000<=v<0xf40800 or 0xf60000<=v<0xf61000 or 0xfa0000<=v<0xfb1000
    info['moved']=runs([i for i in range(0,0x28000,2) if ok(L(i)) and any(i-k in seen for k in(2,4,6,8))])
    info['freeplay']=P.index(b'FREE PLAY \xff')
    k=list(pickle.load(open(shop/'cut.pkl','rb'))[1]); z=sorted(k); info['order']=[z.index(x)//16 for x in k[::16]] if len(k)%16 else 0; assert [y for i in info['order'] for y in z[16*i:16*i+16]]==k
    def fits(path):
        out=b''
        for o in pickle.load(open(path,'rb')):
            assert o['cols'][0][0]==0; h=0xffff      # a checksum by which the console code knows a palette set
            for i,w in enumerate(o['pal'][:1024]):
                if 856<=i<880: continue
                h=((h<<1)|(h>>15))&0xffff; h^=int(w)
            cr=[]
            for l in range(4): cr+=[0]+o['cols'][l]
            lut=np.array(o['lut'],np.uint8); s=lut[1024:].reshape(64,16); s[:,0]=0; s[:,15]=0
            x=np.array(o['xlut'],np.uint8); x[:,0]=0; x[:,15]=0
            out+=struct.pack('>HH64H',h,o['scene'],*cr)+bytes(int(v) for v in o['line'])+bytes(o['xline'])+bytes(3)+lut.tobytes()+x.tobytes()
        return out
    info['fit']=put(fits(shop/'fit.pkl')); info['plain']=put(fits(shop/'f_single.pkl')); result='Riot City.rct'
elif game=='alien-syndrome' or game in batch:
    F=pickle.load(open(shop/'fit.pkl','rb')); N=len(F)//2; pool={}; fl=[]; refs={}; rl=[]
    def one(b): return pool.setdefault(b,len(pool))
    def where(ref):
        r=[]; i=0
        while i<2048:
            n=0; at=-1
            while i+n<2048:
                q=P.find(ref[2*i:2*i+2*n+2],max(at,0))
                while q>=0 and q&1: q=P.find(ref[2*i:2*i+2*n+2],q+1)
                if q<0: break
                at=q; n+=1
            if not n: r.append([-1,ref[2*i]<<8|ref[2*i+1]]); i+=1; continue      # a colour the program works out while it runs: nowhere in the ROMs, so it is written down here
            r.append([at,n]); i+=n
        return r
    for i,o in enumerate(F):
        cr=[]
        for l in range(4): cr+=[0]+list(o['cols'][l])
        lut=np.array(o['lut'],np.uint8).copy(); s=lut[1024:].reshape(64,16); s[63]=0x10; s[63,1:]=np.uint8(o['shadow']); s[:,0]=0; s[:,15]=0
        if game!='monster-lair' and not(game=='shinobi' and o['name']=='ranking'): lut[0]=0
        lv=[(e,63-k) for k,v in enumerate(o['live']) for e in v]+([(e,64) for e in o['late']] if game=='tough-turf' else []); m=np.array(o['map'],np.uint8).reshape(-1)
        if i>=N: assert (m&15==m>>4).all(); m=((m[0::2]&15)<<4)|(m[1::2]&15)
        ref=np.asarray(o['ref'],'>u2').tobytes()
        if ref not in refs: refs[ref]=len(rl); rl.append(where(ref))
        fl.append(dict(parts=[one(struct.pack('>64H',*cr)),one(bytes(int(v) for v in o['line'])),one(lut.tobytes()),one(m.tobytes()),one(b''.join(struct.pack('>HH',*x) for x in lv)+b'\xff\xff'),one(bytes(o['cline']))],ref=refs[ref]))
    info['fits']=fl; info['refs']=rl; info['pool']=[put(b) for b in pool]
    # how the console code knows a sprite palette: a checksum of its colours
    def total(c):
        h=0
        for i in range(0,28,2): h=(((h<<3)|(h>>13))+(c[i]<<8|c[i+1]))&0xffff
        return h
    info['hashes']=[total(c) for c in pickle.load(open(shop/'contents.pkl','rb'))]
    sys.path.insert(0,str(here.parent/'games/e-swat/tools')); from colour import arclab,_ml,MDW,SCALE
    al=(arclab(np.arange(4096))+arclab(np.arange(4096)|0x7000))/2; info['nearest']=put(MDW[((al[:,None]-(_ml*SCALE)[None])**2).sum(-1).argmin(1)].astype('>u2').tobytes()); result=batch.get(game,'Alien Syndrome.als')
    if game=='tough-turf': info['addition']=put((own/'mcu.bin').read_bytes())
else:
    C,_=pickle.load(open(shop/'trace.pkl','rb')); mv=set(); tas=set(); D=(shop/'data.bin').read_bytes()
    hw=lambda v:v in(0x123406,0x123407,0x3e2001,0x3e2003) or 0x3e0000<=v<0x3e0008 or 0x400000<=v<0x411000 or 0x840000<=v<0x841000 or 0xc40000<=v<0xc44000
    for s in(0,1):
        for a,(size,t,w) in C[s].items():
            for i in range(2,size-3,2):
                v=L(a+i)
                if hw(v) and('0x%x'%v in t.lower() or '#%d'%v in t): mv.add(a+i)
            if t.split()[0]=='tas': tas.add(a)
    mv|={0x6864,0x687c,0x688e,0x6896,0x68ae,0x68c0,0x27dce,0x27e0a,0x3efa0,0x3efa8,0x3efb0,0x3efb8,0x3f100,0x3fc1c}|{a for a in range(0x40500,0x40958,2) if 0x840000<=L(a)<0x841000}|set(range(0x40ae8,0x40b0c,4))
    info['moved']=runs(sorted(mv)); info['tas']=runs(sorted(tas)); assert len(tas)==43
    o=(shop/'own.bin').read_bytes(); k=[[m.start(),len(m[0]),m[0][0]-1] for m in re.finditer(rb'\1+|\2+'.replace(rb'\1',b'\x01').replace(rb'\2',b'\x02'),o)]
    e=0
    for x in k: a=x[0]; x[0]-=e; e=a       # start as a step from the last start, length, state
    info['code']=k
    F=pickle.load(open(shop/'fit.pkl','rb')); N=len(F)//2; pool={}; fl=[]; refs={}; rl=[]
    def one(b): return pool.setdefault(b,len(pool))
    def where(ref):
        """the 2048 colours as pieces of the ROMs: [address, how many]. The palettes lie from 0x48000 to 0x4d000"""
        r=[]; i=0
        while i<2048:
            n=0; at=-1
            for lo,hi in((0x48000,0x4d000),(0,0x80000)):
                while i+n<2048:
                    q=D.find(ref[2*i:2*i+2*n+2],lo,hi)
                    while q>=0 and q&1: q=D.find(ref[2*i:2*i+2*n+2],q+1,hi)
                    if q<0: break
                    at=q; n+=1
                if n: break
            assert n; r.append([at,n]); i+=n
        return r
    for i,o in enumerate(F):
        cr=[]
        for l in range(4): cr+=[0]+list(o['cols'][l])
        lut=np.array(o['lut'],np.uint8).copy(); s=lut[1024:].reshape(64,16); s[:,0]=0; s[:,15]=0; lut[0]=0
        lv=[(0,0)]+[(e,63-k|(0x8000 if e in o['late'] else 0x4000 if e in o['early'] else 0)) for k,v in enumerate(o['live']) for e in v]
        m=np.array(o['map'],np.uint8).reshape(-1)
        if i>=N: assert (m&15==m>>4).all(); m=((m[0::2]&15)<<4)|(m[1::2]&15)
        ref=np.asarray(o['ref'],'>u2').tobytes()
        if ref not in refs: refs[ref]=len(rl); rl.append(where(ref))
        fl.append(dict(parts=[one(struct.pack('>64H',*cr)),one(bytes(int(v) for v in o['line'])),one(lut.tobytes()),one(m.tobytes()),one(b''.join(struct.pack('>HH',*x) for x in lv)+b'\xff\xff')],ref=refs[ref]))
    info['fits']=fl; info['refs']=rl; info['pool']=[put(b) for b in pool]
    sys.path.insert(0,str(here.parent/'games/e-swat/tools')); from colour import arclab,_ml,MDW,SCALE
    al=(arclab(np.arange(4096))+arclab(np.arange(4096)|0x7000))/2; info['nearest']=put(MDW[((al[:,None]-(_ml*SCALE)[None])**2).sum(-1).argmin(1)].astype('>u2').tobytes()); result='E-Swat.esw'
r=(Path(sys.argv[3]) if len(sys.argv)>3 else Path(sys.argv[2])/'private'/result).read_bytes(); info['result']=dict(name=result,size=len(r),crc32='%08x'%zlib.crc32(r),sha256=hashlib.sha256(r).hexdigest())
(here/'data').mkdir(exist_ok=True); (here/'data'/(game+'.json')).write_text(json.dumps(info,separators=(',',':')),newline='\n'); (here/'data'/(game+'.bin')).write_bytes(blob)
print(game,'json',len(json.dumps(info)),'bin',len(blob),'pieces of the arcade colours',[len(x) for x in info.get('refs',[])])
