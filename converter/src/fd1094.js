// SPDX-License-Identifier: BSD-3-Clause
// Copyright Nicola Salmoria, Andreas Naive, Charles MacDonald
// The Hitachi FD1094's decryption, translated from MAME's src/mame/sega/fd1094.cpp (0.264). The key comes from the owner's ROM set.
const order=l=>{const o=l.map(b=>b);return v=>{let r=0;for(let i=0;i<16;i++)r=r<<1|v>>o[i]&1;return r;};};
const A=order([15,9,10,13,3,12,0,14,6,5,2,11,8,1,4,7]),A2=order([15,10,13,12,11,14,9,8,7,6,0,4,3,2,1,5]),
B=order([13,14,7,0,8,6,4,2,1,15,3,11,12,10,5,9]),B2=order([2,14,13,12,9,10,11,8,7,6,5,4,3,15,1,0]),
C=order([10,2,13,7,8,0,3,14,6,15,1,11,9,4,5,12]),C2=order([15,14,13,12,11,1,9,8,7,10,5,6,3,2,4,0]),
D=order([15,13,14,5,6,0,9,10,4,11,1,2,12,3,7,8]),D4=order([15,14,13,6,11,10,9,5,7,12,8,4,3,2,1,0]),D3=order([13,15,14,12,11,10,9,8,7,6,5,4,3,2,1,0]),
D2=order([15,14,13,12,11,2,9,8,10,6,5,4,3,0,1,7]),D3b=order([15,14,13,12,11,10,4,8,7,6,5,9,1,2,3,0]),D2a=order([13,14,15,12,11,10,9,8,7,6,5,4,3,2,1,0]),
D1=order([15,14,13,12,9,8,11,10,7,6,5,4,3,2,1,0]),D5a=order([15,14,13,12,11,10,9,8,4,5,7,6,3,2,1,0]),D0a=order([15,14,13,12,11,10,9,8,7,6,5,4,0,3,2,1]),
Z=order([12,15,14,13,11,10,9,8,7,6,5,4,3,2,1,0]);
// instructions that read relative to the program counter are blanked, and a few more where the key says so
const few=new Uint8Array(65536),more=new Uint8Array(65536);
{
    const m=[0x13a,0x33a,0x53a,0x73a,0x83a,0x93a,0xb3a,0xd3a,0xf3a,0x117a,0x11ba,0x11fa,0x137a,0x13ba,0x13fa,0x41ba,0x43ba,0x44fa,0x45ba,0x46fa,0x47ba,0x49ba,0x4bba,0x4cba,0x4cfa,0x4dba,0x4fba];
    for(let r=0;r<8;r++){
        const q=r<<9;
        for(const x of[0x103a,0x10ba,0x10fa,0x113a,0x117a,0x11ba])m.push(q|x);
        for(const h of[0x2000,0x3000])for(const x of[0x3a,0x7a,0xba,0xfa,0x13a,0x17a,0x1ba])m.push(h|q|x);
        for(const h of[0x8000,0x9000,0xb000,0xc000,0xd000])for(const x of[0x3a,0x7a,0xba,0xfa,0x1fa])m.push(h|q|x);}
    for(const h of[0x2000,0x3000])m.push(h|0x1fa,h|0x3fa);
    for(const x of m)few[x&~1]=few[x|1]=more[x&~1]=more[x|1]=1;
    for(let x=0;x<65536;x++)if((x&0xff80)===0x4e80||(x&0xf0f8)===0x50c8||(x&0xf000)===0x6000)more[x]=1;}
/** a: address in words */
function one(a,v,key,state){
    let g1=key[1],g2=key[2],g3=key[3];
    if(state&1){g1^=0x04;g2^=0x80;g3^=0x80;}
    if(state&2){g1^=0x01;g2^=0x10;g3^=0x01;}
    if(state&4){g1^=0x80;g2^=0x40;g3^=0x04;}
    if(state&8){g1^=0x20;g2^=0x02;g3^=0x20;}
    if(state&16){g1^=0x42;g2^=0x08;}
    if(state&32){g1^=0x08;g3^=0x18;}
    if(state&64){g1^=0x10;g2^=0x24;}
    if(state&128){g2^=0x01;g3^=0x42;}
    const k=(a&0xffc)===0&&a>=4?key[a&0x1fff|0x1000]:key[a&0x1fff];let F=a&0x1000?k>>7&1:k>>6&1;
    if(a<4){g3=0;if(a<=2)g2=0;if(a<=1){g1=0;F=0;}}
    const X=(i,g,b)=>(k>>i^g>>b)&1,off=(g,b)=>g>>b&1;      // off: a switch that works when its bit is 0, so its opposite is the bit itself
    if(v&0x8000){
        v=A(v);
        if(off(g1,2)&&~v&0x800)v^=0x3002;
        if(~v&0x20)v^=0x44;
        if(!X(1,g1,3)&&~v&0x400)v^=0x890;
        if(off(g1,0)&&!X(0,g1,1))v^=0x308;
        v^=0x6561;
        if(!X(2,g1,4))v=A2(v);}
    if(v&0x4000){
        v=B(v);
        if(off(g1,5)&&v&0x10)v^=0x468;
        if(!X(3,g2,0)&&v&0x100)v^=0x81;
        if(!X(6,g2,1)&&v&4)v^=0x100;
        if(!X(5,g1,6)&&!X(0,g1,7))v^=0x3012;
        v^=0x3523;
        if(off(g2,2))v=B2(v);}
    if(v&0x2000){
        v=C(v);
        if(!X(4,g2,3)&&v&0x800)v^=0x10c;
        if(!X(1,g2,7)&&v&0x80)v^=0x1000;
        if(!X(7,g2,4)&&v&0x400)v^=0xa21;
        if(!X(4,g3,0)&&!X(0,g3,1))v^=0x80;
        if(off(g2,5)&&!X(6,g2,6))v^=0xc000;
        v^=0x99a5;
        if(!X(5,g1,6))v=C2(v);}
    if(v&0xe000){
        v=D(v)^0x17ff;
        if(off(g3,2))v=D4(v);
        if(off(g3,6))v=D3(v);
        if(off(g1,0))v=D2(v);
        if(!X(3,g3,3))v=D3b(v);
        if(!X(2,g3,7))v=D2a(v);
        if(off(g3,4))v=D1(v);
        if(!X(5,g3,5))v=D5a(v);
        if(off(g2,5))v=D0a(v);}
    v=Z(v);
    if((v&0xb080)===0x8000)v^=0x4000;
    if((v&0xf000)===0xc000)v^=0x80;
    if((v&0xb100)===0)v^=0x4000;
    return(F?more:few)[v]?0xffff:v;}
/** the instructions as the processor sees them in one of its 256 states */
export function decrypt(rom,key,state){
    const o=new Uint8Array(rom.length);
    for(let i=0;i<rom.length;i+=2){const v=one(i>>1,rom[i]<<8|rom[i+1],key,state);o[i]=v>>8;o[i+1]=v;}
    return o;}
