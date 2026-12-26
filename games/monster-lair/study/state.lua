-- the player objects through a mortal game: every change of the long at +0..+0x1f of objects, with the program address that wrote it
local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local cpu=m.devices[':maincpu']
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) fl[n]:set_value(v and 1 or 0) end
fl['Lives'].user_value=0
local f=0; local L={}
local h=io.open(os.getenv('OUT'),'w')
function tap()
 W=s:install_write_tap(0xffc200,0xffdfff,'o',function(o,d,k) if o%64==4 or o%64==6 then local a=cpu.state['CURPC'].value; h:write(string.format('%d %06x %04x %04x pc %06x\n',f,o,d,k,a)) end end) end
N=emu.add_machine_frame_notifier(function() f=f+1
 local c=f%400; if f<700 then set('1 Player Start',f>300 and c>=0 and c<6); set('Coin 1',false) end
 set('P1 Button 1',f%10<5); set('P1 Right',f%200<50); set('P1 Left',f%200>=100 and f%200<150)
 if f==900 then tap() end
 if f%200==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('st%05d.png',f)) break end end
 if f>=3600 then h:close(); m:exit() end end)
