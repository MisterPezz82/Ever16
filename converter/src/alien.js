// SPDX-License-Identifier: GPL-3.0-or-later
// Alien Syndrome (Sega 1987, MAME's set "aliensyn") to "Alien Syndrome.als". The arcade program is not changed: a 68000 in the FPGA runs it.
// Layout, as offsets in the file: 000000 console program   010000 tables   180000 background tiles   240000 characters   300000 arcade program   380000 sound
import {W,L,Out,text,check,tiles,pack,cut,tilesOf,sum16} from './common.js';
export const roms=[
    ['main',0,2,0x8000,'cb2ad9b3','epr-11083.a4'],['main',1,2,0x8000,'fe7378d9','epr-11080.a1'],['main',0x10000,2,0x8000,'2e1ec7b1','epr-11084.a5'],
    ['main',0x10001,2,0x8000,'1308ee63','epr-11081.a2'],['main',0x20000,2,0x8000,'cff78f39','epr-11085.a6'],['main',0x20001,2,0x8000,'9cdc2a14','epr-11082.a3'],
    ['gfx',0,1,0x10000,'393bc813','epr-10702.b9'],['gfx',0x10000,1,0x10000,'6b6dd9f5','epr-10703.b10'],['gfx',0x20000,1,0x10000,'911e7ebc','epr-10704.b11'],
    ['spr',1,2,0x10000,'addf0a90','epr-10709.b1'],['spr',0,2,0x10000,'ececde3a','epr-10713.b5'],['spr',0x20001,2,0x10000,'992369eb','epr-10710.b2'],
    ['spr',0x20000,2,0x10000,'91bf42fb','epr-10714.b6'],['spr',0x40001,2,0x10000,'29166ef6','epr-10711.b3'],['spr',0x40000,2,0x10000,'a7c57384','epr-10715.b7'],
    ['spr',0x60001,2,0x10000,'876ad019','epr-10712.b4'],['spr',0x60000,2,0x10000,'40ba1d48','epr-10716.b8'],
    ['snd',0,1,0x8000,'99953526','epr-10723.a7'],['snd',0x10000,1,0x8000,'f971a817','epr-10724.a8'],['snd',0x20000,1,0x8000,'6a50e08f','epr-10725.a9'],
    ['snd',0x30000,1,0x8000,'d50b7736','epr-10726.a10']];
export const sizes={main:0x30000,gfx:0x30000,spr:0x80000,snd:0x50000};
/** every picture the game's own table names, sorted: [first word, words a row, rows] */
function pictures(P){
    const r=new Map(),SIZES=0x2e6f4;
    for(let a=0x2c000;a+6<=SIZES;a+=6){const q=SIZES+W(P,a),s=L(P,a+2);if(q+4<=P.length&&P[q]&&P[q+1]){const k=[Math.floor(s/2),P[q+1]>>1,P[q]];r.set(k.join(),k);}}
    return[...r.values()].sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2]);}
export function convert(R,D,say=()=>{}){
    const P=R.main,SP=R.spr,img=new Uint8Array(0x3d0000).fill(255);
    say('Cutting out the characters');
    const list=pictures(P),graphic=([s,p,h])=>{
        const m=new Uint8Array(h*p*4);
        for(let y=0;y<h;y++)for(let i=0;i<p;i++){
            const v=W(SP,2*(s&~0xffff|s+y*p+i&0xffff));for(let t=0;t<4;t++){const x=v>>12-4*t&15;m[(y*p+i)*4+t]=x===15?0:x;}
            if((v&15)===15&&i)break;}
        return{w:p*4,h,d:m};};
    const BASE=0x10000,out=new Out(0x170000);out.bytes(new Uint8Array(64));
    const add=(b,al=2)=>{out.align(al);const a=BASE+out.n;out.bytes(b);return a;};
    const n=list.length+1,GFX=add(new Uint8Array(16*n),16),art=new Out(0xc0000),gt=new Out(),size=(w,h)=>(w-1<<2|h-1)<<8;gt.bytes(new Uint8Array(16));
    for(const k of list){
        const m=graphic(k),big=k.join()==='187766,27,118',c=cut(m,big),t=c.length?pack(tilesOf(m,c)):new Uint8Array(0),pt=new Out(4096);      // the last boss is drawn as background
        if((art.n&0x1ffff)+t.length>0x20000)art.align(0x20000);
        const o=0x240000+art.n;art.bytes(t);
        for(let f=0;f<4;f++){let q=0;for(const[x,y,w,h]of c){pt.u16((f&1?m.h-y-h*8:y)+128,size(w,h),q,(f&2?m.w-x-w*8:x)+128);q+=w*h;}}     // one ready list for each way it can be turned
        gt.u16(m.w,m.h,t.length/32,c.length).u32(add(pt.data)).u16(o>>17,(o&0x1ffff)>>1);}
    check(n<=1600&&art.n<=0xc0000,'characters');out.b.set(gt.data,GFX-BASE);
    // which picture, and which of its rows, begins at a word of the sprite memory
    const st=new Map();list.forEach(([a,p,h],i)=>{for(let y=0;y<h;y++){const k=a&~0xffff|a+y*p&0xffff;if(!st.has(k))st.set(k,[]);st.get(k).push([p,h,y,16*(i+1)]);}});
    const look=new Uint8Array(0x80000),rec=new Out(0x80000);let q=1;rec.bytes(new Uint8Array(8));
    for(const[a,l]of st){
        look[2*a]=q>>8;look[2*a+1]=q;l.sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2]||a[3]-b[3]);
        l.forEach(([p,h,y,g],j)=>{rec.u16(g).u8(y,p,h,j+1<l.length?1:0).u16(0);q++;});}
    check(q<65536,'sprite rows');const LOOK=add(look),REC=add(rec.data);
    say('Converting the backgrounds');
    const T=tiles(R.gfx),used=new Uint8Array(8192);for(let i=0;i<T.length;i++)used[i>>6]|=1<<T[i];
    const BL=add(used);
    say('Adding the colours');
    const shared=new Map(),once=b=>{const k=String.fromCharCode(...b.subarray(0,8192))+String.fromCharCode(...b.subarray(8192));if(!shared.has(k))shared.set(k,add(b));return shared.get(k);},ft=new Out(4096);
    for(const f of D.fits){
        const ref=new Out(4096);for(const[a,k]of D.refs[f.ref])ref.bytes(P.subarray(a,a+2*k));check(ref.n===4096,'colours');       // the arcade's own colours, out of the ROMs
        for(const i of f.parts.slice(0,5))ft.u32(once(D.pool[i]));
        ft.u32(once(ref.data));ft.u32(once(D.pool[f.parts[5]]));}
    const FI=add(ft.data,4),CT=add(D.nearest),known=new Uint8Array(2048);
    D.hashes.forEach((h,k)=>{let i=h&511;while(W(known,4*i+2))i=i+1&511;known.set([h>>8,h&255,k+1>>8,k+1&255],4*i);});
    const HA=add(known),h=new Out(64);h.u32(GFX,LOOK,REC,BL,FI,CT,D.fits.length/2,HA);out.b.set(h.data,0);check(out.n<=0x170000&&D.host.length<0xffe0,'tables');
    say('Putting it together');
    img.set(D.host,0);img.set(out.data,BASE);img.set(pack(T),0x180000);img.set(art.data,0x240000);img.set(P,0x300000);img.set(R.snd,0x380000);
    const s=sum16(img,0x380000,0x50000)+sum16(img,0x300000,0x40000)&0xffff;img[0xffee]=s>>8;img[0xffef]=s;img.set(text('ALIEN SYND PRO01'),0xfff0);
    return img;}
