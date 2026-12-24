// SPDX-License-Identifier: GPL-3.0-or-later
// E-SWAT: Cyber Police (Sega 1989, MAME's set "eswat") to "E-Swat.esw". Layout, as offsets in the file:
// 000000 program, unlocked and changed for the console   050000 console code   060000 tables   180000 background tiles   240000 characters   380000 sound
import {W,L,Out,put32,jmp,text,check,tiles,pack,cut,tilesOf,sum16,console68k} from './common.js';
import {decrypt} from './fd1094.js';
export const roms=[
    ['main',0,2,0x40000,'c5ab2db9','epr-12659.a2'],['main',1,2,0x40000,'af40bd71','epr-12658.a1'],['key',0,1,0x2000,'ba7b717b','317-0130.key'],
    ['gfx',0,1,0x40000,'375a5ec4','mpr-12624.b11'],['gfx',0x40000,1,0x40000,'3b8c757e','mpr-12625.b12'],['gfx',0x80000,1,0x40000,'3efca25c','mpr-12626.b13'],
    ['spr',1,2,0x40000,'0d1530bf','mpr-12618.b1'],['spr',0,2,0x40000,'18ff0799','mpr-12621.b4'],['spr',0x40001,2,0x40000,'32069246','mpr-12619.b2'],
    ['spr',0x40000,2,0x40000,'a3dfe436','mpr-12622.b5'],['spr',0x80001,2,0x40000,'f6b096e0','mpr-12620.b3'],['spr',0x80000,2,0x40000,'6773fef6','mpr-12623.b6'],
    ['snd',0,1,0x8000,'7efecf23','epr-12617.a13'],['snd',0x10000,1,0x40000,'254347c2','mpr-12616.a11']];
// the second half of each 'spr' ROM goes 0x100000 further on, see index.js
export const sizes={main:0x80000,key:0x2000,gfx:0xc0000,spr:0x1c0000,snd:0x50000};
/** where a piece of arcade hardware is in the cartridge */
function moved(v){
    if(v===0x123406||v===0x123407)return 0x200000|v&7;
    if(v>=0x3e0000&&v<0x3e0008)return 0x230000|v&7;
    if(v===0x3e2001||v===0x3e2003)return 0x220000|v&3;
    if(v>=0x400000&&v<0x410000)return 0x2a0000|v&0xffff;
    if(v>=0x410000&&v<0x411000)return 0x2b0000|v&0xfff;
    if(v>=0x840000&&v<0x841000)return 0x260000|v&0xfff;
    if(v>=0xc40000&&v<0xc44000)return 0x280000|v&0x3fff;
    check(false,'hardware address');}
/** the program as one plain image: instructions as the processor sees them, everything else as it is in the ROMs */
function plain(R,D){
    const o=[decrypt(R.main,R.key,0xfa),decrypt(R.main,R.key,R.key[0])],p=R.main.slice();      // the state the game runs in, and the one for interrupts
    for(const[a,n,s]of D.code)p.set(o[s].subarray(a,a+n),a);
    p.set(R.main.subarray(8,0x100),8);put32(p,0,0xffff0000);put32(p,4,0x46c);return p;}
function patched(P,D){
    const p=P.slice(),J=n=>jmp(0x50000+6*n);
    for(const a of D.moved)put32(p,a,moved(L(P,a)));
    for(const a of D.tas){check((W(P,a)&0xffc0)===0x4ac0,'TAS');p[a]=0xa0;p[a+1]=W(P,a)&63;}     // the console's memory does not take what TAS writes
    put32(p,0,0xffffc000);put32(p,4,0x50000);put32(p,0x28,0x50000+54);put32(p,0x70,0x50000+42);put32(p,0x78,0x50006);
    p.set([0x60,0x22],0x4a2);                                   // the check of the custom chip that compares
    p.set([0x60,0x02,0x4e,0x71],0x654);p.set(J(5),0x658);p.set(J(2),0x76c);p.set(J(3),0x77c);p.set([0x4e,0x75],0x98a);
    for(const a of[0xbce6,0xbe22])p.set([0x4e,0xb9,0,5,0,60,0x4e,0x71],a);     // no room for another object: leave it out, as the arcade meant to
    p.set(J(6),0xa6b2);p.set(J(4),0xa6ce);p.set(J(8),0x234e8);p.set(text('C OPTIONS'),0x40b29);
    return p;}
/** every character picture the game's own tables name: address of its record -> [first byte, bytes a row, rows] */
function records(B){
    const LO=0x43f00,HI=0x484f8,fits=(v,h,w)=>!(v&1)&&(v+h*w<=0x1c0000+w||v>=0x1c0000&&v<0x1c4000);
    const head=(a,one)=>{const h=B[a+(one?1:0)],w=B[a+(one?3:1)];return h>0&&w>0&&w%2===0&&W(B,a+(one?4:2))===((h-1)*w&0xffff)?[h,w]:null;};
    const memo=new Map(),best=a=>a>=HI-12?[0,null]:memo.get(a);       // the reading that explains the most bytes from here on
    for(let a=HI-14;a>=LO;a-=2){
        let r=[best(a+2)[0]-1,null],q=head(a,true);
        if(q&&fits(L(B,a+6),...q)){const s=best(a+12)[0]+12;if(s>r[0])r=[s,'one'];}
        q=head(a,false);
        if(q)for(let n=0;n<64&&fits(L(B,a+4+6*n),...q)&&a+10+6*n<HI;){n++;const s=best(a+4+6*n)[0]+4+6*n;if(s>r[0])r=[s,n];}
        memo.set(a,r);}
    const r=new Map();
    for(let a=LO;a<HI-12;){
        const k=best(a)[1];
        if(k===null)a+=2;
        else if(k==='one'){r.set(a+6,[L(B,a+6),B[a+3],B[a+1]]);a+=12;}
        else{for(let i=0;i<k;i++)r.set(a+4+6*i,[L(B,a+4+6*i),B[a+1],B[a]]);a+=4+6*k;}}
    r.set(0x47fea,[L(B,0x47fea),0x16,0x4b]);                    // the one record whose length does not match its size
    return{r,LO};}
export function convert(R,D,say=()=>{}){
    say('Unlocking the program');
    const B=R.main,SP=R.spr,P=plain(R,D),img=new Uint8Array(0x3d0000).fill(255);
    img.set(patched(P,D).subarray(0,0x4e000),0);
    say('Cutting out the characters');
    const {r:rec,LO}=records(B),title=[];
    for(let i=0;i<5;i++){const a=L(B,0x40bf0+4*i);title.push(Array.from({length:14},(_,k)=>[L(B,a+4)+2*k,B[a+1],B[a]]));}      // the title's letters slide in: one picture for each word of shift
    const keys=new Map();for(const k of[...rec.values(),...title.flat()])keys.set(k.join(),k);
    const list=[...keys.values()].sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2]);
    const graphic=([s,w,h])=>{
        const m=new Uint8Array(h*w*2),p=w>>1;s>>=1;
        for(let y=0;y<h;y++)for(let i=0;i<p;i++){
            const v=W(SP,2*(s&~0xffff|s+y*p+i&0xffff));for(let t=0;t<4;t++){const x=v>>12-4*t&15;m[y*w*2+i*4+t]=x===15?0:x;}
            if((v&15)===15&&i)break;}
        return{w:w*2,h,d:m};};
    const BASE=0x60000,out=new Out(0x120000);out.bytes(new Uint8Array(64));
    const add=(b,al=2)=>{out.align(al);const a=BASE+out.n;out.bytes(b);return a;};
    const n=list.length+1,GFX=add(new Uint8Array(16*n),16),G=new Map(list.map((k,i)=>[k.join(),16*(i+1)])),art=new Out(0x140000),gt=new Out(),size=(w,h)=>(w-1<<2|h-1)<<8;
    gt.bytes(new Uint8Array(16));
    for(const k of list){
        const m=graphic(k),c=cut(m),t=c.length?pack(tilesOf(m,c)):new Uint8Array(0),hh=k[2],ww=k[1]*2,pt=new Out(4096);
        if((art.n&0x1ffff)+t.length>0x20000)art.align(0x20000);
        const o=0x240000+art.n;art.bytes(t);
        for(let f=0;f<4;f++){let q=0;for(const[x,y,w,h]of c){pt.u16((f&1?hh-y-h*8:y)+128,size(w,h),q,(f&2?ww-x-w*8:x)+128);q+=w*h;}}
        gt.u16(ww,hh,t.length/32,c.length).u32(add(pt.data)).u16(o>>17,(o&0x1ffff)>>1);}
    check(n<=1600&&art.n<=0x140000,'characters');out.b.set(gt.data,GFX-BASE);
    const rt=new Uint8Array(0x48500-LO);for(const[a,k]of rec){const g=G.get(k.join());rt[a-LO]=g>>8;rt[a-LO+1]=g;}
    const REC=add(rt);
    say('Converting the backgrounds');
    const T=tiles(R.gfx).subarray(0,6*4096*64),used=new Uint8Array(6*4096);for(let i=0;i<T.length;i++)used[i>>6]|=1<<T[i];
    const BL=add(used),tt=new Out(256);for(const l of title)tt.u32(l[0][0]).u16(G.get(l[0].join()),0);
    const TI=add(tt.data,4);
    say('Adding the colours');
    const shared=new Map(),once=b=>{const k=String.fromCharCode(...b.subarray(0,8192))+String.fromCharCode(...b.subarray(8192));if(!shared.has(k))shared.set(k,add(b));return shared.get(k);},ft=new Out(4096);
    for(const f of D.fits){
        const ref=new Out(4096);for(const[a,k]of D.refs[f.ref])ref.bytes(B.subarray(a,a+2*k));check(ref.n===4096,'colours');       // the arcade's own colours, out of the ROMs
        for(const i of f.parts)ft.u32(once(D.pool[i]));
        ft.u32(once(ref.data));}
    const FI=add(ft.data,4),CT=add(D.nearest),h=new Out(64);h.u32(GFX,REC,BL,FI,CT,TI,D.fits.length/2);out.b.set(h.data,0);check(out.n<=0x120000,'tables');
    say('Putting it together');
    img.set(out.data,BASE);img.set(pack(T),0x180000);img.set(art.data,0x240000);img.set(R.snd,0x380000);
    img.set(console68k(D.host,D.fills,P),0x50000);img.set(text('E-SWAT MD PRO0.3'),0x5fff0);
    const s=sum16(img,0x380000,0x50000);img[0x5ffee]=s>>8;img[0x5ffef]=s;
    return img;}
