-- The console build on MAME's Mega Drive. This script stands in for the FPGA's memory and recolouring.
local env=function(n,d) return os.getenv(n) or d end
local m=manager.machine; local OUT=env('OUT','.'); local LAST=tonumber(env('FRAMES','600')); local EVERY=tonumber(env('EVERY','60'))
local img=io.open('build/game.bin','rb'):read('a')
local ram,lut,lut2,dirty={}, {}, {}, {}; for i=0,0x7ffff do ram[i]=0 end; for i=0,2047 do lut[i]=0; lut2[i]=0 end; for i=0,33 do dirty[i]=0 end
local art,b0,b1=0,0,0
local function word(o) return (img:byte(o+1)<<8)|img:byte(o+2) end
local function recol(w,base,clear,a) local r=0; for s=12,0,-4 do local p=w>>s&15; if not(clear and p==0) then local t=((a>>2)+(s==12 and 0 or s==8 and 1 or s==4 and 0 or 1))&1; r=r|(t==1 and lut2 or lut)[base+p]<<s end end return r end
local function safe(f) return function(...) local r=table.pack(pcall(f,...)); if not r[1] then print('SCRIPT ERROR '..tostring(r[2])); m:exit() return end return table.unpack(r,2) end end
local n=0; local pads={}; for a,b,p,k,q in env('PADS',''):gmatch('(%d+)%-(%d+):(%x+):(%d)/?(%d*)') do pads[#pads+1]={tonumber(a),tonumber(b),tonumber(p,16),tonumber(k),tonumber(q) or 0} end
-- pad bits: 1 A, 2 B, 4 C, 8 start, 10 up, 20 down, 40 left, 80 right
local AUTO=tonumber(env('AUTO','-1')); if AUTO>=0 then math.randomseed(AUTO+7) end
local adir={0x80,0x80,0x80,0x40,0x10,0x20,0x80}; local acur={1,1}
local function auto(w) local st=(w==1 and n%150<8 or w==2 and n%150>=40 and n%150<48) and n>200 and 8 or 0; if n<=400 then return st end
 if n%30==w and acur[w+2]~=n then acur[w]=math.random(#adir); acur[w+2]=n end; return st|adir[acur[w]]|((n+w*3)%10<5 and 1 or 0)|((n+w*41)%140<6 and 2 or 0) end
local PFROM=tonumber(env('PFROM','1e9'))      -- from this frame on PADS plays instead of AUTO
local function keys(w) if AUTO>=0 and n<PFROM then return auto(w) end local k=0; for _,p in ipairs(pads) do if p[4]==w and n>=p[1] and n<p[2] and (p[5]==0 or (n-p[1])%p[5]<p[5]//2) then k=k|p[3] end end return k end
local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local th={64,64}; local leaks={}
local sound=io.open(OUT..'/sound.txt','w')
T={}
local function pc() return cpu.state['CURPC'].value end
local function vline() return s:read_u16(0xc00008)>>8 end
local mt,agg={}, {}
local marks=io.open(OUT..'/marks.txt','w')
CNT={0,0,0}
function MARKS(d) local t=m.time.seconds*1e6+m.time.attoseconds/1e12; if d<0x80 then mt[d]=t else local k=d&127; if mt[k] then marks:write(string.format('%d %d %d\n',n,k,math.floor((t-mt[k])*7.67))) end end end

-- the background keeper: what rtl/bg.sv does
local pages,pos,how={0,0},{0,0},0; sent={}; for i=0,4095 do sent[i]=0 end; local used,rows,edges,misses={},{0,0},0,0
local function raw(l,r,c) -- arcade word behind a cell of the console's 64x32 map
  if l==0 and how&2~=0 then return ram[0x58000+r*64+((c+24)&63)],0x4000,0xfff end
  local y0,x0=pos[l+1]>>8,pos[l+1]&127; local R=r|(((y0&32)~(r<(y0&31) and 32 or 0))); local C=c|(((x0&64)~(c<(x0&63) and 64 or 0)))
  local pg=pages[l+1]>>((R>>5)*8+(C>>6)*4)&15; return ram[0x50000+pg*2048+(R&31)*64+(C&63)],l*0x2000,0x1fff end
function cellof(l,r,c) local w,base,mask=raw(l,r,c); local v=ram[0x60000+base+(w&mask)]; if v==0x8000 then return 0 end; if v==0 or v==0x8001 then return v|0x10000,base+(w&mask) end
  if l==0 then if how&6~=0 then v=v|0x8000 else v=v|(w&0x8000) end elseif how&4~=0 then v=v|(w&0x8000) end; return v,base+(w&mask) end
local function scan()
  if how&8~=0 then for i=0x60000,0x64fff do ram[i]=0 end end
  for i=0,63 do used[i]=0 end; used[0]=1; rows={0,0}; edges=0; misses=0
  for l=0,1 do local tm=l==0 and how&2~=0; for i=0,28 do for k=0,40 do local r,c=((pos[l+1]>>8)+i)&31,((pos[l+1]&127)+k)&63
    if not (tm and (k==40 or i==28)) then local v,key=cellof(l,r,c); local ch=false
     if v>=0x10000 then ch=true; if v==0x10000 then ram[0x60000+key]=0x8001; ram[0x68000+misses]=key; misses=misses+1 end else ch=v~=sent[l*2048+r*64+c]; used[(v&0x3ff)>>4]=(used[(v&0x3ff)>>4] or 0)|1<<(v&15) end
     if ch then if k==0 then edges=edges|1<<(l*2) elseif k==40 then edges=edges|2<<(l*2) else rows[l+1]=rows[l+1]|1<<r end end end end end end end
function REGW(a,d) if a==0x3e0010 then art=d elseif a==0x3e0012 then lut[d>>4]=d&15 elseif a==0x3e0014 then lut2[d>>4]=d&15 elseif a==0x3e0020 then how=d; if d&1~=0 then scan() end elseif a==0x3e0024 or a==0x3e0026 then pages[a==0x3e0024 and 1 or 2]=d elseif a==0x3e0028 then pos[1]=d elseif a==0x3e002a then pos[2]=d end end
function REGR(a) if a==0x3e0020 then return 0 elseif a==0x3e002c then return misses elseif a==0x3e0060 then return rows[1]>>16 elseif a==0x3e0062 then return rows[1]&0xffff elseif a==0x3e0064 then return rows[2]>>16 elseif a==0x3e0066 then return rows[2]&0xffff elseif a==0x3e0068 then return edges
  elseif a==0x3e0080 or a==0x3e0082 then local i=32+((a&2)>>1); local v=dirty[i]; dirty[i]=0; return v elseif a>=0x3e0100 and a<0x3e0180 then return used[(a&0xff)>>1] or 0 end end
-- COSIM: the real FPGA code answers instead, and every answer is compared with this script's
local RQ,RS; if env('REQ','')~='' then RQ=assert(io.open(env('REQ',''),'wb')); RS=assert(io.open(env('RSP',''),'rb')); RQ:setvbuf('full',65536) end
local diff,checked={}, {}
local function clk() return m.time.seconds*50000000+m.time.attoseconds//20000000000 end
local function both(name,f) if not RQ then return safe(f) end return safe(function(a,d,k) local want=f(a,d,k); RQ:write(string.pack('<c1I8I4I2I2',clk()==DMAK and 'D' or 'R',clk(),a,0,0)); RQ:flush(); local got=string.unpack('<I2',RS:read(2)); checked[name]=(checked[name] or 0)+1
  if want and got~=want and a~=0x3e0020 then local c=(diff[name] or 0)+1; diff[name]=c; if c<=6 then print(string.format('DIFF %s frame %d address %06x script %04x fpga %04x',name,n,a,want,got)) end end; return got end) end
local arm; local gone=env('LAUNCH','')==''
if not gone then local function fw(a,d) RQ:write(string.pack('<c1I8I4I2I2','W',clk(),a,d,3)) end
 LT=s:install_write_tap(0x3e0030,0x3e0035,'launch',function(a,d) if gone then return end; loaded=(loaded or 0)+(a==0x3e0032 and 1 or 0); fw(a,d)
  if a==0x3e0034 and d==0x5243 then gone=true; print('LAUNCHED frame '..n..' after '..loaded..' sound words'); T[30]=s:install_read_tap(0,0xfffff,'game',function(a) return word(a) end); arm() end end)
 LR=s:install_read_tap(0x3e0000,0x3e0005,'ids',function(a,d) if a==0x3e0000 or a==0x3e0004 then RQ:write(string.pack('<c1I8I4I2I2','R',clk(),a,0,0)); RQ:flush(); return (string.unpack('<I2',RS:read(2))) end end) end
DT=s:install_write_tap(0xc00004,0xc00007,'dma',function(a,d) if d&0xff80==0x80 or (d&0xfffc)==0x80 then DMAK=clk() end end)
local function send(f) if not RQ then return safe(f) end return safe(function(a,d,k) f(a,d,k); if a<0x2f0000 or a>=0x300000 then RQ:write(string.pack('<c1I8I4I2I2','W',clk(),a,d&0xffff,((k&0xff00)~=0 and 2 or 0)|((k&0xff)~=0 and 1 or 0))) end end) end
local armed; arm=function() if armed then return end armed=true
 T[1]=s:install_write_tap(0x200000,0x2fffff,'ramw',send(function(a,d,k) local i=(a&0xfffff)>>1; local pg=a>>16&15
   if a==0x2f0000 then MARKS(d) return end
   if a>=0x2f0020 and a<0x2f0028 then VC=VC or {}; VC[(a&7)//2+1]=d; if a==0x2f0026 then marks:write(n..' v '..table.concat(VC,' ')..'\n') end return end
   if a>0x2f0000 and a<0x2f0010 then CNT[(a&15)//2]=d; if a==0x2f000c then marks:write(n..' a '..CNT[4]..' '..CNT[5]..' '..d..'\n') end; if a==0x2f0006 then marks:write(n..' c '..CNT[1]..' '..CNT[2]..' '..CNT[3]..'\n') end return end
   if pg==0 then if a==0x200006 then sound:write(n..' '..string.format('%02x',d&255)..'\n') end
   elseif pg==2 then if a==0x220000 then b0=d&7 elseif a==0x220002 then b1=d&7 end
   else local v=(ram[i]&~k&0xffff)|(d&k); if v==ram[i] then return end; ram[i]=v end
   if pg==10 then local r=(a&0xffff)>>7; dirty[r>>4]=dirty[r>>4]|1<<(r&15) elseif pg==11 and a&0xffff<0x1000 then local r=(a&0xfff)>>7; dirty[32+(r>>4)]=dirty[32+(r>>4)]|1<<(r&15) end end))
 T[2]=s:install_read_tap(0x200000,0x2fffff,'ramr',both('arcade RAM',function(a) return ram[(a&0xfffff)>>1] end))
 T[3]=s:install_read_tap(0x300000,0x37ffff,'tile',both('tiles',function(a) local c=a>>5&0x1fff; local t=((c&0x1000~=0 and b1 or b0)<<12)|(c&0xfff); return recol(word(0x100000+t*32+(a&30)),((c>>6)&127)*8,a&0x40000==0,a) end))
 T[4]=s:install_read_tap(0x380000,0x39ffff,'text',both('text',function(a) local c=a>>5&0xfff; return recol(word(0x100000+((b0<<12)|(c&511))*32+(a&30)),(c>>9)*8,true,a) end))
 T[5]=s:install_read_tap(0x3a0000,0x3bffff,'spr',both('sprite art',function(a) return recol(word(((art>>6)<<17)|(a&0x1ffff)~0x0),1024+(art&63)*16,true,a) end))
 T[6]=s:install_read_tap(0x3e0000,0x3e0fff,'regs',both('registers',REGR))
 T[18]=s:install_write_tap(0x3e0000,0x3e0fff,'regw',send(REGW))
 T[19]=s:install_read_tap(0x3c0000,0x3c1fff,'map',both('map',function(a) local l=a>>12&1; local r,c=a>>7&31,a>>1&63; local v=cellof(l,r,c); if v>=0x10000 then v=0 end; sent[l*2048+r*64+c]=v; return v end))
 T[17]=s:install_write_tap(0xffecde,0xffecdf,'wait',safe(function(a,d,k) if k&0xff~=0 then if d&0xff~=0 then MARKS(0x8a) else MARKS(10) end end end))
 for w=1,2 do local ad=0xa10000+2*w
  T[8+w]=s:install_write_tap(ad,ad+1,'th'..w,safe(function(a,d) th[w]=d&64 end))
  T[10+w]=s:install_read_tap(ad,ad+1,'pad'..w,safe(function() local k=keys(w); local b=function(i) return k>>i&1 end
    if th[w]~=0 then return 0xffff~(b(4)|b(5)<<1|b(6)<<2|b(7)<<3|b(1)<<4|b(2)<<5) end return 0xffb3~(b(4)|b(5)<<1|b(0)<<4|b(3)<<5) end)) end
 -- arcade addresses that were missed would land in mirrors of work RAM
 T[13]=s:install_write_tap(0xe00000,0xfeffff,'lw',safe(function(a,d) local p=pc(); local k=string.format('W %06x from %06x',a&0xff0000,p); leaks[k]=(leaks[k] or 0)+1 end))
 T[14]=s:install_read_tap(0xe00000,0xfeffff,'lr',safe(function(a,d) local p=pc(); local k=string.format('R %06x from %06x',a&0xff0000,p); leaks[k]=(leaks[k] or 0)+1 end))
end
if gone then arm() end
local stats={}; for k,v in env('SYMS',''):gmatch('(%w+)=(%x+)') do stats[k]=tonumber(v,16)|0xff0000 end
local log=io.open(OUT..'/frames.txt','w'); local NMAP={}
SCENE=tonumber(env('SCENE','-1'))
local crashed
T[15]=s:install_read_tap(0x8,0x3f,'crash',safe(function(a) if not crashed and n>5 then crashed=true; local r=cpu.state; local l='CRASH frame '..n..string.format(' handler %06x',a); for i=0,7 do l=l..string.format(' d%d %08x a%d %08x',i,r['D'..i].value,i,i<7 and r['A'..i].value or r['SP'].value) end; local sp=r['SP'].value&0xffffff; for i=0,38,2 do l=l..string.format(' %04x',s:read_u16(sp+i)) end; print(l) end end))
SUB=emu.add_machine_frame_notifier(safe(function() n=n+1
 local g=function(a) return s:read_u16(a) end
 local l=string.format('%d scene %d disp %02x late %d frames %d defer %d alloc %d big %d bgfail %d nsat %d',n,g(0xffecea)&255,g(0xffedac)>>8,g(stats.late or 0xff0000),g(stats.frames or 0xff0000),g(stats.defer or 0xff0000),g(stats.alloc or 0xff0000),g(stats.big or 0xff0000),g(stats.bgfail or 0xff0000),g(stats.nsat or 0xff0000))
 log:write(l..'\n')
 if n%EVERY==0 or (n>=tonumber(env('FA','1e9')) and n<=tonumber(env('FB','0'))) then for _,sc in pairs(m.screens) do sc:snapshot(string.format('s%05d.png',n)) break end end
 if n==tonumber(env('DUMP','-1')) then local f=io.open(OUT..'/ram.bin','wb'); for i=0x50000,0x5ffff do f:write(string.pack('>I2',ram[i])) end; f:write(string.pack('>I2I2',b0,b1)); for i=0,2047 do f:write(string.char(lut[i])) end; for a=0xff0000,0xfffffe,2 do f:write(string.pack('>I2',s:read_u16(a))) end; local v=m.devices[':gen_vdp'].items or {}; f:close() end
 if n>=LAST then print(l,string.format('pc %06x',pc())); for k,v in pairs(leaks) do print('LEAK',k,v) end for k,v in pairs(checked) do print('CHECKED',k,v,'different',diff[k] or 0) end; if RQ then RQ:write(string.pack('<c1I8I4I2I2','Q',0,0,0,0)); RQ:flush() end; log:close(); marks:close(); sound:close(); m:exit() end
end))

if env('PROF','')~='' then local A,B=env('PROF',''):match('(%d+)%-(%d+)'); A=tonumber(A); B=tonumber(B); PC={}
 CO=coroutine.create(function() while true do emu.wait(0.000391); if n>=A and n<B then local p=pc(); PC[p]=(PC[p] or 0)+1 elseif n==B and PC then local f=io.open(OUT..'/prof.txt','w'); for k,v in pairs(PC) do f:write(string.format('%x %d\n',k,v)) end f:close(); PC=nil; return end end end); coroutine.resume(CO) end

if env('PAGES','')~='' then local old={-1,-1}; local pf=io.open(OUT..'/pages.txt','w')
 PG=emu.add_machine_frame_notifier(safe(function() for l=1,2 do local v=s:read_u16(0xffedb4+2*l); if v~=old[l] and old[l]>=0 then local x=(0xc0-s:read_u16(0xffedbe+4*l))&0x3ff; local y=s:read_u16(0xffedb6+4*l)&0x1ff; local d,tot=0,0; local set={}
   for r=0,28 do for c=0,40 do local R=((y>>3)+r)&63; local C=((x>>3)+c)&127; local q=((R>>5)*2+(C>>6))*4; local function f(p) return ram[0x50000+((p>>q)&15)*2048+(R&31)*64+(C&63)] end; local a,b=f(old[l]),f(v); if a~=b then d=d+1; set[b]=1 end end end
   for _ in pairs(set) do tot=tot+1 end; pf:write(string.format('%d layer %d %04x>%04x cells %d kinds %d\n',n,l,old[l],v,d,tot)); pf:flush() end; old[l]=v end end)) end

-- END=frame: walk the camera on to the end of the map page, as the arcade would, and note the view
if env('END','')~='' then local E; local at=tonumber(env('END','')); local vf=io.open(OUT..'/view.txt','w')
 EN=emu.add_machine_frame_notifier(safe(function() local c=s:read_i16(0xffedcc)
  if n==at then local m=s:read_u8(0xffedec); E=(m==3) and s:read_i16(0xffede8) or 496-512*math.ceil((496-c+1)/512) end
  if n>=at and E and c>E then c=math.max(E,c-2); s:write_i16(0xffedcc,c); s:write_i16(0xffede8,E) end
  if n>at-300 then vf:write(string.format('%d cam %d lim %d %d mode %d view %d\n',n,s:read_i16(0xffedcc),s:read_i16(0xffede8),s:read_i16(0xffedea),s:read_u8(0xffedec),s:read_i16(stats.viewnow))) end end)) end

-- VDUMP=frame,frame: the console's video memory
if env('VDUMP','')~='' then local want={}; for x in env('VDUMP',''):gmatch('%d+') do want[tonumber(x)]=true end
 VD=emu.add_machine_frame_notifier(safe(function() if want[n] then for t,d in pairs(m.devices) do for k,sp in pairs(d.spaces) do if t:match('vdp') then print('SPACE',t,k,sp.address_mask) ; local f=io.open(OUT..'/vram'..n..'_'..k:gsub('%W','')..'.bin','wb'); for a=0,math.min(0xffff,sp.address_mask)-1,2 do f:write(string.pack('>I2',sp:read_u16(a))) end; f:close() end end end end end)) end

-- LINES=1: frames whose sprite list asks for more than 320 dots on a line, in what is on show
if env('LINES','')~='' then local lf=io.open(OUT..'/lines.txt','w'); local A=stats.sat
 LN=emu.add_machine_frame_notifier(safe(function() local L={}; local a=A; for i=0,79 do local y,sz=s:read_u16(a)-128,s:read_u16(a+2); local w,h=((sz>>10)&3)*8+8,((sz>>8)&3)*8+8
   for l=math.max(y,0),math.min(y+h-1,223) do L[l]=(L[l] or 0)+w end; if sz&127==0 then break end; a=a+8 end
  local o,mx,f=0,0; for l=0,223 do local v=L[l] or 0; if v>320 then o=o+1; f=f or l end; if v>mx then mx=v end end
  if o>0 then lf:write(string.format('%d framed %d lines %d max %d from %d\n',n,s:read_u8(stats.framed),o,mx,f)); lf:flush() end end)) end
