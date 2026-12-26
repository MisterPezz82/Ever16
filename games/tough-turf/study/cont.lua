-- rec.lua with both players nearly out of energy at times, for the continue screen and the end of a game
_G.EXTRA={function(f) local s=manager.machine.devices[':maincpu'].spaces['program']; if f>1500 and f%1500<900 then for p=0,1 do local a=0x2010d6+p*256; if s:read_u16(a)>0x40 and s:read_u16(a)<0x8000 then s:write_u16(a,0x40) end end end end}
dofile('study/rec.lua')
