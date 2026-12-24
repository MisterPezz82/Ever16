#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// The converter without a browser: node convert.mjs [-o FOLDER] riotcity.zip eswat.zip aliensyn.zip ...   (Node 18 or later)
import fs from 'node:fs';import path from 'node:path';import {fileURLToPath} from 'node:url';
import {games,unpack,gather,missing,make} from './src/index.js';
const here=path.dirname(fileURLToPath(import.meta.url)),args=process.argv.slice(2),o=args.indexOf('-o'),out=o<0?'.':args.splice(o,2)[1],read=f=>new Uint8Array(fs.readFileSync(f));
if(!args.length){console.log('usage: node convert.mjs [-o FOLDER] riotcity.zip eswat.zip aliensyn.zip ...');process.exit(2);}
const problems=[],found=await gather(args.map(f=>({name:path.basename(f),bytes:read(f)})),problems);problems.forEach(p=>console.error(p));let bad=problems.length;
for(const id in games){
    const m=missing(id,found),n=games[id].roms.length;
    if(m.length){if(m.length<n){console.log(games[id].title+': these files are missing: '+m.join(', '));bad++;}continue;}
    const j=JSON.parse(fs.readFileSync(path.join(here,'data',id+'.json'))),r=await make(id,unpack(id,j,read(path.join(here,'data',id+'.bin'))),found,()=>{});
    if(!r.exact){console.error(games[id].title+': the result is not the file it should be, so it was not saved');bad++;continue;}
    fs.writeFileSync(path.join(out,r.name),r.bytes);console.log('made '+r.name);}
process.exit(bad?1:0);
