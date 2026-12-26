-- the arcade game in MAME with random players, and a recording of the board's memories for each frame.
-- STAGE 0-7 begins there (the program's own way: player 2's buttons held as the game starts), ONE=1 one player, MORTAL=1 nobody helps the players, WEAK=0 leaves
-- the enemies their strength, PATCH=1 the version for the FPGA (tools/mcu.S) with the 8751 idle, DEMO=1 nobody plays, SEED, FRAMES, NOREC, CONT=1 comes back after game over, SNAP=every
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT'); local E=function(n,d) return tonumber(os.getenv(n) or '') or d end
local STAGE=E('STAGE',0); local F=E('FRAMES',5000); local ONE=os.getenv('ONE')=='1'; local MORTAL=os.getenv('MORTAL')=='1'; local WEAK=E('WEAK',1); local SNAP=E('SNAP',500); local DEMO=os.getenv('DEMO')=='1'
math.randomseed(E('SEED',5))
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
for _,n in ipairs{'Coin A','Coin B'} do fl[n].user_value=0 end
if E('DIFF',-1)>=0 then fl['Difficulty'].user_value=E('DIFF',0)<<2 end
if E('DSW2',-1)>=0 then local v=E('DSW2',0); for _,n in ipairs{'Continues','Difficulty','Starting Energy','Demo Sounds','Bonus Energy'} do fl[n].user_value=v&fl[n].mask end end
local function set(n,v) fl[n]:set_value(v and 1 or 0) end
local rf=not os.getenv('NOREC') and io.open(O..'/rec.bin','wb'); local g=io.open(O..'/frames.txt','w'); local was={}
-- 128-byte rows that changed: 0-511 tiles, 512 text, 544 colours, 576 sprites, 592 what the console sees of work memory, 600 the outputs
local areas={{0x400000,512,0},{0x410000,32,512},{0x500000,32,544},{0x300000,16,576},{0x200800,4,592},{0x201000,4,596},{0x200400,1,600}}
local function record() local out={}; local c=0
 for _,q in ipairs(areas) do local d=s:read_range(q[1],q[1]+q[2]*128-1,8); if d~=was[q[3]] then local w=was[q[3]]; for i=0,q[2]-1 do local x=d:sub(i*128+1,i*128+128); if not w or x~=w:sub(i*128+1,i*128+128) then c=c+1; out[#out+1]=string.pack('>I2',q[3]+i); out[#out+1]=x end end; was[q[3]]=d end end
 rf:write(string.pack('>I2',c),table.concat(out)) end
local function patch() local r=m.memory.regions[':maincpu']; local h=io.open(os.getenv('PROG') or 'build/prog.bin','rb'); local d=h:read('a'); h:close(); for a=0,#d-2,2 do local v=string.unpack('>I2',d,a+1); if r:read_u16(a)~=v then r:write_u16(a,v) end end
 local q=m.memory.regions[':mcu']; assert(q:read_u8(0xc0d)==0x12); for a=0xc0d,0xc0f do q:write_u8(a,0) end end
local rb=function(a) return s:read_u8(0x200000+a) end; local rw=function(a) return s:read_u16(0x200000+a) end; local wb=function(a,v) s:write_u8(0x200000+a,v) end; local ww=function(a,v) s:write_u16(0x200000+a,v) end
local dirs={{},{'Right'},{'Right'},{'Right'},{'Right','Up'},{'Right','Down'},{'Left'},{'Left'},{'Up'},{'Down'},{'Left','Up'},{'Left','Down'}}
local all={'Up','Down','Left','Right'}; local cur={{},{}}; local f=0; local last=''; local started=false; local frames={}
local START=E('START',420)
EXTRA=EXTRA or {}
N=emu.add_machine_frame_notifier(function() f=f+1
 if f==60 and os.getenv('PATCH')=='1' then patch() end
 if f==61 and STAGE>0 then local r=m.memory.regions[':maincpu']; assert(r:read_u16(0x754)==0x6000); r:write_u16(0x754,0x4e71); r:write_u16(0x756,0x4e71) end
 if not DEMO then
  local c=f%200; local on=(f>=START and f<START+300) or (MORTAL and (os.getenv('CONT')=='1')) or not MORTAL
  set('1 Player Start',on and f>=START and c>=20 and c<26); set('2 Players Start',on and not ONE and f>=START and c>=24 and c<30)
  for p=1,(ONE and 1 or 2) do local n='P'..p..' '; local me=0x1000+(p-1)*256; if f%5==0 or not cur[p].h then local d={}; local b=cur[p]
    if f%(97+p*31)==0 then b.rnd=f+math.random(20,70); b.way=dirs[math.random(#dirs)]; b.b=math.random(6) end
    if rb(0x807)~=0 or rb(0x802)~=0 or not started then d={rw(0x800)==4 and 'Left' or 'Right'}; b.hit=false elseif (b.rnd or 0)>f then d=b.way; b.hit=b.b<5 else -- towards the nearest enemy, then face him and hit
     local best,bi=1e9; for i=0,7 do local a=0x1200+i*256; if rb(a+12)~=0 and rb(a+13)~=0 then local q=math.abs(rw(a)-rw(me))*2+math.abs(rw(a+4)-rw(me+4)); if q<best then best=q; bi=a end end end
     if bi then local dy,dx=rw(bi)-rw(me),rw(bi+4)-rw(me+4); if dy>3 then d[#d+1]='Down' elseif dy<-3 then d[#d+1]='Up' end; if math.abs(dx)>30 or f%40<5 then d[#d+1]=dx>0 and 'Right' or 'Left' elseif math.abs(dx)<12 then d[#d+1]=dx>0 and 'Left' or 'Right' end; b.hit=best<60 else local go=rw(0x800)==4 and 'Left' or 'Right'; local back=go=='Left' and 'Right' or 'Left' -- nobody there: on, now and then up, down or back round the things in the way
      if not b.w or f%50==0 then b.w=math.random(9) end; local q=b.w; if rb(0x802)~=0 or q<=3 then d={go} elseif q==4 then d={go,'Down'} elseif q==5 then d={go,'Up'} elseif q==6 then d={'Up'} elseif q==7 then d={'Down'} elseif q==8 then d={go,'Down'} else d={back,(f//200)%2==0 and 'Down' or 'Up'} end; b.jump=q==2 or q==5; b.hit=false end end
    for _,x in ipairs(all) do set(n..x,false) end; for _,x in ipairs(d) do set(n..x,true) end; b.h=true end
   local b=cur[p]; if not b.k or f%50==0 then b.k=math.random(8) end; if not(p==2 and not started) then set(n..'Button 1',b.hit and b.k<=5 and f%10<5); set(n..'Button 2',b.hit and b.k>=5 and b.k<=7 and f%12<6); set(n..'Button 3',(b.hit and b.k==8 or b.jump and not b.hit) and f%30<4) end end
  if not started then set('P2 Button 3',f>START-20 and STAGE&1~=0); set('P2 Button 2',f>START-20 and STAGE&2~=0); set('P2 Button 1',f>START-20 and STAGE&4~=0) end
  if f>START+60 and rb(0x903)==0 and rb(0x805)==0 and (rb(0x100c)|rb(0x110c))~=0 then started=true end
  if started and not MORTAL then for p=0,1 do if rb(0x100c+p*256+0)~=0 then if rw(0x10d6+p*256)<0xa00 then ww(0x10d6+p*256,0xfff) end end end; if rw(0x80e)<3 and rb(0x802)==0 and rb(0x903)==0 then wb(0x80f,3) end end
  if started and WEAK==1 and f%60==0 then for i=0,7 do local a=0x1200+i*256; if rb(a+12)~=0 and rw(a+0x2e)>1 and rw(a+0x2e)<0x8000 then ww(a+0x2e,rw(a+0x2e)//3+1) end end end
 end
 for _,x in pairs(EXTRA) do x(f) end
 if rf then record() end
 local st=string.format('stage %d clear %02x over %02x demo %02x 806 %02x 807 %02x timerstop %02x p1 %02x p2 %02x spawn %d outs %02x',rw(0x800),rb(0x802),rb(0x803),rb(0x805),rb(0x806),rb(0x807),rb(0x903),rb(0x100c),rb(0x110c),rw(0xb02),rb(0x449))
 if st~=last then last=st; g:write(f..' '..st..'\n'); g:flush() end
 if f%SNAP==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%05d.png',f)) break end end
 if f>=F then g:close(); if rf then rf:close() end; m:exit() end end)
