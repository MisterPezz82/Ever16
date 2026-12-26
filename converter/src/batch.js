// SPDX-License-Identifier: GPL-3.0-or-later
// The games that share one FPGA core and launcher: Shinobi, Wonder Boy III: Monster Lair and Tough Turf, to files that end in .s16. A 68000 in the FPGA runs the arcade program.
// Layout, as offsets in the file: 000000 console program   010000 tables   180000 background tiles   240000 characters   300000 arcade program   380000 sound
import {W,L,Out,text,check,tiles,pack,cut,tilesOf,sum16,console68k} from './common.js';
import {decrypt} from './fd1094.js';
const sorted=r=>[...r.values()].sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2]),BANK={7:3,11:2,13:1,14:0};
/** put empty lines above and empty dots to the left */
const pad=(m,x,y)=>{const o={w:m.w+x,h:m.h+y,d:new Uint8Array((m.w+x)*(m.h+y))};for(let j=0;j<m.h;j++)o.d.set(m.d.subarray(j*m.w,(j+1)*m.w),(j+y)*o.w+x);return o;};
/** pieces that may begin before the first line or dot */
const offTiles=(m,c)=>tilesOf(pad(m,8,8),c.map(([x,y,w,h])=>[x+8,y+8,w,h]));

export const shinobi={
    roms:[['main',0,2,0x10000,'b930399d','epr-11299.a4'],['main',1,2,0x10000,'343f4c46','epr-11298.a1'],['main',0x20000,2,0x10000,'9d46e707','epr-11283.a5'],['main',0x20001,2,0x10000,'7961d07e','epr-11281.a2'],
        ['gfx',0,1,0x10000,'5f62e163','opr-11284.b9'],['gfx',0x10000,1,0x10000,'75f8fbc9','opr-11285.b10'],['gfx',0x20000,1,0x10000,'06508bb9','opr-11286.b11'],
        ['spr',1,2,0x10000,'611f413a','opr-11290.b1'],['spr',0,2,0x10000,'5eb00fc1','opr-11294.b5'],['spr',0x20001,2,0x10000,'3c0797c0','opr-11291.b2'],['spr',0x20000,2,0x10000,'25307ef8','opr-11295.b6'],
        ['spr',0x40001,2,0x10000,'c29ac34e','opr-11292.b3'],['spr',0x40000,2,0x10000,'04a437f8','opr-11296.b7'],['spr',0x60001,2,0x10000,'41f41063','opr-11293.b4'],['spr',0x60000,2,0x10000,'b6e1fd72','opr-11297.b8'],
        ['snd',0,1,0x8000,'e8cccd42','epr-11287.a7'],['snd',0x10000,1,0x8000,'c8df8460','epr-11288.a8'],['snd',0x20000,1,0x8000,'e5a4cf30','epr-11289.a9']],
    sizes:{main:0x40000,gfx:0x30000,spr:0x80000,snd:0x50000},
    program:R=>R.main,
    pictures(P){
        const r=new Map(),T=0x178e8,n=Math.floor(W(P,T)/6);
        for(let i=0;i<n;i++){const q=T+W(P,T+6*i),a=L(P,T+2+6*i);if(P[q]&&P[q+1]){const p=P[q+1]>>1,k=[(a>>>17)*65536+((a>>>1)+p&0xffff),p,P[q]];r.set(k.join(),k);}}
        return sorted(r);},
    // the second boss's helicopter is drawn as background, all of it on the grid of its body. The nose is 96 left of that and 19 down, the tail 124 right and 38 down
    pieces(k,graphic){
        const NOSE='197151,25,104',BODY='199751,32,123',TAIL='203687,46,47',key=k.join(),of=s=>graphic(s.split(',').map(Number));let m=graphic(k);
        if(key===NOSE)return[m,cut(pad(m,0,3),true).map(([x,y,w,h])=>[x,y-3,w,h])];
        if(key===TAIL)return[m,cut(pad(m,4,6),true).map(([x,y,w,h])=>[x-4,y-6,w,h])];
        if(key===BODY){     // with the four dots of the others that show through its two edges, as a place on the grid holds one tile
            const n=of(NOSE),t=of(TAIL),fill=(x,y,o,ox)=>{for(let j=0;j<o.h&&y+j<m.h;j++)for(let i=0;i<4;i++){const a=(y+j)*m.w+x+i;if(!m.d[a])m.d[a]=o.d[j*o.w+ox+i];}};
            fill(0,19,n,96);fill(124,38,t,0);return[m,cut(m,true)];}
        return[m,cut(m)];}};

export const lair={
    roms:[['main',0,2,0x20000,'6f81238e','epr-12137.a7'],['main',1,2,0x20000,'4cf05003','epr-12136.a5'],['key',0,1,0x2000,'597d30d3','317-0089.key'],
        ['gfx',0,1,0x10000,'dacefb6f','epr-12124.a14'],['gfx',0x10000,1,0x10000,'9fc36df7','epr-12125.a15'],['gfx',0x20000,1,0x10000,'a693fd94','epr-12126.a16'],
        ['spr',1,2,0x10000,'aeeecfca','epr-12090.b1'],['spr',0,2,0x10000,'615e4927','epr-12094.b5'],['spr',0x40001,2,0x10000,'8409a243','epr-12091.b2'],['spr',0x40000,2,0x10000,'e774ec2c','epr-12095.b6'],
        ['spr',0x80001,2,0x10000,'5c2f0d90','epr-12092.b3'],['spr',0x80000,2,0x10000,'0cd59d6e','epr-12096.b7'],['spr',0xc0001,2,0x10000,'4891e7bb','epr-12093.b4'],['spr',0xc0000,2,0x10000,'e645902c','epr-12097.b8'],
        ['snd',0,1,0x8000,'0bb901bb','epr-12127.a10']],
    sizes:{main:0x40000,key:0x2000,gfx:0x30000,spr:0x100000,snd:0x10000},
    // one plain program from the encrypted one: code as the FD1094 hands it out in the state it has there, everything else as it is in the ROM
    program(R){
        const p=R.main.slice();
        for(const[state,...l]of[[113,0x400,0x448,0x500,0xc26,0x1800,0x16816],[0,0x500,0x510],[64,0x510,0x574],[35,0x574,0x588],[82,0x400,0x448,0x61a,0x624]]){
            const o=decrypt(R.main,R.key,state);for(let i=0;i<l.length;i+=2)p.set(o.subarray(l[i],l[i+1]),l[i]);}
        p.set(R.main.subarray(0x588,0x58a),0x588);p.set([255,255,255,0x7e,0,0,5,0],0);return p;},
    // the arcade's free play still wants a coin to continue. Start is enough here
    patch(img){for(const[a,...w]of[[0x49dc,0x6000,0x46,0x4e71,0x4e71],[0x4a34,0x4e71,0x4e71],[0x4964,0x4e71,0x4e71,0x4e71],[0x49c6,0x4e71,0x4e71,0x4e71]])w.forEach((v,i)=>img.set([v>>8,v&255],0x300000+a+2*i));},
    pictures(P){
        const r=new Map();
        for(let i=0;i<806;i++){
            const a=0x234bc+12*i,at=W(P,a+2),p=W(P,a+4),h=W(P,a+6);
            if(p&&h){const v=at&~0x40,q=(v>>8|v<<8)&0xffff,d=q>>2,e=d&0xff00|d&0xc0,b=(q&0x3f|e&0xff|e>>1&0x600)>>8&7,k=[b*65536+(W(P,a)|(at&0x40?0x8000:0)),p,h];r.set(k.join(),k);}}     // the bank as the program works it out
        return sorted(r);},
    weight:1,most:810,perEight:true};

export const turf={
    roms:[['main',0,2,0x10000,'f549def8','epr-12266.a4'],['main',1,2,0x10000,'f7cdb289','epr-12264.a1'],['main',0x20000,2,0x10000,'3c3ce191','epr-12267.a5'],['main',0x20001,2,0x10000,'8cdadd9a','epr-12265.a2'],
        ['gfx',0,1,0x10000,'e0dac07f','opr-12268.a14'],['gfx',0x10000,1,0x10000,'457a8790','opr-12269.a15'],['gfx',0x20000,1,0x10000,'69fc025b','opr-12270.a16'],
        ['spr',1,2,0x10000,'838bd71f','opr-12276.b4'],['spr',0,2,0x10000,'639a57cb','opr-12280.b8'],['spr',0x20001,2,0x10000,'f16b6ba2','opr-12277.b3'],['spr',0x20000,2,0x10000,'1ef1077f','opr-12281.b7'],
        ['spr',0x40001,2,0x10000,'961d06b7','opr-12278.b2'],['spr',0x40000,2,0x10000,'e8671ee1','opr-12282.b6'],['spr',0x60001,2,0x10000,'7a169fb1','opr-12279.b1'],['spr',0x60000,2,0x10000,'ae0fa085','opr-12283.b5'],
        ['snd',0,1,0x8000,'99671e52','epr-12271.a7'],['snd',0x10000,1,0x8000,'7cf7e69f','epr-12272.a8'],['snd',0x20000,1,0x8000,'28f0bb8b','epr-12273.a9'],['snd',0x30000,1,0x8000,'8207f0c4','epr-12274.a10'],['snd',0x40000,1,0x8000,'182f3c3d','epr-12275.a11']],
    sizes:{main:0x40000,gfx:0x30000,spr:0x80000,snd:0x50000},
    // the board has an 8751 that hands on the pads and sound commands. Our addition does its work, at the start of the arcade's interrupt (games/tough-turf/tools/mcu.S)
    program(R,D){const p=R.main.slice();p.set(D.addition,0x3f000);p.set([0,3,0xf0,0],0x70);return p;},
    pictures(P){
        const r=new Map();
        for(let i=0;i<848;i++){const a=0x135da+8*i,h=P[a+1],p=P[a+3]&127,b=BANK[P[a+6]&15];if(h&&p){const k=[b*65536+(W(P,a+4)+p-(p-1)*(P[a+3]>>7)&0xffff),p,h];r.set(k.join(),k);}}
        return sorted(r);},
    extra:P=>[P.subarray(0x39e4,0x39e4+620)]};       // the game's sign, for the options screen

const convert=G=>(R,D,say=()=>{})=>{
    const P=G.program(R,D),SP=R.spr,img=new Uint8Array(0x3d0000).fill(255);
    say('Cutting out the characters');
    const list=G.pictures(P),graphic=([s,p,h])=>{
        const m=new Uint8Array(h*p*4);
        for(let y=0;y<h;y++)for(let i=0;i<p;i++){
            const v=W(SP,2*(s&~0xffff|s+y*p+i&0xffff));for(let t=0;t<4;t++){const x=v>>12-4*t&15;m[(y*p+i)*4+t]=x===15?0:x;}
            if((v&15)===15&&i)break;}
        return{w:p*4,h,d:m};},pieces=G.pieces||(k=>{const m=graphic(k);return[m,cut(m,false,G.weight)];});
    const BASE=0x10000,out=new Out(0x170000);out.bytes(new Uint8Array(64));
    const add=(b,al=2)=>{out.align(al);const a=BASE+out.n;out.bytes(b);return a;};
    const n=list.length+1,GFX=add(new Uint8Array(16*n),16),art=new Out(0xc0000),gt=new Out(),size=(w,h)=>(w-1<<2|h-1)<<8;gt.bytes(new Uint8Array(16));
    for(const k of list){
        const[m,c]=pieces(k,graphic),t=c.length?pack(offTiles(m,c)):new Uint8Array(0),pt=new Out(4096);
        if((art.n&0x1ffff)+t.length>0x20000)art.align(0x20000);
        const o=0x240000+art.n;art.bytes(t);
        for(let f=0;f<4;f++){let q=0;for(const[x,y,w,h]of c){pt.u16((f&1?m.h-y-h*8:y)+128,size(w,h),q,(f&2?m.w-x-w*8:x)+128);q+=w*h;}}     // one ready list for each way it can be turned
        gt.u16(m.w,m.h,t.length/32,c.length).u32(add(pt.data)).u16(o>>17,(o&0x1ffff)>>1);}
    check(n<=(G.most||1600)&&art.n<=0xc0000,'characters');out.b.set(gt.data,GFX-BASE);
    // which picture, and which of its rows, begins at a word of the sprite memory
    const st=new Map();list.forEach(([a,p,h],i)=>{for(let y=0;y<h;y++){const k=a&~0xffff|a+y*p&0xffff;if(!st.has(k))st.set(k,[]);st.get(k).push([p,h,y,16*(i+1)]);}});
    for(const l of st.values())l.sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2]||a[3]-b[3]);
    const look=new Uint8Array(G.perEight?0x10000:0x80000),rec=new Out(0x80000),mark=(i,q)=>{look[2*i]=q>>8;look[2*i+1]=q;};let q=1;rec.bytes(new Uint8Array(8));
    if(G.perEight){     // the first record for every 8 words. In a record, 1: another for the same word follows, 2: another for the same 8 words
        const sa=[...st.keys()].sort((a,b)=>a-b);
        sa.forEach((a,i)=>{
            const b=(a>>17)<<13|(a&0xffff)>>3,l=st.get(a),near=i+1<sa.length&&sa[i+1]>>3===a>>3;if(!W(look,2*b))mark(b,q);
            l.forEach(([p,h,y,g],j)=>{const more=j+1<l.length;rec.u16(g).u8(y,p,h,(more?1:0)|(near||more?2:0)).u16(a&0xffff);q++;});});
    }else for(const[a,l]of st){mark(a,q);l.forEach(([p,h,y,g],j)=>{rec.u16(g).u8(y,p,h,j+1<l.length?1:0).u16(0);q++;});}
    check(q<65536,'sprite rows');const LOOK=add(look),REC=add(rec.data);
    say('Converting the backgrounds');
    const T=tiles(R.gfx),used=new Uint8Array(8192);for(let i=0;i<T.length;i++)used[i>>6]|=1<<T[i];
    const BL=add(used);
    say('Adding the colours');
    const shared=new Map(),once=b=>{let k='';for(let i=0;i<b.length;i+=4096)k+=String.fromCharCode(...b.subarray(i,i+4096));if(!shared.has(k))shared.set(k,add(b));return shared.get(k);},ft=new Out(4096);
    for(const f of D.fits){
        const ref=new Out(4096);for(const[a,k]of D.refs[f.ref])if(a<0)ref.u16(k);else ref.bytes(P.subarray(a,a+2*k));check(ref.n===4096,'colours');       // the arcade's own colours, out of the ROMs, but for a few that it works out while it runs
        for(const i of f.parts.slice(0,5))ft.u32(once(D.pool[i]));
        ft.u32(once(ref.data));ft.u32(once(D.pool[f.parts[5]]));}
    const FI=add(ft.data,4),CT=add(D.nearest),known=new Uint8Array(2048);
    D.hashes.forEach((h,k)=>{let i=h&511;while(W(known,4*i+2))i=i+1&511;known.set([h>>8,h&255,k+1>>8,k+1&255],4*i);});
    const HA=add(known),h=new Out(64);h.u32(GFX,LOOK,REC,BL,FI,CT,D.fits.length/2,HA,...(G.extra?G.extra(P).map(b=>add(b)):[]));out.b.set(h.data,0);check(out.n<=0x170000&&D.host.length<0xffe0,'tables');
    say('Putting it together');
    img.set(console68k(D.host,D.fills,P),0);img.set(out.data,BASE);img.set(pack(T),0x180000);img.set(art.data,0x240000);img.set(P,0x300000);if(G.patch)G.patch(img);img.set(R.snd,0x380000);
    const s=sum16(img,0x380000,0x50000)+sum16(img,0x300000,0x40000)&0xffff;img[0xffee]=s>>8;img[0xffef]=s;img.set(text('SYSTEM16 PRO 001'),0xfff0);
    return img;};
for(const g of[shinobi,lair,turf])g.convert=convert(g);
