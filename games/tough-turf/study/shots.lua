-- the first boss (or ROUND's) in MAME: which parts of it a shot can hit, with each weapon. WEAPON 0-4, STAND dx,dy from the part that can be hit, DIR
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local O=os.getenv('OUT'); local fl={}
for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) fl[n]:set_value(v and 1 or 0) end
local b=function(a) return s:read_u8(0xff0000+a) end; local w=function(a) return s:read_i16(0xff0000+a) end; local wb=function(a,v) s:write_u8(0xff0000+a,v) end; local ww=function(a,v) s:write_u16(0xff0000+a,v&0xffff) end
local WP=tonumber(os.getenv('WEAPON') or '-1'); local ST=os.getenv('STAND'); local DX,DY; if ST then DX,DY=ST:match('(-?%d+)/(-?%d+)') end; local DIR=os.getenv('DIR') or 'Up'; local RD=tonumber(os.getenv('ROUND') or '0')
local H={{0x81c8,0x81c8,0x81c8,0x81c8},{0x8600,0x862c,0x8600,0x869c},{0x8968,0x8968,0x8968,0x8968},{0x7fde,0x7fde,0x7fde,0x7fde},{0x7e86,0x7e86,0x7e86,0x7e86}}
local g=io.open(O..'/shots.txt','w'); local f=0; local parts,tested,hits,fired={}, {}, {},0; local was={}; local hitpart; local fg=0; local last=tonumber(os.getenv('FRAMES') or '2600'); local go; local kinds={}; local cnt={}; local took,harm=0,0
local function patch() local r=m.memory.regions[':maincpu']; r:write_u16(0x2fee0,0x44fc); r:write_u16(0x2fee2,0); r:write_u16(0x2fee4,0x4e75)
 for _,a in ipairs{0xe750,0xf7a2,0xf84a} do assert(r:read_u16(a)==0x0829); r:write_u16(a,0x4eb9); r:write_u16(a+2,2); r:write_u16(a+4,0xfee0) end end
local function tap()
 -- f66a/f54e: a part asks whether a shot touches it. f70a/f5fa: one does
 A=s:install_read_tap(0xf66a,0xf66b,'t1',function() local p=cpu.state['A6'].value&0xffff; tested[p]=(tested[p] or 0)+1; hitpart=p end)
 B=s:install_read_tap(0xf54e,0xf54f,'t2',function() local p=cpu.state['A6'].value&0xffff; tested[p]=(tested[p] or 0)+1 end)
 C=s:install_read_tap(0xf714,0xf715,'h1',function() local p=cpu.state['A6'].value&0xffff; hits[p]=(hits[p] or 0)+1 end)
 D=s:install_read_tap(0xf604,0xf605,'h2',function() local p=cpu.state['A6'].value&0xffff; hits[p]=(hits[p] or 0)+1 end) end
N=emu.add_machine_frame_notifier(function() f=f+1; if f==5 and os.getenv('INV') then patch() end
 local c=f%400; if f<700 then set('Coin 1',f>300 and c<6); set('1 Player Start',f>300 and c>=60 and c<66) end
 if f>=330 and f<870 then set('P1 Button 1',f%10<5) end
 if f==930 then if RD>0 then wb(0xc100,RD); wb(0xc108,RD); wb(0xc031,b(0xc031)|0x10); wb(0xc030,b(0xc030)|0x80) end end
 if f==1400 then wb(0xc031,b(0xc031)|0x20); wb(0xc030,b(0xc030)|0x80); g:write('boss asked, round '..b(0xc100)..'\n') end
 if f>930 then wb(0xc112,1); wb(0xc113,0x40) end
 if f==1700 then tap(); go=true end
 if go then
  if WP>=0 then wb(0xc23f,WP); for i=0,3 do local a=0xc400+i*96; if b(a)&2==0 then wb(a,1); ww(a+4,H[WP+1][i+1]); wb(a+63,WP) end end end
  if DX then ww(0xc210,w(0xcd10)+DX); ww(0xc214,w(0xcd14)+DY); set('P1 '..DIR,f%40<20) end
  set('P1 Button 1',f%8<4)
  for i=0,7 do local a=0xc400+i*96; local on=b(a)&2; local c=b(a+81); if c>(cnt[i] or 0) then took=took+1 end; cnt[i]=c; if on~=0 and was[i]~=on then fired=fired+1 end; was[i]=on end
  for a=0xc880,0xdf00,0x60 do if b(a)&2~=0 then local h=s:read_u32(0xff0000+a+2); local k=string.format('%04x %06x',a,h); kinds[k]=(kinds[k] or 0)+1 end end
  if DX then local c=b(0xcd3f); if c>0 then harm=harm+c; wb(0xcd3f,0) end end
  if f%100==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%05d.png',f)) break end; g:write(string.format('%d player %d,%d weapon %d part %s at %s fired %d state %02x cam %d,%d boss flags %02x %02x\n',f,w(0xc210),w(0xc214),b(0xc23f),hitpart and string.format('%04x',hitpart) or '-',hitpart and (w(hitpart+16)..','..w(hitpart+20)) or '-',fired,b(0xc200),w(0xc15c),w(0xc15e),b(0xcca0),b(0xccdb))) end
 end
 if f>=last then for k,v in pairs(kinds) do g:write('OBJ '..k..' '..v..'\n') end for k,v in pairs(tested) do g:write(string.format('PART %04x handler %06x asked %d hit %d damage %d shape %d\n',k,s:read_u32(0xff0000+k+2),v,hits[k] or 0,b(k+63),w(k+8))) end g:write('FIRED '..fired..' TOOK '..took..' HARM '..harm..'\n'); g:close(); m:exit() end end)
