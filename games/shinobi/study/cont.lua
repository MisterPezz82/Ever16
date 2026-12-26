-- continue in free play: no coin is ever put in. One life, nobody plays; once it is lost, PRESS=1 presses Start (from WAIT frames later), PRESS=0 nothing
local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local O=os.getenv('OUT'); local PRESS=os.getenv('PRESS')=='1'; local F=tonumber(os.getenv('FRAMES') or 6000); local W=tonumber(os.getenv('WAIT') or 150)
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local rb=function(a) return s:read_u8(0xff0000+a) end; local wb=function(a,v) s:write_u8(0xff0000+a,v) end
local f,phase,at,last=0,0,0,''; local g=io.open(O..'/cont.txt','w')
N=emu.add_machine_frame_notifier(function() f=f+1; if f==4 then wb(0xf01a,0); wb(0xf01b,0x7c) end
 local fl26,l=rb(0xf026),rb(0xd750); local play=fl26&1==0; local st=false
 if phase==0 then st=f>330 and f%100<6; if play and l>0 and s:read_u16(0xffc04e)>0 then phase=1; at=f end end
 if phase==1 and f==at+400 then if os.getenv('LIVES3')~='1' then wb(0xd750,1) end; phase=2 end
 if phase==2 and l==0 then phase=3; at=f; g:write(f..' last life lost\n') end
 if phase==3 and PRESS and f>=at+W then st=f%60<6; if l>0 then phase=4; at=f; g:write(f..' playing again, lives '..l..'\n') end end
 fl['1 Player Start']:set_value(st and 1 or 0)
 local t=string.format('f026 %02x f01a %02x phase %d lives %d mission %d stage %d',fl26&0x3f,rb(0xf01a),rb(0xf02f),l,rb(0xd780),rb(0xd781)); if t~=last then g:write(f..' '..t..'\n'); last=t end
 if phase>=3 and f%30==0 and f<at+1500 then m.video:snapshot(); g:write(f..' snap\n') end
 if f>=F or (phase==4 and f>at+500) then g:close(); m:exit() end end)
