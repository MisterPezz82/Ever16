// SPDX-License-Identifier: GPL-3.0-or-later
// What all the games need: reading and writing numbers the 68000's way round, System 16 artwork, and cutting it into Mega Drive sprites.
export const W=(b,a)=>b[a]<<8|b[a+1], L=(b,a)=>(b[a]*0x1000000+(b[a+1]<<16|b[a+2]<<8|b[a+3])), S=(b,a)=>W(b,a)<<16>>16;
/** a byte array that grows */
export class Out{
    constructor(n=1<<20){this.b=new Uint8Array(n);this.n=0;}
    need(k){if(this.n+k>this.b.length){const c=new Uint8Array(Math.max(this.b.length*2,this.n+k));c.set(this.b);this.b=c;}}
    u8(...v){this.need(v.length);for(const x of v)this.b[this.n++]=x;return this;}
    u16(...v){this.need(2*v.length);for(const x of v){this.b[this.n++]=x>>8;this.b[this.n++]=x;}return this;}
    u32(...v){for(const x of v)this.u16(x>>>16&0xffff,x&0xffff);return this;}
    bytes(d){this.need(d.length);this.b.set(d,this.n);this.n+=d.length;return this;}
    align(k){while(this.n%k)this.u8(0);return this;}
    get data(){return this.b.subarray(0,this.n);}}
export const put32=(b,a,v)=>{b[a]=v>>>24;b[a+1]=v>>>16;b[a+2]=v>>>8;b[a+3]=v;};
export const jmp=v=>[0x4e,0xf9,v>>>24,v>>>16&255,v>>>8&255,v&255];
export const text=s=>new TextEncoder().encode(s);
export function check(ok,what){if(!ok)throw new Error('something is not as expected ('+what+'). Please report this');}
/** the arcade's tiles, three bit planes, as one byte a dot */
export function tiles(g){
    const n=g.length/3,t=new Uint8Array(n*8);
    for(let i=0;i<n;i++)for(let x=0;x<8;x++){const s=7-x;t[i*8+x]=(g[2*n+i]>>s&1)<<2|(g[n+i]>>s&1)<<1|g[i]>>s&1;}
    return t;}
/** one byte a dot to the console's two dots a byte */
export function pack(t){const o=new Uint8Array(t.length/2);for(let i=0;i<o.length;i++)o[i]=t[2*i]<<4|t[2*i+1];return o;}
/** cut a picture {w,h,d} into console sprites of up to 4x4 tiles: [[x,y,tiles across,tiles down]]. grid: all of them on one grid of 8. weight: how much dots on a line count */
export function cut(m,grid=false,weight=0.15){
    if(!m)return[];
    const {w:X,h:H,d}=m,any=(x0,x1,y0,y1)=>{x1=Math.min(x1,X);y1=Math.min(y1,H);for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++)if(d[y*X+x])return true;return false;};
    const next=new Array(H+1).fill(null);let n=null;
    for(let y=H-1;y>=0;y--){if(any(0,X,y,y+1))n=grid?y&~7:y;next[y]=n;}
    if(n===null)return[];
    const strip=(y,h)=>{
        const c=new Uint8Array(X+40);for(let x=0;x<X;x++)c[x]=any(x,x+1,y,y+h)?1:0;
        const r=[];let x=0;
        while(x<X){if(grid?!c.subarray(x,x+8).some(v=>v):!c[x]){x+=grid?8:1;continue;}let w=32;while(w>8&&!c.subarray(x+w-8,x+w).some(v=>v))w-=8;r.push([x,y,w/8,h/8]);x+=w;}
        return r;};
    const memo=new Map(),none=[0,[]];
    const best=y=>{
        if(y>=H||next[y]===null)return none;
        y=next[y];if(memo.has(y))return memo.get(y);
        let o=null;
        for(const h of[8,16,24,32]){
            const s=strip(y,h);let t=0,w=0;for(const a of s){t+=a[2]*a[3];w+=a[2];}
            const r=best(Math.min(H,y+h)),c=s.length*2.5+t+weight*w*(h/8)+r[0];
            if(o===null||c<o[0])o=[c,s.concat(r[1])];}
        memo.set(y,o);return o;};
    return best(0)[1];}
/** the dots of those pieces, tile after tile, top to bottom and then left to right */
export function tilesOf(m,pieces){
    let n=0;for(const p of pieces)n+=p[2]*p[3];
    const o=new Uint8Array(n*64);let q=0;
    for(const[x,y,w,h]of pieces)for(let cx=0;cx<w;cx++)for(let cy=0;cy<h;cy++)for(let j=0;j<8;j++)for(let i=0;i<8;i++){
        const a=x+8*cx+i,b=y+8*cy+j;o[q++]=a<m.w&&b<m.h?m.d[b*m.w+a]:0;}
    return o;}
/** a sum the console checks the sound data with */
export function sum16(b,a,n){let s=0;for(let i=a;i<a+n;i+=2)s=s+W(b,i)&0xffff;return s;}
/** the console code has a few gaps where it repeats the arcade's own instructions. They are filled from the owner's ROMs */
export function console68k(code,fills,prog){const h=code.slice();for(const[to,from,n]of fills)h.set(prog.subarray(from,from+n),to);return h;}
