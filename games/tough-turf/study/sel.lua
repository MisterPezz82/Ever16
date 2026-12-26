-- the character select screen, left alone or moved about: snapshots and a recording. TWO=1: two players
local two=os.getenv('TWO')=='2'; local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local O=os.getenv('OUT'); local fl={}
for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) fl[n]:set_value(v and 1 or 0) end
local rf=io.open(O..'/rec.bin','wb'); local was={}; local f=0
local areas={{0x400000,512,0},{0x410000,32,512},{0x840000,32,544},{0x440000,16,576},{0xffc000,4,592}}
local function record() local out={}; local c=0
 for _,q in ipairs(areas) do local d=s:read_range(q[1],q[1]+q[2]*128-1,8); if d~=was[q[3]] then local w=was[q[3]]; for i=0,q[2]-1 do local x=d:sub(i*128+1,i*128+128); if not w or x~=w:sub(i*128+1,i*128+128) then c=c+1; out[#out+1]=string.pack('>I2',q[3]+i); out[#out+1]=x end end; was[q[3]]=d end end
 rf:write(string.pack('>I2',c),table.concat(out)) end
N=emu.add_machine_frame_notifier(function() f=f+1; record()
 set('Coin 1',f>=300 and f<306); set('Coin 2',f>=312 and f<318)
 set('1 Player Start',not two and f>=360 and f<366); set('2 Players Start',two and f>=360 and f<366)
 set('P1 Right',f>=560 and f<900 and f%40<6); set('P1 Button 1',f>=950 and f<956); set('P2 Right',two and f>=1000 and f<1200 and f%40<6); set('P2 Button 1',two and f>=1250 and f<1256)
 if f>=400 and f<1400 and f%50==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%05d.png',f)) break end end
 if f==1400 then rf:close(); m:exit() end end)
