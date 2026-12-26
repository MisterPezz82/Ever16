-- the decryption state right after a reset
local m=manager.machine; local c=m.devices[':maincpu']; local s=c.spaces['opcodes']
local function dump(n) local b={}; for a=0,0x3fffe,2 do b[#b+1]=string.pack('>I2',s:read_u16(a)) end; local o=io.open('build/st/'..n,'wb'); o:write(table.concat(b)); o:close() end
print('PC',string.format('%x',c.state['CURPC'].value),m.time:as_double()); dump('boot_0.bin'); local nb=0
local function d() local t={}; for a=0x500,0x5a0,2 do t[#t+1]=string.format('%04x',s:read_u16(a)) end return table.concat(t,' ') end
local w=d(); print(w); local n=0
while n<400 do emu.wait(0.000002); n=n+1; local x=d(); if x~=w then nb=nb+1; dump('boot_'..nb..'.bin'); w=x; print(n,string.format('%x',c.state['CURPC'].value),m.time:as_double()); print(x) end end
m:exit()
