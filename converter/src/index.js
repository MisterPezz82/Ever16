// SPDX-License-Identifier: GPL-3.0-or-later
import * as riot from './riotcity.js';import * as eswat from './eswat.js';import * as alien from './alien.js';import {shinobi,lair,turf} from './batch.js';
import {crc32,sha256,unzip} from './zip.js';
export {inflate} from './zip.js';
import {scaling} from './scaling.js';
export const games={...scaling,'riot-city':{...riot,title:'Riot City',set:'riotcity'},'e-swat':{...eswat,title:'E-SWAT: Cyber Police',set:'eswat'},'alien-syndrome':{...alien,title:'Alien Syndrome',set:'aliensyn'},
    'shinobi':{...shinobi,title:'Shinobi',set:'shinobi5',parent:'shinobi'},'monster-lair':{...lair,title:'Wonder Boy III: Monster Lair',set:'wb33',parent:'wb3'},'tough-turf':{...turf,title:'Tough Turf',set:'tturfu',parent:'tturf'}};
/** a game's JSON and its block of bytes, unpacked */
export function unpack(id,j,blob){
    if(j.ops)return {result:j.result,ops:j.ops,holes:j.holes,host:blob};
    const at=([a,n])=>blob.subarray(a,a+n),sum=l=>{let s=0;return l.map(x=>s+=x);},D={result:j.result,fills:j.fills,host:at(j.host),moved:sum(j.moved||[])};
    if(id==='riot-city')return{...D,freeplay:j.freeplay,order:j.order,fit:at(j.fit),plain:at(j.plain)};
    if(j.hashes)return{...D,addition:j.addition&&at(j.addition),fits:j.fits,refs:j.refs,hashes:j.hashes,pool:j.pool.map(at),nearest:at(j.nearest)};
    let s=0;return{...D,tas:sum(j.tas),code:j.code.map(([d,n,k])=>[s+=d,n,k]),fits:j.fits,refs:j.refs,pool:j.pool.map(at),nearest:at(j.nearest)};}
/** files: [{name, bytes}], ZIPs or loose ROMs. Gives a map from checksum to a function that returns the contents */
export async function gather(files,problems=[]){
    const m=new Map();
    for(const f of files){
        if(f.bytes[0]===0x50&&f.bytes[1]===0x4b){try{for(const z of unzip(f.bytes))m.set(z.crc,z.data);}catch(e){problems.push(f.name+': '+e.message);}}
        else m.set(crc32(f.bytes),async()=>f.bytes);}
    return m;}
/** names of the ROMs that are not there */
export const missing=(id,found)=>games[id].roms.filter(r=>!found.has(r[4])).map(r=>r[5]);
/** the finished game file: {name, bytes, exact} */
export async function make(id,D,found,say){
    const g=games[id],R={};for(const k in g.sizes)R[k]=new Uint8Array(g.sizes[k]);
    for(const[r,at,step,size,crc,name]of g.roms){
        const b=await found.get(crc)();if(b.length!==size||crc32(b)!==crc)throw new Error(name+' is damaged');
        for(let i=0;i<size;i++)R[r][at+((r==='spr'||r==='sprites')?(i&0x1ffff)*2+(i>>17)*0x100000:i*step)]=b[i];}
    const bytes=g.convert(R,D,say);return{name:D.result.name,bytes,exact:bytes.length===D.result.size&&crc32(bytes)===D.result.crc32&&(!globalThis.crypto?.subtle||await sha256(bytes)===D.result.sha256)};}
