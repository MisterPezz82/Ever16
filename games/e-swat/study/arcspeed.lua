-- how fast the arcade board itself runs: game steps a frame and how much of each frame the program works. Plays as study/cmp.lua does
dofile('study/cmp.lua')
local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local w=m.memory.shares[':workram']
local steps,busy,t0,wait=0,0,nil,true; local fr=0; local log=io.open(os.getenv('SPEED'),'w')
local function now() return m.time:as_double() end
-- the main loop waits at 0x658 for the picture interrupt to set c454, then clears it: from the clear to the next look is work
local function hook()
R1=s:install_read_tap(0xffc454,0xffc455,'r',function(o,d,k) if not wait and k&0xff00~=0 and t0 and m.devices[':maincpu'].state['CURPC'].value<0x65e then busy=busy+now()-t0; wait=true end end)
W1=s:install_write_tap(0xffc454,0xffc455,'w',function(o,d,k) if k&0xff00~=0 and (d>>8)==0 then steps=steps+1; t0=now(); wait=false end end)
end       -- set after the board's own start, which moves its memory about and drops them
local n=0
NF=emu.add_machine_frame_notifier(function() fr=fr+1; if fr==200 then hook() end n=0; for i=0,99 do if w:read_u8(0x1000+i*80)&0x80~=0 then n=n+1 end end
 log:write(string.format('%d %d %d %d %.6f %d\n',fr,w:read_u16(0x466),w:read_u16(0xd0c),steps,busy,n)) steps=0 busy=0 if fr%500==0 then log:flush() end end)
