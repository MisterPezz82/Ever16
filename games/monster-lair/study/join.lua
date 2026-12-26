-- does the second player's Start join a round that is under way? free play, first player starts alone. AT=frames of the 2nd player's Start after the first's
local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
for n,x in pairs(fl) do if n:match('Start') then print(n,string.format('%x',x.mask)) end end
local C=os.getenv('COINS'); if not C then fl['Coin A'].user_value=0; fl['Coin B'].user_value=0 end; local KILL=os.getenv('KILL'); local G=os.getenv('GAME'); if G then local r=m.memory.regions[':maincpu']; local h=io.open(G,'rb'); h:seek('set',0x300000); local d=h:read(0x40000); h:close(); for a=0,#d-2,2 do r:write_u16(a,(string.unpack('>I2',d,a+1))) end
 for a,v in pairs{[0x512]=1,[0x518]=0,[0x51e]=1,[0x524]=2,[0x52a]=1,[0x530]=4} do r:write_u16(a,v) end end      -- GAME=build/live.bin on set wb32d: our program
local AT=tonumber(os.getenv('AT') or '160'); local LEN=tonumber(os.getenv('LEN') or '10'); local f=0; local last=''; local S=os.getenv('BOTH')
N=emu.add_machine_frame_notifier(function() f=f+1; local a=f-300
 local one,two='1 Player Start','2 Players Start'; if S then one,two=two,one end
 if C then for i,n in ipairs{'Coin 1','Coin 2'} do local c=f-200-i*20; fl[n]:set_value((c>=0 and c<6 or a>=AT-60+i*20 and a<AT-54+i*20) and 1 or 0) end end
 if KILL and a>=60 and a<AT-60 then s:write_u8(0xffc099,0); s:write_u8(0xffc088,0) end
 fl[one]:set_value(a>=0 and a<8 and 1 or 0); if os.getenv('SAME') and a<8 then return end; fl[os.getenv('SAME') and one or two]:set_value(a>=AT and a<AT+LEN and 1 or 0)
 local z=string.format('c90f %02x c910 %02x c03e %02x c8a6 %02x round %d',s:read_u8(0xffc90f),s:read_u8(0xffc910),s:read_u8(0xffc03e),s:read_u8(0xffc8a6),s:read_u8(0xffc912)); if z~=last then last=z; if f>295 then print(f,a,z) end end
 for _,q in ipairs{-150,-20,40} do if a==AT+q then m.screens[':screen']:snapshot('join'..q..'.png') end end if a>=148 and a<=AT-1 and a%50==0 then local h=io.open('build/out/cont_'..os.getenv('TAG')..a..'.bin','wb'); for i=0x410000,0x410fff do h:write(string.char(s:read_u8(i))) end; for i=0xff0000+0xc000,0xffffff do h:write(string.char(s:read_u8(i))) end h:close() end if a==AT+400 then m.screens[':screen']:snapshot('join.png'); m:exit() end end)
