-- MAME, round 1 in play: the program's own memory at frame 1200, and pokes: POKE=c10a:01/1300,...  Snapshots from SHOT every 30, a recording when REC=1
local m=manager.machine; local s=m.devices[':maincpu'].spaces['program']; local O=os.getenv('OUT'); local fl={}
for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) fl[n]:set_value(v and 1 or 0) end
local rf=os.getenv('REC') and io.open(O..'/rec.bin','wb'); local was={}; local f=0; local F=tonumber(os.getenv('FRAMES') or '1900'); local SH=tonumber(os.getenv('SHOT') or '1290'); local EV=tonumber(os.getenv('EV') or '30')
local areas={{0x400000,512,0},{0x410000,32,512},{0x840000,32,544},{0x440000,16,576},{0xffc000,4,592}}
local function record() local out={}; local c=0
 for _,q in ipairs(areas) do local d=s:read_range(q[1],q[1]+q[2]*128-1,8); if d~=was[q[3]] then local w=was[q[3]]; for i=0,q[2]-1 do local x=d:sub(i*128+1,i*128+128); if not w or x~=w:sub(i*128+1,i*128+128) then c=c+1; out[#out+1]=string.pack('>I2',q[3]+i); out[#out+1]=x end end; was[q[3]]=d end end
 rf:write(string.pack('>I2',c),table.concat(out)) end
local pk={}; for a,v,t in (os.getenv('POKE') or ''):gmatch('(%x+):(%x+)/(%d+)') do pk[#pk+1]={tonumber(a,16),tonumber(v,16),tonumber(t)} end
N=emu.add_machine_frame_notifier(function() f=f+1; if rf then record() end; local c=f%400
 if f<700 then set('Coin 1',f>300 and c<6); set('1 Player Start',f>300 and c>=60 and c<66) end
 if f>=330 and f<870 then set('P1 Button 1',f%10<5) end
 if f>=1100 then set('P1 Button 1',f%10<5); set('P1 Right',f%200<60); set('P1 Down',f%200>=100 and f%200<140) end
 local RD=tonumber(os.getenv('ROUND') or '0'); if RD>0 and f==930 then s:write_u8(0xffc100,RD-1); s:write_u8(0xffc108,RD-1); s:write_u8(0xffc031,s:read_u8(0xffc031)|0x10); s:write_u8(0xffc030,s:read_u8(0xffc030)|0x80) end
 for _,p in ipairs(pk) do if f==p[3] then s:write_u8(0xff0000+p[1],p[2]) end end
 local R=tonumber(os.getenv('RESCUE') or '1e9'); local r16=function(a) return s:read_u16(0xff0000+a) end
 if f>=R and not done and f<R+300 then if f==R then s:write_u16(0xffc130,7) end; local a=0xda00+0x40*tonumber(os.getenv('WHICH') or '0'); if f<R+60 or f%40<20 then s:write_u16(0xffc210,r16(a+16)); s:write_u16(0xffc214,r16(a+20)) end; if f%50==0 then print('AT',f,r16(0xc210),r16(0xc214),r16(a+16),r16(a+20),r16(0xc15c),r16(0xc15e),r16(0xc130)) end end
 if f>R and r16(0xc130)==6 and not done then done=true; print('SIGN',f) end
 if f==1200 then local h=io.open(O..'/ram.bin','wb'); h:write(s:read_range(0xffc000,0xffffff,8)); h:close(); h=io.open(O..'/text.bin','wb'); h:write(s:read_range(0x410000,0x410fff,8)); h:close() end
 if f>=SH and f%EV==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('s%05d.png',f)) break end end
 if f>=F then if rf then rf:close() end; m:exit() end end)
