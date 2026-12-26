-- the whole game played by random players, a checksum of all the board's memories for each picture: build/out/hash_NAME.txt. MERGED=1 puts build/prog.bin over the program
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local f=0
if os.getenv('MERGED') then local r=m.memory.regions[':maincpu']; local h=io.open('build/prog.bin','rb'); local d=h:read('a'); h:close(); for a=0,#d-2,2 do r:write_u16(a,(string.unpack('>I2',d,a+1))) end
 for a,v in pairs{[0x512]=1,[0x518]=0,[0x51e]=1,[0x524]=2,[0x52a]=1,[0x530]=4} do r:write_u16(a,v) end end      -- wb32d's ROM board has its chips in other places
local h=io.open('build/out/hash_'..os.getenv('NAME')..'.txt','w')
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
local RD=tonumber(os.getenv('ROUND') or ''); local go
math.randomseed(tonumber(os.getenv('SEED') or '1'))
local A={{0x400000,0x8000},{0x410000,0x1000},{0x840000,0x1000},{0x440000,0x800},{0xffc000,0x4000}}
local function crc(d) local a,b=1,0; for i=1,#d,8 do local x=string.unpack('>I8',d,i); a=(a*31+x)&0xffffffffffff; end return a end
-- the last three words of a sprite are the chip's own, and wb32d has half the pictures
local function sp() local d=s:read_range(0x440000,0x4407ff,8); local o={}; for i=1,#d,16 do o[#o+1]=d:sub(i,i+9) end return table.concat(o) end
N=emu.add_machine_frame_notifier(function() f=f+1; local c=f%400; set('Coin 1',f>1500 and c<6); set('Coin 2',f>1500 and c>=10 and c<16); set('1 Player Start',c>=30 and c<36); set('2 Players Start',c>=50 and c<56)
 for p=1,2 do set('P'..p..' Button 1',f%(8+p)<4); set('P'..p..' Button 2',f%(50+7*p)<20) if f%30==0 then set('P'..p..' Right',math.random()<0.6); set('P'..p..' Left',math.random()<0.1); set('P'..p..' Up',math.random()<0.3); set('P'..p..' Down',math.random()<0.3) end end
 -- ROUND: the game's own round select, players kept alive, the platform part ended after 2,500 pictures and the way to the boss after 4,000
 if RD then local b=function(x) return s:read_u8(0xff0000+x) end; local wb=function(x,v) s:write_u8(0xff0000+x,v) end; if f<5 then fl['Test Mode'].user_value=0 end
  if not go then if b(0xc90f)&3==1 or b(0xc90f)&3==3 then wb(0xc912,RD-1); if f>1700 then set('P1 Button 1',f%16<8) end end; if b(0xc90f)&1==1 and b(0xc03e)&12~=0 and b(0xe501)&0x80~=0 and b(0xc006)&0x20~=0 then go=f; wb(0xc90f,b(0xc90f)&0xbf) end
  else for i,a in ipairs{0xc088,0xc0c0} do wb(a,0x1b); wb(a+0x11,3); local e=i==1 and 0xe500 or 0xe540; s:write_u16(0xff0000+a+4,0); s:write_u16(0xff0000+a+6,100); wb(e+16,b(e+16)|1); if b(e+1)&0x80~=0 and s:read_i16(0xff0000+e+2)>225 then s:write_u16(0xff0000+e+2,40); s:write_u16(0xff0000+e+12,0) end end
   if (f>=go+2500 and f<go+4000 and b(0xc910)&0x80==0) or f==go+4000 then wb(0xc03f,b(0xc03f)|0x80) end
   if f%500==0 then print(f,string.format('round %d part %02x',b(0xc912)+1,b(0xc910)&0xc0)) end end end
 local o={}; for _,q in ipairs(A) do o[#o+1]=string.format('%x',crc(q[1]==0x440000 and sp() or s:read_range(q[1],q[1]+q[2]-1,8))) end h:write(f..' '..table.concat(o,' ')..'\n')
 if f%1000==0 and not os.getenv('NOSNAP') then for _,x in pairs(m.screens) do x:snapshot(string.format('h_%s_%05d.png',os.getenv('NAME'),f)) break end end
 if f>=tonumber(os.getenv('FRAMES') or '6000') then h:close(); m:exit() end end)
