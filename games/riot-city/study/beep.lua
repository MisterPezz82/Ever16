local m=manager.machine; local s=m.devices[":maincpu"].spaces["program"]; local f=0
SUB=emu.add_machine_frame_notifier(function() f=f+1; local k=f-120; if k>=0 and k%60==0 and k<60*40 then s:write_u8(0xf00007,0xff) end; if k>=0 and k%60==6 and k<60*40 then s:write_u8(0xf00007,0x20+k//60) end; if f>120+60*40 then m:exit() end end)
