-- where and when the first boss can be hit: the box of every part that asks for shots, each frame, and snapshots while one is open. STAGE2=1 finishes the first part at once
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT'); local fl={}
for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) fl[n]:set_value(v and 1 or 0) end
local b=function(a) return s:read_u8(0xff0000+a) end; local w=function(a) return s:read_i16(0xff0000+a) end; local wb=function(a,v) s:write_u8(0xff0000+a,v) end
local r=m.memory.regions[':maincpu']; local g=io.open(O..'/weak.txt','w'); local f=0; local open={}; local all=0; local shots=0; local lastopen={}
local function box(p) local q=0x18696+r:read_u16(0x1798a+2*(s:read_u16(0xff0000+p+8))); return r:read_i8(q),r:read_i8(q+1),r:read_u8(q+2),r:read_u8(q+3) end
N=emu.add_machine_frame_notifier(function() f=f+1; local c=f%400
 if f==5 then r:write_u16(0x2fee0,0x44fc); r:write_u16(0x2fee2,0); r:write_u16(0x2fee4,0x4e75); for _,a in ipairs{0xe750,0xf7a2,0xf84a} do r:write_u16(a,0x4eb9); r:write_u16(a+2,2); r:write_u16(a+4,0xfee0) end end
 if f<700 then set('Coin 1',f>300 and c<6); set('1 Player Start',f>300 and c>=60 and c<66) end
 if f>=330 and f<870 then set('P1 Button 1',f%10<5) end
 if f>930 then wb(0xc112,1); wb(0xc113,0x40) end
 if f==1400 then wb(0xc031,b(0xc031)|0x20); wb(0xc030,b(0xc030)|0x80) end
 if os.getenv('STAGE2') and f==1750 then wb(0xcd3f,15); end
 if os.getenv('STAGE2') and f>1750 and b(0xcd3f)==15 then local x,y,i,j=box(0xcd00); s:write_u16(0xffc210,w(0xcd10)&0xffff); s:write_u16(0xffc214,(w(0xcd14)+60)&0xffff); set('P1 Up',f%40<20); set('P1 Button 1',f%8<4) end
 if f>=1700 then all=all+1; for _,p in ipairs{0xcd00,0xcdc0} do if b(p)&2~=0 then local h=s:read_u32(0xff0000+p+2); local x,y,i,j=box(p)
   if h==0xa9a6 or h==0xa4de and b(p+59)&1~=0 then if i>0 and j>0 then local k=string.format('%04x',p); open[k]=(open[k] or 0)+1; if f>=(lastopen[p] or 0)+60 then lastopen[p]=f; g:write(string.format('%d part %04x shape %d centre %d,%d half %d,%d\n',f,p,w(p+8),w(p+36)+x,w(p+38)+y,i,j)); for _,q in pairs(m.screens) do q:snapshot(string.format('w%05d_%04x.png',f,p)) break end end end end end end end
 if f>=3400 then for k,v in pairs(open) do g:write('OPEN '..k..' '..v..' of '..all..' frames\n') end; g:close(); m:exit() end end)
