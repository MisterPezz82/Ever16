-- as study/rec.lua plays, logging what the sound processor sends its chips, when, and which commands it is given
dofile('study/rec.lua')
local mm=manager.machine; local O=os.getenv('OUT'); local z=mm.devices[':soundcpu']; local io=z.spaces['io']; local pr=z.spaces['program']; local h=_G.io.open(O..'/log.txt','w'); local f=0; TT={}
local function t() return mm.time.seconds*1e6+mm.time.attoseconds/1e12 end
SS=emu.add_machine_frame_notifier(function() f=f+1; if f==1 then
  TT[1]=io:install_write_tap(0,0xff,'sw',function(a,d) h:write(string.format('%.1f w %02x %02x\n',t(),a&0xff,d)) end)
  TT[2]=io:install_read_tap(0xc0,0xff,'sr',function(a,d) h:write(string.format('%.1f r c0 %02x\n',t(),d)) end)
  TT[3]=pr:install_read_tap(0xe800,0xe800,'sm',function(a,d) h:write(string.format('%.1f r c0 %02x\n',t(),d)) end) end; if f%60==0 then h:flush() end end)
