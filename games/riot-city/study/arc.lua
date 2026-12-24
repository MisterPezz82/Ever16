-- the arcade itself: a picture every EVERY pictures, and the picture's memory beside it
local m=manager.machine; local N=tonumber(os.getenv("N") or "-1"); local dir=os.getenv("OUT"); local EVERY=tonumber(os.getenv("EVERY") or "60"); local LAST=tonumber(os.getenv("FRAMES") or "3600"); local PADS=os.getenv("PADS") or ""
local r=m.memory.regions[":maincpu"]; if N>=0 then r:write_u8(0x2425,N); if r:read_u16(0x2424)~=N then r:write_u8(0x2425,0); r:write_u8(0x2424,N) end end
local function hold(name,on) for t,p in pairs(m.ioport.ports) do local x=p.fields[name]; if x then x:set_value(on and 1 or 0) end end end
local names={":workram",":textram",":tileram",":paletteram",":sprites"}; local h=io.open(dir.."/cap.bin","wb"); local log=io.open(dir.."/log.txt","w"); local f=0
local pads={}; for a,b,k in PADS:gmatch('(%d+)%-(%d+):([%w ]+)') do pads[#pads+1]={tonumber(a),tonumber(b),k} end
SUB=emu.add_machine_frame_notifier(function() f=f+1
 local w=m.memory.shares[":workram"]; local wb=function(a) return w:read_u8(a-0xc000) end
 local st={}; for _,p in ipairs(pads) do st[p[3]]=st[p[3]] or (f>=p[1] and f<p[2]) end; for k,v in pairs(st) do hold(k,v) end
 if f%EVERY==0 then for _,sc in pairs(m.screens) do sc:snapshot(string.format('s%05d.png',f)) break end
  log:write(string.format("%d scene %d disp %02x\n",f,wb(0xeceb),wb(0xedac))); for _,n in ipairs(names) do local s=m.memory.shares[n]; local b={}; for i=0,s.size-1 do b[#b+1]=string.char(s:read_u8(i)) end; h:write(table.concat(b)) end end
 if f>=LAST then h:close(); log:close(); m:exit() end end)
