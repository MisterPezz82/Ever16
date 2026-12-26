local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local f=0; local c={}
S1=s:install_write_tap(0xdf0000,0xdf000f,'q',function(a,d,k) local z=string.format('%06x=%02x',a,d&255); c[z]=(c[z] or 0)+1; if c[z]<3 then print(f,z,string.format('%x round %d',m.devices[':maincpu'].state['CURPC'].value,s:read_u8(0xffc912))) end end)
