// SPDX-License-Identifier: GPL-3.0-or-later
// Riot City (Sega/Westone 1991) to "Riot City.rct". Layout, as offsets in the file:
// 000000 program, changed for the console   040000 console code   050000 colours without dithering   080000 game data
// 0c0000 tables, colours with dithering     100000 background tiles   200000 characters   340000 sound
import {W,L,S,Out,put32,jmp,text,check,tiles,pack,cut,tilesOf,sum16,console68k} from './common.js';
export const roms=[     // region, offset, every how many bytes, size, CRC32, MAME's name
    ['main',0,2,0x20000,'a1b331ec','epr-14612.a7'],['main',1,2,0x20000,'cd4f2c50','epr-14610.a5'],['main',0x40000,2,0x20000,'0659df4c','epr-14613.a8'],['main',0x40001,2,0x20000,'d9e6f80b','epr-14611.a6'],
    ['gfx',0,1,0x20000,'46d30368','epr-14616.a14'],['gfx',0x20000,1,0x20000,'abfb80fe','epr-14625.b14'],['gfx',0x40000,1,0x20000,'884e40f9','epr-14617.a15'],
    ['gfx',0x60000,1,0x20000,'4ef55846','epr-14626.b15'],['gfx',0x80000,1,0x20000,'00eb260e','epr-14618.a16'],['gfx',0xa0000,1,0x20000,'961e5f82','epr-14627.b16'],
    ['spr',1,2,0x40000,'6f2b5ef7','epr-14619.b1'],['spr',0,2,0x40000,'7ca7e40d','epr-14622.b5'],['spr',0x40001,2,0x40000,'66183333','epr-14620.b2'],
    ['spr',0x40000,2,0x40000,'98630049','epr-14623.b6'],['spr',0x80001,2,0x40000,'c0f2820e','epr-14621.b3'],['spr',0x80000,2,0x40000,'d1a68448','epr-14624.b7'],
    ['snd',0,1,0x10000,'c65cc69a','epr-14614.a10'],['snd',0x10000,1,0x20000,'46653db1','epr-14615.a11']];
// the second half of each 'spr' ROM goes 0x100000 further on, see index.js
export const sizes={main:0x80000,gfx:0xc0000,spr:0x1c0000,snd:0x50000};
export function convert(R,D,say=()=>{}){
    const P=R.main,SP=R.spr,FT=L(P,0x28028),DT=L(P,0x2802c),FITLEN=2460;
    // 1. the program: hardware addresses f0-fb become 20-2b in the cartridge, and nine places jump to the console code
    say('Patching the program');
    const p=P.slice();for(const a of D.moved)p[a+1]=0x20|p[a+1]&15;
    for(const a of[0x17f7a,0x17f7e,0x17f8c,0x17f90]){check(W(P,a)===0xfb,'status bars');p[a+1]=0x2b;}
    put32(p,0,0xffffc200);put32(p,4,0x40000);put32(p,0x78,0x40006);put32(p,0x70,0x4002a);
    for(const[a,n]of[[0x3154,2],[0x3d94,6],[0x3fce,3],[0x329e,4],[0x6aea,5],[0x2744,8]])p.set(jmp(0x40000+6*n),a);
    p.set(text('C: OPTIONS'),D.freeplay);
    // 2. the characters
    say('Cutting out the characters');
    const desc=o=>({h:W(P,DT+o),w:W(P,DT+o+2),ad:W(P,DT+o+4),pi:W(P,DT+o+12)});
    const F=new Map();
    for(let a=FT;a-FT<0x8000;a+=4){const x=L(P,a);if(x<0x28000||x>=0x80000||x&1)break;const n=W(P,x)+1;if(n>40)break;
        F.set(a-FT,Array.from({length:n},(_,i)=>[S(P,x+2+10*i),S(P,x+4+10*i),W(P,x+6+10*i),S(P,x+8+10*i),W(P,x+10+10*i)]));}
    const keys=new Map();
    for(const ps of F.values())for(const[,,ad,d,at]of ps){const q=desc(d);if(q.w<400&&q.h<=256)keys.set([d,at>>8&15,ad].join(),[d,at>>8&15,ad]);}
    const sorted=[...keys.values()].sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2]),list=D.order.flatMap(i=>sorted.slice(16*i,16*i+16));      // the tested file has them in this order, sixteen at a time
    const graphic=([d,bank,ad])=>{
        const q=desc(d);let pt=q.pi&255;if(pt>127)pt-=256;const flip=q.pi>>8&1;let a0=ad+q.ad&0xffff;if(bank*0x20000>=SP.length)return null;
        const rows=[];let w=0;
        for(let y=0;y<q.h;y++){
            a0=a0+pt&0xffff;let a=a0;const r=[];
            while(r.length<256){const v=W(SP,bank*0x20000+2*a);a=(flip?a-1:a+1)&0xffff;const n=[v>>12,v>>8&15,v>>4&15,v&15];if(flip)n.reverse();for(const x of n)r.push(x===15?0:x);if(n[3]===15)break;}
            rows.push(r);w=Math.max(w,r.length);}
        const m=new Uint8Array(w*q.h);rows.forEach((r,y)=>m.set(r,y*w));return{w,h:q.h,d:m};};
    const img=new Uint8Array(0x390000).fill(255);img.set(p.subarray(0,0x40000),0);img.set(p.subarray(0x40000),0x80000);
    const base=0xc0000,GFX=base+0xd80,PCS=GFX+16*list.length,G=new Map(),gt=new Out(),pt=new Out(),art=new Out(0x140000),size=(w,h)=>(w-1<<2|h-1)<<8;
    for(const k of list){
        const m=graphic(k),c=cut(m),q=desc(k[0]),t=c.length?pack(tilesOf(m,c)):new Uint8Array(0);G.set(k.join(),G.size);
        if((art.n&0x1ffff)+t.length>0x20000)art.align(0x20000);
        const o=0x200000+art.n;gt.u16(q.w,q.h,t.length/32,c.length).u32(PCS+pt.n).u16(o>>17,(o&0x1ffff)>>1);art.bytes(t);
        for(let f=0;f<4;f++){       // one ready list for each way it can be turned: 1 upside down, 2 left-right
            let n=0,ps=c.map(([x,y,w,h])=>{const r=[x,y,w,h,n];n+=w*h;return r;});
            if(k[1]===12&&k[2]===49530){const last=a=>a[0]===67&&a[1]===0;ps=[...ps.filter(a=>!last(a)),...ps.filter(last)];}      // the telephone's receiver: the part under the hand last
            for(const[x,y,w,h,n]of ps)pt.u16((f&1?q.h-y-h*8:y)+128,size(w,h),n,(f&2?q.w-x-w*8:x)+128);}}
    const FR=base+0x20,FP=PCS+pt.n,ft=new Out(),fr=new Out();
    for(let i=0;i<0x354*4;i+=4){
        const ps=(F.get(i)||[]).filter(x=>G.has([x[3],x[4]>>8&15,x[2]].join()));ft.u32(FP+fr.n);fr.u16(ps.length);
        for(const[y,x,ad,d,at]of ps){const q=desc(d);fr.u16(y,-y-q.h,x,-x-q.w,G.get([d,at>>8&15,ad].join())*16,at);}}
    // 3. the background tiles, and which of them are empty
    say('Converting the backgrounds');
    const T=tiles(R.gfx),BL=FP+fr.n+15&~15,bl=new Uint8Array(T.length/512);
    for(let i=0;i<T.length/64;i++)if(!T.subarray(i*64,i*64+64).some(x=>x))bl[i>>3]|=0x80>>(i&7);
    // 4. tables, colours, sound and the console code
    say('Putting it together');
    const FI=BL+bl.length,nf=D.fit.length/FITLEN,tb=new Out();
    tb.u32(GFX,FR,BL,FI,nf,FITLEN,0x50000,0).bytes(ft.data);check(base+tb.n<=GFX,'pose index');
    while(base+tb.n<GFX)tb.u8(0);
    tb.bytes(gt.data).bytes(pt.data).bytes(fr.data);while(base+tb.n<BL)tb.u8(0);
    tb.bytes(bl).bytes(D.fit);check(tb.n<=0x40000&&D.plain.length<=0x30000&&art.n<=0x140000,'space');
    img.set(tb.data,base);img.set(D.plain,0x50000);img.set(pack(T),0x100000);img.set(art.data,0x200000);img.set(R.snd,0x340000);
    img.set(console68k(D.host,D.fills,P),0x40000);img.set(text('RIOT CITY MD 0.8'),0x4fff0);
    const s=sum16(img,0x340000,0x50000);img[0x4ffee]=s>>8;img[0x4ffef]=s;
    return img;}
