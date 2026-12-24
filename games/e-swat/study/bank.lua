-- which speech page each value of the sound board's control port brings in
local m=manager.machine; local n=0
S=emu.add_machine_frame_notifier(function() n=n+1; if n==5 then local c=m.devices[':soundcpu']; local io,p=c.spaces['io'],c.spaces['program']; local r=m.memory.regions[':soundcpu']; print('size',r.size)
 for v=0,63 do io:write_u8(0x40,v|0x80); local s=''; for i=0,31 do s=s..string.char(p:read_u8(0x8000+i*97)) end
  local at={}; for b=0,r.size-0x4000,0x4000 do local ok=true; for i=0,31 do if r:read_u8(b+i*97)~=s:byte(i+1) then ok=false break end end if ok then at[#at+1]=string.format('%x',b) end end
   print(v,table.concat(at,' ')) end m:exit() end end)
