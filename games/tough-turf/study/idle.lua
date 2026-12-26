-- nobody touches anything after the stage has begun until CONTPRESS: how long does a player who stands still last?
_G.EXTRA={function(f) if f<760 then return end; local s=manager.machine.devices[':maincpu'].spaces['program']; for _,p in pairs(manager.machine.ioport.ports) do for n,x in pairs(p.fields) do if x.type_class=='controller' or n:find('Start') then x:set_value(0) end end end
 if f%200==0 then _G.IL=_G.IL or io.open(os.getenv('OUT')..'/idle.txt','w'); _G.IL:write(string.format('%d there %02x energy %04x stage %d over %02x\n',f,s:read_u8(0x20100c),s:read_u16(0x2010d6),s:read_u16(0x200800),s:read_u8(0x200803))); _G.IL:flush() end end}
dofile('study/rec.lua')
