-- the set's memories as MAME joins them: build/wb32d/rgn_<name>.bin. GAME's encrypted programs (FD1094): build/op.bin as the processor sees code, build/data.bin as it reads data
local m=manager.machine
for k,r in pairs(m.memory.regions) do local n=k:match('([%w_]+)$'); local f=io.open('build/wb32d/rgn_'..n..'.bin','wb'); local b={}; for i=0,r.size-1 do b[#b+1]=string.char(r:read_u8(i)); if #b==4096 then f:write(table.concat(b)); b={} end end; f:write(table.concat(b)); f:close(); print('REGION',k,r.size) end
local c=m.devices[':maincpu']; local o=c.spaces['opcodes']; local f=0
N=emu.add_machine_frame_notifier(function() f=f+1; if f==200 then if o then for n,s in pairs{op=o,data=c.spaces['program']} do local h=io.open('build/wb32d/'..n..'.bin','wb'); local b={}; for a=0,0x3fffe,2 do b[#b+1]=string.pack('>I2',s:read_u16(a)) end; h:write(table.concat(b)); h:close(); print('SPACE',n) end end; m:exit() end end)
