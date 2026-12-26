-- recordings of the arcade game in MAME for the colours and the checks: build/rec/NAME/rec.bin, one step a picture
-- M 0-4 the mission, S 0-3 a stage, 4 its boss, 5 the bonus stage (M=4 S=5 is the ending). DEMO=1 no one plays. MORTAL=1 the players can be hurt. TWO=1 two players
-- MAGIC=n uses magic n (0-2) now and then. SEED, FRAMES. RF first recorded picture. JP=1 Japanese text. LANE=1 tries the upper floor more
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT'); local env=function(n,d) return tonumber(os.getenv(n) or d) end
local M,S=env('M',-1),env('S',0); local DEMO=env('DEMO',0)==1; local MORTAL=env('MORTAL',0)==1; local TWO=env('TWO',0)==1; local MAGIC=env('MAGIC',-1); local F=env('FRAMES',4000); local RF=env('RF',1); local LANE=env('LANE',0); local EV=env('EV',500)
math.randomseed(env('SEED',5))
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local down={}; local function set(n,v) if not fl[n] then error('no '..n) end; if down[n]~=v then down[n]=v; fl[n]:set_value(v and 1 or 0) end end
-- rows 0-511 tiles, 512 text, 544 colours, 576 sprites, 592 work memory at fff000, 596 at ffd600
local rf=io.open(O..'/rec.bin','wb'); local was={}; local areas={{0x400000,512,0},{0x410000,32,512},{0x840000,32,544},{0x440000,16,576},{0xfff000,4,592},{0xffd600,4,596}}
local function record() local out={}; local c=0
 for _,q in ipairs(areas) do local d=s:read_range(q[1],q[1]+q[2]*128-1,8); if d~=was[q[3]] then local w=was[q[3]]; for i=0,q[2]-1 do local x=d:sub(i*128+1,i*128+128); if not w or x~=w:sub(i*128+1,i*128+128) then c=c+1; out[#out+1]=string.pack('>I2',q[3]+i); out[#out+1]=x end end; was[q[3]]=d end end
 rf:write(string.pack('>I2',c),table.concat(out)) end
local rb=function(a) return s:read_u8(0xff0000+a) end; local wb=function(a,v) s:write_u8(0xff0000+a,v) end; local rw=function(a) return s:read_u16(0xff0000+a) end; local ww=function(a,v) s:write_u16(0xff0000+a,v) end
local g=io.open(O..'/frames.txt','w'); local f,phase,wait,last,dir,jump=0,0,0,'','Right',0; run,cnt=0,0
-- nobody is hurt: the question "was the player hit?" (3d96) is always answered no, but for falling off the bottom
local function patch() local r=m.memory.regions[':maincpu']; assert(r:read_u16(0x3d9c)==0x6700); r:write_u16(0x3d9c,0x6000) end
local function keys(p) local P='P'..p..' '
 if f%23==0 then local r=math.random(20); dir=r<=13 and 'Right' or r<=15 and 'Left' or r<=17 and 'Down' or r<=18 and 'Up' or 'None'; if LANE==1 and r%2==0 then dir='Up' end; jump=(dir=='Up' or math.random(4)==1) and f+math.random(6,20) or 0 end
 for _,d in ipairs{'Right','Left','Down','Up'} do set(P..d,dir==d) end
 set(P..'Button 1',f%9<4); set(P..'Button 2',jump>f); set(P..'Button 3',MAGIC>=0 and f%600<6 and phase==3) end
N=emu.add_machine_frame_notifier(function() local ok,e=pcall(function() f=f+1
 if f==2 then local k={}; for n in pairs(cpu.state) do k[#k+1]=n end; g:write('REGS '..table.concat(k,' ')..'\n') end
 local st=string.format('f026 %02x phase %d mission %d stage %d',rb(0xf026)&0x3f,rb(0xf02f),rb(0xd780),rb(0xd781)); if st~=last then g:write(f..' '..st..'\n'); last=st end
 local play=rb(0xf026)&1==0; local c=rw(0xf02c); run=(play and c==cnt+1) and run+1 or 0; cnt=c      -- run: pictures of play without a break
 if f==4 then wb(0xf01a,0); wb(0xf01b,env('JP',0)*128+0x7c) end      -- the switches: free play, English. The program has read them by now
 if f==5 and not MORTAL then patch() end
 if not DEMO then
  if phase==0 then set(TWO and '2 Players Start' or '1 Player Start',f>env('START',330) and f%100<6); if run>30 then phase=1; wait=f+10 end end
  if phase==1 and f>=wait then set('1 Player Start',false); set('2 Players Start',false); if M>=0 then if M>0 then wb(0xd780,M) end; wb(0xd763,S); ww(0xd79a,1); wb(0xf026,rb(0xf026)|0x20); g:write('JUMP '..f..'\n') end; phase=2; wait=f+30 end
  if phase==2 and f>=wait and (run>5 or S==5) then phase=3; g:write('GO '..f..'\n') end
  if phase>=1 and play then local p=(rb(0xf026)&2~=0) and 1 or 1; keys(p) end
  if phase==3 and not MORTAL then wb(0xd750,4); if rw(0xd79a)<0x100 and rb(0xf026)&0x30==0 and not over then ww(0xd79a,0x300) end; if MAGIC>=0 then wb(0xd778,1); if f%600==590 then wb(0xd779,MAGIC) end end end
  -- WALK=1: who stands still for 4 seconds is put a little further on; who falls is put back up
  if env('WALK',0)==1 and phase==3 and play and run>5 then local x=rw(0xc04e); if not best or x>best+24 or math.abs(x-best)>400 then best=x; since=f end
   if f-since>200 and rw(0xc00c)<0x1b0 then ww(0xc04e,x+56); ww(0xc042,rw(0xc042)-64); since=f-150 end; if rw(0xc042)>=0x640 and rw(0xc042)<0x8000 then ww(0xc042,0x500) end
   if f==env('FREEALL',5500) then wb(0xd76a,rb(0xd76b)) end
   if f%100==0 then g:write(string.format('AT %d x %04x y %04x cam %04x %04x mission %d stage %d host %02x\n',f,x,rw(0xc042),rw(0xf0e0),rw(0xf0e6),rb(0xd780),rb(0xd781),rb(0xd76b))) end end
  -- WIN=f: from picture f on the bonus stage is taken as won (the program goes to 1223e as soon as it waits for the next picture)
  if f>=env('WIN',1e9) and not won and rb(0xd781)==5 then local sp=cpu.state['SP'].value&0xffffff; for q=sp,sp+120,2 do local r=s:read_u32(q); if r==0x11fb4 or r==0x1219c then won=true; s:write_u32(q,0x1223e); g:write('WON '..f..'\n'); break end end end
  -- BOSS=f: from picture f on the boss has one hit left
  if f>=env('BOSS',1e9) and rb(0xd781)==4 and rb(0xc891)>8 then wb(0xc891,8) end
  if rb(0xf026)&0x20~=0 and phase==3 and rb(0xd781)==4 then over=true elseif rb(0xd781)~=4 then over=false end      -- the boss is dead: leave the clock to the tally
  -- KILL=1: time runs out again and again, one life at a time, with a score good enough for the ranking
  if phase==3 and env('KILL',0)==1 and play and run==200 then ww(0xd79a,1); wb(0xd750,1); ww(0xd740,0x0012) end
  if phase==3 and MORTAL and rb(0xd750)==0 and env('CONT',0)==1 then set('1 Player Start',f%50<6) end
 end
 if f>=RF then record() end
 if f%EV==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%05d.png',f)) break end end
 if f>=F then g:close(); rf:close(); m:exit() end end); if not ok and not BAD then BAD=true; print('LUA ERR '..tostring(e)); m:exit() end end)
