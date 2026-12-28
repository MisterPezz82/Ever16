// SPDX-License-Identifier: GPL-3.0-or-later
import {sets} from './sets.js';
import {tiles,pack} from './common.js';

// Rebuild the stage cards, clouds, title and fire from the owner's sprite chips.
function draw(out,rom,ops){
    const cache=new Map();
    function render(s){
        if(cache.has(s))return cache.get(s);
        const screen=new Uint16Array(512*1024);
        for(const [top,bottom,x,bank,start,pitch,flip,col,,zoom] of ops.scenes[s]){
            let a=start,v=0;
            const hz=zoom&31;
            for(let y=top;y<Math.min(bottom,224);y++){
                a=(a+pitch)&65535;v+=(zoom>>5)&31;
                if(v>=32){a=(a+pitch)&65535;v-=32;}
                let h=4*hz,dx=x+256;
                for(let i=0;i<1024;i++){
                    const pos=bank*262144+((4*a+(flip?3-i:i))&262143);
                    const pen=(rom[pos>>1]>>(pos&1?0:4))&15;
                    h=(h&63)+hz;
                    if(h<64){
                        if(pen&&pen!==15&&dx<1024)screen[y*1024+dx]=16*col+pen;
                        dx++;
                    }
                    if((i&3)===3&&pen===15)break;
                }
            }
        }
        cache.set(s,screen);return screen;
    }
    for(const [at,cells,lut] of ops.jobs||[]){
        let p=at;
        for(const [s,x,y,line] of cells){
            const a=render(s);
            for(let t=0;t<64;t++){
                const pen=a[(y+(t>>3))*1024+x+256+(t&7)]||0;
                const c=lut[line*2048+pen*2+((t^(t>>3))&1)];
                if(c===undefined)throw Error('Unexpected sprite colour');
                if(t&1)out[p++]|=c;else out[p]=c<<4;
            }
        }
    }
}
function convert(R,D){
    const out=new Uint8Array(D.result.size),v=new DataView(out.buffer);
    out.set(D.host);
    for(const [region,to,from,n] of D.holes)out.set(R[region].subarray(from,from+n),to);
    const dots=v.getUint32(65536),pixels=tiles(R.gfx1),gfx=pack(pixels);
    for(let i=0;i<pixels.length;i++)out[dots+(i>>6)]|=1<<pixels[i];
    for(let i=0;i<8;i++){
        const bank=v.getUint16(0xfe00+2*i);
        if(bank!==65535)out.set(gfx.subarray(i*131072,(i+1)*131072),bank*131072);
    }
    draw(out,R.sprites,D.ops);
    let sum=0;
    for(let i=0xff00;v.getUint16(i)!==65535;i+=6){
        const dest=v.getUint16(i)*32768,type=v.getUint16(i+2),n=v.getUint16(i+4)*32768;
        const src=type===1?R.maincpu:type===0?R.soundcpu:R.sprites.subarray(((type>>8)-64)*32768);
        out.set(src.subarray(0,n),dest);
        for(let j=dest;j<dest+n;j+=2)sum+=v.getUint16(j);
    }
    v.setUint16(0xffee,sum);
    return out;
}
export const scaling=Object.fromEntries(Object.entries(sets).map(([id,set])=>[id,{...set,convert}]));
