-- what each of the three buttons does: one player, each pressed alone, then in pairs, with a picture every 5 frames from the press
local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local O=os.getenv('OUT'); local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
for _,n in ipairs{'Coin A','Coin B'} do fl[n].user_value=0 end; local f=0; local t0; local P={{'1'},{'2'},{'3'},{'1','2'},{'3','1'},{'3','2'}}
N=emu.add_machine_frame_notifier(function() f=f+1; fl['1 Player Start']:set_value((f>=420 and f<800 and f%200>=20 and f%200<26) and 1 or 0)
 if not t0 and f>900 and s:read_u8(0x20100c)~=0 and s:read_u8(0x200903)==0 and s:read_u8(0x200806)==0 then t0=f+20 end
 for i=0,7 do local a=0x201200+i*256; if t0 and s:read_u8(a+12)~=0 then s:write_u16(a+4,0x3000) end end
 if t0 and f>=t0 then local k=(f-t0)//60+1; local q=(f-t0)%60; if k>#P then m:exit() return end; for _,b in ipairs{'1','2','3'} do local on=false; for _,x in ipairs(P[k]) do on=on or x==b end; fl['P1 Button '..b]:set_value((on and q<5) and 1 or 0) end
  if q%6==4 and q<54 then for _,x in pairs(m.screens) do x:snapshot(string.format('b%d_%02d.png',k,q)) break end end end
 if f>4000 then m:exit() end end)
