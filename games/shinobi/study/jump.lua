-- the test version's addition to the arcade program (tools/jump.S) tried in MAME: TO=stage (hex) SAFE=0/1 WIN=frame the boss has one hit left
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT'); local TO=tonumber(os.getenv('TO') or 'ff',16); local SAFE=tonumber(os.getenv('SAFE') or 1); local WIN=tonumber(os.getenv('WIN') or 0); local F=tonumber(os.getenv('FRAMES') or 3000)
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local set=function(n,v) fl[n]:set_value(v and 1 or 0) end
local rb=function(a) return s:read_u8(0xff0000+a) end; local wb=function(a,v) s:write_u8(0xff0000+a,v) end; local rw=function(a) return s:read_u16(0xff0000+a) end
do local r=m.memory.regions[':maincpu']; local h=io.open('build/prog_jump.bin','rb'):read('a'); for i=0,0x3ffff do local b=h:byte(i+1); if r:read_u8(i)~=b then r:write_u8(i,b) end end end
local to=0xff; T1={}
local f,t,last,dir=0,0,'','Right'; math.randomseed(7); local g=io.open(O..'/jump.txt','w'); local deaths,l0=0,0
N=emu.add_machine_frame_notifier(function() f=f+1; to=0xff
 if f<=6 then T1[f]=s:install_read_tap(0xc42004,0xc42007,'j',function(a,d,k) if a&2==0 then return (d&0xff00)|to else return (d&0xff00)|SAFE end end) end      -- again and again: the program sets the memory map up meanwhile
 if f==4 then wb(0xf01a,0); wb(0xf01b,0x7c) end
 set('1 Player Start',f>330 and f<900 and f%100<6)
 local play=rb(0xf026)&0x39==0 and rb(0xd750)>0
 if play and rw(0xf02c)>0 then t=t+1; if t==400 and TO~=0xff then to=TO end end
 if f%23==0 then local r=math.random(20); dir=r<=13 and 'Right' or r<=15 and 'Left' or r<=17 and 'Down' or r<=18 and 'Up' or 'None' end
 for _,d in ipairs{'Right','Left','Down','Up'} do set('P1 '..d,play and dir==d) end; set('P1 Button 1',f%9<4); set('P1 Button 2',f%60<5)
 if WIN>0 and f>WIN and rb(0xc891)>8 and rb(0xd781)==4 then wb(0xc891,8) end
 local l=rb(0xd750); Y=Y or {}; Y[f%240]=rw(0xc010); if l<l0 then deaths=deaths+1; local y=0; for _,v in pairs(Y) do if v<0x8000 and v>y then y=v end end; g:write(string.format('DEATH %d mission %d stage %d lowest point of the last 240 pictures %d (1648 on is a fall)\n',f,rb(0xd780),rb(0xd781),y)) end; l0=l
 local st=string.format('f026 %02x mission %d stage %d',rb(0xf026)&0x39,rb(0xd780),rb(0xd781)); if st~=last then g:write(string.format('%d %s clock %04x lives %d\n',f,st,rw(0xd79a),l)); last=st end
 if f>=F then g:write(string.format('END %d deaths %d clock %04x lives %d mission %d stage %d\n',f,deaths,rw(0xd79a),l,rb(0xd780),rb(0xd781))); m.video:snapshot(); g:close(); m:exit() end end)
