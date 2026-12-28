// SPDX-License-Identifier: GPL-3.0-or-later
import {history} from './history.js';
import {sha256} from './zip.js';
import {console68k} from './common.js';

export function install(data,decode){
    const el=id=>document.getElementById(id), results=el('checks'), scan=el('scan');
    const current=new Map(Object.entries(data).map(([id,d])=>[d.json.result.sha256,id]));
    const ready=new Map(), pending=[];
    const read=async f=>new Uint8Array(await f.arrayBuffer());
    const refresh=destination(el,data,ready,read);
    const add=(path,msg)=>{
        const row=document.createElement('li');row.textContent=path+' — '+msg;
        results.append(row);return row;
    };
    async function inspect(file,path,handle){
        if(!/\.(s1b|s16|esw|als|rct)$/i.test(file.name))return;
        if(file.size>4194304){add(path,'Unexpected size, skipped');return;}
        const original=await read(file), hash=await sha256(original);
        if(current.has(hash)){add(path,'Up to date in 0.5');return;}
        const id=history[hash];
        if(!id){add(path,'Unknown build or modified file. Left untouched.');return;}
        const target=data[id].json.result;
        if(!file.name.toLowerCase().endsWith(target.name.slice(-4).toLowerCase())){
            add(path,'Unexpected extension, skipped');return;
        }
        const row=add(path,'Older build. Convert the original ZIP below to update.');
        let patch;
        if(id==='shinobi'||id==='tough-turf'){
            const D=await decode(id), next=original.slice();
            next.set(console68k(D.host,D.fills,next.subarray(0x300000)));
            if(await sha256(next)===target.sha256)patch=next;
        }
        function offer(){
            const bytes=patch||ready.get(id);if(!bytes)return;
            row.textContent=path+' — Update available. ';
            const b=document.createElement('button');row.append(b);
            b.textContent=handle?'Update '+file.name:'Download '+target.name;
            b.onclick=async()=>{
                b.disabled=true;
                try{
                    if(await sha256(bytes)!==target.sha256)throw Error('Update failed verification');
                    if(!handle){
                        const a=document.createElement('a');a.download=target.name;
                        a.href=URL.createObjectURL(new Blob([bytes]));a.click();
                        setTimeout(()=>URL.revokeObjectURL(a.href),60000);return;
                    }
                    if(!confirm('Replace '+path+' with the verified Ever16 0.5 version?'))return;
                    if(await handle.requestPermission({mode:'readwrite'})!=='granted')throw Error('Write access denied');
                    if(await sha256(await read(await handle.getFile()))!==hash)throw Error('File changed. Scan again');
                    const stream=await handle.createWritable();
                    try{await stream.write(bytes);await stream.close();}
                    catch(e){await stream.abort().catch(()=>{});throw e;}
                    if(await sha256(await read(await handle.getFile()))!==target.sha256)throw Error('Read-back failed. Check the card');
                    row.textContent=path+' — Updated and verified';
                }catch(e){row.textContent=path+' — '+e.message;}
                finally{b.disabled=false;}
            };
        }
        pending.push([id,offer]);offer();
    }
    async function walk(dir,path=''){
        for await(const h of dir.values()){
            if(h.kind==='directory'){
                if(!/^(MEGA|System Volume Information|\..*|\$.*)$/i.test(h.name))await walk(h,path+h.name+'/');
            }else if(/\.(s1b|s16|esw|als|rct)$/i.test(h.name)){
                try{await inspect(await h.getFile(),path+h.name,h);}
                catch(e){add(path+h.name,e.message);}
            }
        }
    }
    const fallback=el('folder');
    async function run(fn){
        scan.disabled=true;results.replaceChildren();pending.length=0;el('progress').textContent='Checking…';
        try{await fn();el('progress').textContent=results.childElementCount?'Check complete.':'No Ever16 files found.';}
        catch(e){el('progress').textContent=e.name==='AbortError'?'Check cancelled.':e.message;}
        finally{scan.disabled=false;}
    }
    scan.onclick=()=>window.showDirectoryPicker?run(async()=>walk(await window.showDirectoryPicker({mode:'read'}))):fallback.click();
    fallback.onchange=()=>run(async()=>{for(const f of fallback.files)await inspect(f,f.webkitRelativePath||f.name,null);fallback.value='';});
    return (id,bytes)=>{ready.set(id,bytes);refresh();for(const [key,offer] of pending)if(id===key)offer();};
}

// A blank name uses the selected directory. Permission is requested only on user action.
function destination(el,data,ready,read){
    const choose=el('choose'),save=el('saveAll'),name=el('folderName'),status=el('where'),log=el('saved');
    if(!choose||!window.showDirectoryPicker||!globalThis.crypto?.subtle)return ()=>{};
    el('destination').hidden=false;
    let dir=null,busy=false;
    function refresh(){
        choose.disabled=name.disabled=busy;
        save.disabled=busy||!dir||!ready.size;
        save.textContent='Save '+ready.size+' converted game'+(ready.size===1?'':'s');
    }
    name.oninput=()=>{dir=null;status.textContent='';log.replaceChildren();refresh();};
    choose.onclick=async()=>{
        const leaf=name.value.trim();
        if(leaf.length>255||/[<>:"/\\|?*\x00-\x1f]/.test(leaf)||/[.]$/.test(leaf)||/^(mega|con|prn|aux|nul|com[1-9]|lpt[1-9])(\.|$)/i.test(leaf)){
            status.textContent='Enter one valid folder name outside MEGA.';return;
        }
        dir=null;busy=true;refresh();log.replaceChildren();
        try{
            const parent=await window.showDirectoryPicker({mode:'readwrite'});
            if(/^mega$/i.test(parent.name))throw Error('Choose the card root or a games folder outside MEGA.');
            const path=parent.name+(leaf?'/'+leaf:'');
            if(!confirm((leaf?'Create or use ':'Use ')+path+' as the games folder?')){
                status.textContent='No folder selected.';return;
            }
            dir=leaf?await parent.getDirectoryHandle(leaf,{create:true}):parent;
            status.textContent='Destination: '+path;
        }catch(e){status.textContent=e.name==='AbortError'?'Selection cancelled.':'Folder unavailable. '+e.message;}
        finally{busy=false;refresh();}
    };
    save.onclick=async()=>{
        if(!dir||busy||!ready.size)return;
        const batch=[...ready];busy=true;refresh();log.replaceChildren();
        function report(msg){const item=document.createElement('li');item.textContent=msg;log.append(item);}
        try{
            if(await dir.requestPermission({mode:'readwrite'})!=='granted')throw Error('Write permission denied.');
            for(const [id,bytes] of batch){
                const result=data[id].json.result,file=result.name;
                try{
                    if(await sha256(bytes)!==result.sha256)throw Error('Verification failed before saving');
                    try{
                        await dir.getFileHandle(file);
                        report(file+' already exists. Skipped.');continue;
                    }catch(e){if(e.name!=='NotFoundError')throw e;}
                    const h=await dir.getFileHandle(file,{create:true});
                    if((await h.getFile()).size)throw Error('File appeared during save. Skipped.');
                    const stream=await h.createWritable();
                    try{await stream.write(bytes);await stream.close();}
                    catch(e){await stream.abort().catch(()=>{});throw e;}
                    if(await sha256(await read(await h.getFile()))!==result.sha256)throw Error('Read-back failed. Check the card.');
                    report(file+' saved and verified.');
                }catch(e){report(file+' — '+e.message);}
            }
        }catch(e){report(e.message);}
        finally{busy=false;refresh();}
    };
    refresh();return refresh;
}
