local m=manager.machine; local c=m.devices[':maincpu']; local s=c.spaces['opcodes']; local seen={}
for i=1,300 do local b={}; for a=0x400,0x47e,2 do b[#b+1]=string.format('%04x',s:read_u16(a)) end; b=table.concat(b); if not seen[b] then seen[b]=1; print('BOOT '..string.format('%x ',c.state['CURPC'].value)..b) end emu.wait(1e-6) end m:exit()
