// SPDX-License-Identifier: GPL-3.0-or-later
// Just enough of the ZIP format to read a MAME ROM set, and the checksums.
const CRC=new Uint32Array(256).map((_,n)=>{for(let k=0;k<8;k++)n=n&1?0xedb88320^(n>>>1):n>>>1;return n;});
export function crc32(b){let c=~0;for(let i=0;i<b.length;i++)c=CRC[(c^b[i])&255]^(c>>>8);return(~c>>>0).toString(16).padStart(8,'0');}
export async function sha256(b){return[...new Uint8Array(await crypto.subtle.digest('SHA-256',b))].map(x=>x.toString(16).padStart(2,'0')).join('');}
export async function inflate(b,kind='deflate-raw'){return new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream(kind))).arrayBuffer());}
/** every file in a ZIP, folders ignored: [{name, crc, data()}] */
export function unzip(b){
    const v=new DataView(b.buffer,b.byteOffset,b.length);let e=b.length-22;
    while(e>=0&&v.getUint32(e,true)!==0x06054b50)e--;
    if(e<0)throw new Error('not a ZIP file, or a damaged one');
    let p=v.getUint32(e+16,true);const n=v.getUint16(e+10,true),out=[];
    if(p===0xffffffff)throw new Error('this ZIP is in the ZIP64 format, which the converter cannot read');
    for(let i=0;i<n;i++){
        if(v.getUint32(p,true)!==0x02014b50)throw new Error('the ZIP file is damaged');
        const how=v.getUint16(p+10,true),size=v.getUint32(p+20,true),nl=v.getUint16(p+28,true),at=v.getUint32(p+42,true);
        const name=new TextDecoder().decode(b.subarray(p+46,p+46+nl));
        out.push({name,crc:v.getUint32(p+16,true).toString(16).padStart(8,'0'),data:async()=>{
            const s=at+30+v.getUint16(at+26,true)+v.getUint16(at+28,true),d=b.subarray(s,s+size);
            if(how===0)return d;
            if(how===8)return inflate(d);
            throw new Error(name+' is packed in a way the converter cannot read. Unzip the set and drop the loose files here instead');}});
        p+=46+nl+v.getUint16(p+30,true)+v.getUint16(p+32,true);}
    return out;}
