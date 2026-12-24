-- how long the arcade program works on each game step. ROUND 0-6, BOSS=1 goes to the boss, CLK scales the processor, two players
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT')
local RD=tonumber(os.getenv('ROUND') or '0'); local BOSS=os.getenv('BOSS')=='1'; local F=tonumber(os.getenv('FRAMES') or "5500"); local CLK=tonumber(os.getenv('CLK') or '1'); local ONE=os.getenv('ONE')=='1'
math.randomseed(tonumber(os.getenv('SEED') or '5'))
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
-- the recording: for each frame the 128-byte rows of the board's video memory that changed. rows 0-511 tiles, 512 text, 544 colours, 576 sprites, 592 work memory
if fl['Lives'] and os.getenv('MORTAL')~='1' then fl['Lives'].user_value=0 end
local RF=tonumber(os.getenv('RF') or '1'); local rf=io.open(O..'/rec.bin','wb'); local was={}
local areas={{0x400000,512,0},{0x410000,32,512},{0x840000,32,544},{0x440000,16,576},{0xffc000,4,592}}
function record() local out={}; local c=0
 for _,q in ipairs(areas) do local d=s:read_range(q[1],q[1]+q[2]*128-1,8); if d~=was[q[3]] then local w=was[q[3]]; for i=0,q[2]-1 do local x=d:sub(i*128+1,i*128+128); if not w or x~=w:sub(i*128+1,i*128+128) then c=c+1; out[#out+1]=string.pack('>I2',q[3]+i); out[#out+1]=x end end; was[q[3]]=d end end
 rf:write(string.pack('>I2',c),table.concat(out)) end
function patch() if os.getenv('INV') then local r=m.memory.regions[':maincpu']      -- the test version's invulnerable players: the three questions always say no
 r:write_u16(0x2fee0,0x44fc); r:write_u16(0x2fee2,0); r:write_u16(0x2fee4,0x4e75)
 for _,a in ipairs{0xe750,0xf7a2,0xf84a} do assert(r:read_u16(a)==0x0829); r:write_u16(a,0x4eb9); r:write_u16(a+2,2); r:write_u16(a+4,0xfee0) end end end
local score=0; local dead,hurt,hp,was2={0,0},0,0,{}
local W=nil; for k,v in pairs(m.memory.shares) do if k:match('sprite') then SP=v end end
local function rb(a) return s:read_u8(0xff0000+a) end; local function wb(a,v) s:write_u8(0xff0000+a,v) end
local h=io.open(O..'/steps.txt','w'); local g=io.open(O..'/frames.txt','w')
local function now() return m.time:as_double() end
local irq,start,working=0,nil,false; local steps=0; local f=0; local phase=os.getenv('DEMO') and 9 or 0; local wait=0
local function hook()
 R1=s:install_read_tap(0xffc022,0xffc023,'r',function(o,d,k) if k&0xff00==0 then return end
   if cpu.state['CURPC'].value~=0x2c48 then return end
   if working then working=false; h:write(string.format('%d %.6f %d %d\n',f,now()-start,rb(0xc100),rb(0xc031))) end
   if d&0x0100~=0 then working=true; start=irq; steps=steps+1 end end)
 W1=s:install_write_tap(0xffc022,0xffc023,'w',function(o,d,k) if k&0xff00~=0 and d&0x0100~=0 then if not working then irq=now() end end end)
end
local dirs={{},{'Right'},{'Right'},{'Right','Up'},{'Right','Down'},{'Left'},{'Up'},{'Down'},{'Left','Up'},{'Left','Down'},{'Up'},{'Down'}}; local c1,c2=dirs[1],dirs[1]
function watch(n) for i,a in ipairs{0xc202,0xc282} do local v=s:read_u32(0xff0000+a); if v~=was2[i] and (v==0x6562 or v==0x6426) then dead[i]=dead[i]+1 end was2[i]=v end
 local x=s:read_u32(0xffc070); if x~=0 and x~=score then hurt=hurt+1 end score=x
 local v=s:read_u8(0xffc100); if v~=hp then g:write('ROUND '..v..' at '..n..'\n'); hp=v end end
local base=0
N=emu.add_machine_frame_notifier(function() f=f+1; if f==5 then patch() end; if f>=250 and f%200==50 and (phase<3 or not os.getenv('NOREC')) then hook() end; if phase==3 and R1 and os.getenv('NOREC') then R1:remove(); W1:remove(); R1=nil end
 if phase==0 then local c=f%400; set('Coin 1',f>300 and c<6); set('Coin 2',f>300 and c>=10 and c<16); if ONE then set('1 Player Start',c>=60 and c<66 and f>300) else set('2 Players Start',c>=60 and c<66 and f>300); set('1 Player Start',c>=70 and c<76 and f>300) end end
 if phase<9 and f%31==0 then for _,d in ipairs(c1) do set('P1 '..d,false) end c1=dirs[math.random(#dirs)]; for _,d in ipairs(c1) do set('P1 '..d,true) end end
 if phase<9 and not ONE and f%37==0 then for _,d in ipairs(c2) do set('P2 '..d,false) end c2=dirs[math.random(#dirs)]; for _,d in ipairs(c2) do set('P2 '..d,true) end end
 if phase<9 then set('P1 Button 1',f%10<5) end; if phase<9 and not ONE then set('P2 Button 1',f%12<6) end
 if phase>0 and phase<9 and os.getenv('MORTAL')~='1' then set('Coin 1',f%200<6); set('1 Player Start',f%200>=30 and f%200<36); if not ONE then set('Coin 2',f%200>=10 and f%200<16); set('2 Players Start',f%200>=50 and f%200<56) end end
 if phase>=1 and phase<9 then wb(0xc112,1); wb(0xc113,0x40) end
 -- phases: wait for play (steps running), jump to the round, then to the boss
 if steps>0 then base=base+1 else base=0 end
 if phase==0 and base>30 and rb(0xc030)&2==0 then phase=1; wait=f+tonumber(os.getenv('JAT') or '60') end
 if phase==1 and f>wait and steps>0 then if RD>0 then wb(0xc100,RD-1); wb(0xc108,RD-1); wb(0xc031,rb(0xc031)|0x10); wb(0xc030,rb(0xc030)|0x80) end phase=2; wait=f+(RD>0 and 700 or 400) end
 if phase==2 and f>wait and base>30 then phase=3; if BOSS then wb(0xc031,rb(0xc031)|0x20); wb(0xc030,rb(0xc030)|0x80) end g:write('GO '..f..'\n') end
 if os.getenv('MORTAL')=='1' and phase>0 then set('Coin 1',f%200<6 and f%4000<2200); set('1 Player Start',f%200>=30 and f%200<36 and f%4000<2200); set('2 Players Start',f%200>=50 and f%200<56 and f%4000<2200 and not ONE) end
 if os.getenv('END')=='1' and phase==3 and f==wait+1500 then wb(0xcb80,1); wb(0xcb82,0); wb(0xcb83,0); wb(0xcb84,0xed); wb(0xcb85,0xbe); wb(0xcb98,0); wb(0xcb99,0) end
 if phase==3 then watch(f) end
 if f>=RF and not os.getenv('NOREC') then record() end
 if f%(os.getenv('NOREC') and 2000 or 500)==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%05d.png',f)) break end end
 if f>=F then g:write(string.format('DIED %d %d shots that hit %d state %02x round %d\n',dead[1],dead[2],hurt,rb(0xc030),rb(0xc100))); h:close(); g:close(); rf:close(); m:exit() end end)
