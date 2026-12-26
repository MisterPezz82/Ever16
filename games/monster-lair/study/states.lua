-- every decryption state the program uses, dumped once each
local m=manager.machine; local c=m.devices[':maincpu']; local s=c.spaces['opcodes']; local p=c.spaces['program']; local f=0; local seen={}
local fl={}; for t,q in pairs(m.ioport.ports) do for n,x in pairs(q.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
local function dump(sp,n) local b={}; for a=0,0x3fffe,2 do b[#b+1]=string.pack('>I2',sp:read_u16(a)) end; local o=io.open('build/st/'..n,'wb'); o:write(table.concat(b)); o:close() end
C=emu.add_machine_frame_notifier(function() f=f+1; if f==5 then dump(p,'data.bin') end local c=f%400; set('Coin 1',f>300 and c<6); set('1 Player Start',c>=30 and c<36); set('P1 Button 1',f%12<5); set('P1 Button 2',f%90<5); set('P1 Right',f%60<45); if f>8000 then m:exit() end end)
while true do emu.wait(1/60/40.13); local h=0; for a=0x600,0x680,2 do h=(h*33+s:read_u16(a))&0xffffffff end
 local pc=c.state['CURPC'].value; if not seen[h] then seen[h]={f,pc,1}; print(string.format('STATE %08x frame %d pc %x sr %x',h,f,pc,c.state['SR'].value)); dump(s,string.format('op_%08x.bin',h)) else seen[h][3]=seen[h][3]+1 end end
