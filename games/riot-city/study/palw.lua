-- every write to the arcade's palette memory, grouped by the instruction and picture
local m=manager.machine; local cpu=m.devices[":maincpu"]; local s=cpu.spaces["program"]; local f=0; local N=tonumber(os.getenv("N") or "-1"); local LAST=tonumber(os.getenv("FRAMES") or "3600"); local PADS=os.getenv("PADS") or ""
local r=m.memory.regions[":maincpu"]; if N>=0 then r:write_u8(0x2425,N); if r:read_u16(0x2424)~=N then r:write_u8(0x2425,0); r:write_u8(0x2424,N) end end
local out=io.open(os.getenv("OUT").."/pal.txt","w"); local acc={}
local function hold(name,on) for t,p in pairs(m.ioport.ports) do local x=p.fields[name]; if x then x:set_value(on and 1 or 0) end end end
local pads={}; for a,b,k in PADS:gmatch('(%d+)%-(%d+):([%w ]+)') do pads[#pads+1]={tonumber(a),tonumber(b),k} end
W=s:install_write_tap(0xf60000,0xf60fff,"p",function(a,d,k) local pc=cpu.state["CURPC"].value; local e=(a&0xfff)>>1; local g=e<1024 and 't'..(e>>3) or 's'..((e-1024)>>4); acc[pc]=acc[pc] or {n=0,g={}}; acc[pc].n=acc[pc].n+1; acc[pc].g[g]=string.format('%x=%04x',e,d) end)
SUB=emu.add_machine_frame_notifier(function() f=f+1; W:reinstall()
 local st={}; for _,p in ipairs(pads) do st[p[3]]=st[p[3]] or (f>=p[1] and f<p[2]) end; for k,v in pairs(st) do hold(k,v) end
 local w=m.memory.shares[":workram"]; local wb=function(a) return w:read_u8(a-0xc000) end
 for pc,v in pairs(acc) do local g={}; local c=0; for k,x in pairs(v.g) do c=c+1; if c<7 then g[#g+1]=k..':'..x end end; out:write(string.format('%d pc %x writes %d groups %d scene %d bank %d %d %s\n',f,pc,v.n,c,wb(0xeceb),wb(0xedaa),wb(0xedab),table.concat(g,' '))) end; acc={}
 if f>=LAST then out:close(); m:exit() end end)
