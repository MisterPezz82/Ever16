-- what the sound program reads from the speech chip's status port, next to the chip being busy or not
local m=manager.machine; local io=m.devices[':soundcpu'].spaces['io']; local pr=m.devices[':soundcpu'].spaces['program']; local h=_G.io.open(os.getenv('OUT')..'/busy.txt','w'); local f=0
local function t() return m.time.seconds*1e6+m.time.attoseconds/1e12 end; local z=m.devices[':soundcpu']; local last; local n=0
N=emu.add_machine_frame_notifier(function() f=f+1; if f==1 then R=io:install_read_tap(0x80,0xbf,'b',function(a,d) n=n+1; if d~=last then h:write(string.format('%.0f read %02x=%02x pc %04x (%d reads)\n',t(),a&255,d,z.state['PC'].value,n)); last=d end end)
 W=io:install_write_tap(0x40,0x7f,'w',function(a,d) h:write(string.format('%.0f ctl %02x\n',t(),d)) end) end; if f==400 then h:close(); m:exit() end end)
