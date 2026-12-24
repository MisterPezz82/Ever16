-- a digest of the game's memory every picture, with the same button presses for both programs
local m=manager.machine; local O=os.getenv('OUT'); local F=tonumber(os.getenv('FRAMES')); math.randomseed(tonumber(os.getenv('SEED') or '1')); local f=0; local h=io.open(O,'w')
local fl={}; for t,q in pairs(m.ioport.ports) do for n,x in pairs(q.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
local d={'Left','Right','Right','Right','Up','Down'}; local cur={}
local w=m.memory.shares[':workram']; local S={}; for _,n in ipairs{':workram',':textram',':tileram',':paletteram',':sprites'} do S[#S+1]=m.memory.shares[n] end
local GO=tonumber(os.getenv('AREA') or '-1')
local CAP=os.getenv('CAPNAME') and io.open('build/cap/'..os.getenv('CAPNAME')..'.bin','wb'); local CAPN=tonumber(os.getenv('EVERY') or '50'); b0,b1=0,0
local top={}; local CAPFROM=tonumber(os.getenv('CAPFROM') or '0'); local PM=os.getenv('POKE') and {os.getenv('POKE'):match('(%d+):(%d+)')}
local hit=false
C=emu.add_machine_frame_notifier(function() f=f+1;  if PM and f==tonumber(PM[1]) then w:write_u16(0x466,tonumber(PM[2])) w:write_u8(0x1006,0) end if CAP and f==10 then T1=m.devices[':maincpu'].spaces['program']:install_write_tap(0x3e2000,0x3e2003,'b',function(o,d,k) if o&2==0 then b0=d&0xff else b1=d&0xff end end) end if GO>=0 and not hit and w:read_u16(0x466)==28 then hit=true; w:write_u16(0x45c,GO//3); w:write_u16(0x45a,GO%3) end
 if GO>=0 and hit then if w:read_u16(0x80e)<9 then w:write_u16(0x80e,3) end if w:read_u16(0x84e)<9 then w:write_u16(0x84e,3) end if f%50==0 then w:write_u8(0x460,0x60) end if CAP then for _,a in ipairs{0x810,0x850} do local v=w:read_u16(a); if v<0x8000 and v>(top[a] or 0) then top[a]=v end if top[a] and w:read_u16(0x466)==44 then w:write_u16(a,top[a]) end end end end local c=f%300; if PM and os.getenv('QUIET') and f>=tonumber(PM[1]) then if f==tonumber(PM[1]) then for k,x in pairs(fl) do if k:match('^P%d') or k:match('Start') or k:match('Coin %d') then x:set_value(0) end end end elseif not os.getenv('DEMO') then set('Coin 1',c<6); set('Coin 2',c>12 and c<18); set('1 Player Start',c>=30 and c<36); set('2 Players Start',c>=60 and c<66)
 for p=1,2 do if f%(20+p*7)==0 then if cur[p] then set('P'..p..' '..cur[p],false) end cur[p]=d[math.random(#d)]; set('P'..p..' '..cur[p],true) end set('P'..p..' Button 1',f%12<5); set('P'..p..' Button 2',f%70<5) end end
 if f%10==0 then local x=0; for k,s in ipairs(S) do if k==1 then for i=0,0x2ffc,4 do x=(x*33+s:read_u32(i))&0xffffffff end else for i=0,s.size-4,4 do x=(x*33+s:read_u32(i))&0xffffffff end end end
 h:write(string.format('%d %08x mode %d area %d.%d cam %d\n',f,x,w:read_u16(0x466),w:read_u16(0x45c),w:read_u16(0x45a),w:read_u16(0xd0c))) end
 if CAP and f%CAPN==0 and f>=CAPFROM then local b={}; for _,q in ipairs(S) do for i=0,q.size-1 do b[#b+1]=string.char(q:read_u8(i)) end end; b[#b+1]=string.pack('>I2I2',b0,b1); CAP:write(table.concat(b)); if f%(CAPN*8)==0 then for _,sc in pairs(m.screens) do sc:snapshot(string.format('%s_%05d.png',os.getenv('CAPNAME'),f)) break end end end
 if f>=F then h:close(); m:exit() end end)
if os.getenv('OWN') then local own=io.open('build/own.bin','rb'):read('a'); local cp=m.devices[':maincpu']; local sp=cp.spaces['program']; local n=0; local ring={}
 -- stop where the program leaves the code we know
 local function look(pc) ring[#ring+1]=string.format('%x',pc); if #ring>60 then table.remove(ring,1) end end
 while true do emu.wait(1/60/300); local pc=cp.state['CURPC'].value; look(pc); if f>10 and (pc>=0x80000 or own:byte(pc+1)==0) then n=n+1
  local st={}; local a=cp.state['SP'].value; for i=0,14 do st[#st+1]=string.format('%x',sp:read_u16(a+i*2)) end
  print('LOST f'..f..' pc '..string.format('%x',pc)..' via '..table.concat(ring,' ')..' stack '..table.concat(st,' ')..' a5 '..string.format('%x',cp.state['A5'].value)); io.stdout:flush(); if n>3 then os.exit(0) end end end end
