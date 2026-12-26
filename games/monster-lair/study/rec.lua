-- the arcade game played by random players kept alive, its video memory recorded: OUT/rec.bin. ROUND 1-14 by the game's own round select, PART=2 skips to the flying part,
-- PART=3 to its boss, ONE=1 one player, MORTAL=1 nobody helps, DEMO=1 no coins, STOP=1 ends with the round, FRAMES at most
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT'); local E=function(n) local v=os.getenv(n); return v and v~='' and v or nil end
local RD=tonumber(E('ROUND') or '0'); local PART=tonumber(E('PART') or '1'); local F=tonumber(E('FRAMES') or '6000'); local ONE=E('ONE'); local MORTAL=E('MORTAL'); local DEMO=E('DEMO'); local STOP=E('STOP'); local SNAP=tonumber(E('SNAP') or '500')
math.randomseed(tonumber(E('SEED') or '5'))
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
if RD>0 then fl['Test Mode'].user_value=0 end; local FREE=E('FREE'); if FREE then fl['Coin A'].user_value=0; fl['Coin B'].user_value=0; set=function(n,v) if fl[n] and n~='Coin 1' and n~='Coin 2' then fl[n]:set_value(v and 1 or 0) end end end
local rb=function(a) return s:read_u8(0xff0000+a) end; local wb=function(a,v) s:write_u8(0xff0000+a,v) end; local rw=function(a) return s:read_u16(0xff0000+a) end; local ww=function(a,v) s:write_u16(0xff0000+a,v) end
-- for each frame the 128-byte rows of the board's memory that changed. rows 0-511 tiles, 512 text, 544 colours, 576 sprites, 592 work memory c000 and c800, 512 bytes each
local rf=not E('NOREC') and io.open(O..'/rec.bin','wb'); local was={}; local areas={{0x400000,512,0},{0x410000,32,512},{0x840000,32,544},{0x440000,16,576},{0xffc000,4,592},{0xffc800,4,596}}
local function record() local out={}; local c=0
 for _,q in ipairs(areas) do local d=s:read_range(q[1],q[1]+q[2]*128-1,8); if d~=was[q[3]] then local w=was[q[3]]; for i=0,q[2]-1 do local x=d:sub(i*128+1,i*128+128); if not w or x~=w:sub(i*128+1,i*128+128) then c=c+1; out[#out+1]=string.pack('>I2',q[3]+i); out[#out+1]=x end end; was[q[3]]=d end end
 rf:write(string.pack('>I2',c),table.concat(out)) end
local g=io.open(O..'/frames.txt','w'); local f=0; local go,first,n0; local last=''; local parted=1; local quiet=0
local dirs={{'Right'},{'Right'},{'Right'},{'Right','Up'},{'Right','Down'},{'Left'},{'Up'},{'Down'},{},{'Up','Left'},{'Down','Left'}}; local cur={dirs[1],dirs[1]}
local function play() for p=1,ONE and 1 or 2 do local P='P'..p..' '
  if f%(23+p*8)==0 then for _,d in ipairs(cur[p]) do set(P..d,false) end; cur[p]=dirs[math.random(#dirs)]; for _,d in ipairs(cur[p]) do set(P..d,true) end end
  set(P..'Button 1',f%(8+p)<4); if f%(37+p*6)==0 then hold=hold or {}; hold[p]=f+math.random(28) end; set(P..'Button 2',hold and hold[p] and f<hold[p]) end end
N=emu.add_machine_frame_notifier(function() f=f+1
 if not DEMO then
  if not go then local c=f%500; set('Coin 1',f>200 and c>=200 and c<206); set('Coin 2',f>200 and c>=212 and c<218); set(ONE and '1 Player Start' or '2 Players Start',f>200 and c>=300 and c<306 and (c<303 or true)) 
   if rb(0xc90f)&3==1 then if RD>0 then if not n0 then n0=f; wb(0xc912,RD-1) end; wb(0xc912,RD-1); if f>n0+120 then set('P1 Button 1',f%16<8) end end end
   if rb(0xc90f)&1==1 and rb(0xc03e)&12~=0 and rb(0xe501)&0x80~=0 and rb(0xc006)&0x20~=0 then go=f; wb(0xc90f,rb(0xc90f)&0xbf); for _,n in ipairs{'Coin 1','Coin 2','1 Player Start','2 Players Start'} do set(n,false) end; g:write('GO '..f..'\n') end
  else play() end
  if E('SCORE') and go and f==go+200 then s:write_u32(0xffc070,tonumber(E('SCORE'),16)) end     -- a score for the table, so that names are asked
  if MORTAL then local c=f%1500; if go and f<tonumber(E('COINS') or '1e9') then set('Coin 1',c<6); set('Coin 2',c>=20 and c<26); set('1 Player Start',c>=100 and c<106); set('2 Players Start',not ONE and c>=120 and c<126) end
  elseif go then for i,a in ipairs{0xc088,0xc0c0} do if i==1 or not ONE then wb(a,0x1b); wb(a+0x11,3); local e=i==1 and 0xe500 or 0xe540; ww(a+4,0); ww(a+6,100); wb(e+16,rb(e+16)|1); if s:read_u8(0xff0000+e+1)&0x80~=0 and s:read_i16(0xff0000+e+2)>225 then ww(e+2,40); ww(e+12,0) end end end end
  if go and f>go+90 and PART>1 and parted==1 and rb(0xc910)&0x80==0 then wb(0xc03f,rb(0xc03f)|0x80); parted=2 end
  if go and PART>2 and parted==2 and rb(0xc910)&0x80~=0 and rb(0xc006)&0x20~=0 then quiet=quiet+1; if quiet==tonumber(E('WAIT') or '200') then wb(0xc03f,rb(0xc03f)|0x80); parted=3 end end
  if E('STAY') and go and rb(0xc910)&0x40~=0 then end
 end
 if rf and (f>=(tonumber(E('RF') or '1')) and (go or not E('RFGO'))) then record(); if not first then first=f; g:write('FIRST '..f..'\n') end end
 local l=string.format('round %d c910 %02x c911 %02x c90f %02x c006 %02x',rb(0xc912)+1,rb(0xc910)&0xc0,rb(0xc911)&0x80,rb(0xc90f),rb(0xc006)&0x20); if l~=last then g:write(string.format('%d %s scroll %d of %d\n',f,l,rw(0xc01a),rw(0xc05c))); last=l end
 if f%SNAP==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%06d.png',f)) break end end
 if f>=F or (STOP and go and rb(0xc912)~=RD-1) then if not over then over=f+(f>=F and 0 or 200) end end
 if over and f>=over then g:write('END '..f..'\n'); g:close(); if rf then rf:close() end; m:exit() end end)
