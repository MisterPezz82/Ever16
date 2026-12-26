-- stage 8 won without looking: PAT chooses a pattern of buttons that depends on the frame number only, SHIFT moves it. For the whole-system run, where nobody can look
local sh=tonumber(os.getenv('SHIFT') or '0'); local pat=tonumber(os.getenv('PAT') or '1')
-- period of the walk, its left part, frames between blows, button
local P={{120,60,12,2},{120,60,20,2},{80,40,12,2},{120,60,8,2},{120,40,12,2},{160,80,20,2}}; local w=P[pat]
_G.LOG=_G.LOG or io.open(os.getenv('OUT')..'/boss.txt','w')
_G.EXTRA={function(f0) if f0%100==0 then local s=manager.machine.devices[':maincpu'].spaces['program']; local t=f0..''; for i=0,3 do local a=0x201200+i*256; t=t..string.format(' | %02x %04x %d,%d',s:read_u8(a+12),s:read_u16(a+0x2e),s:read_u16(a),s:read_u16(a+4)) end; for i=0,1 do local a=0x201000+i*256; t=t..string.format(' P %04x %d,%d',s:read_u16(a+0xd6),s:read_u16(a),s:read_u16(a+4)) end; _G.LOG:write(t..'\n'); _G.LOG:flush() end
 local ff=f0-sh; if f0<900 then return end; local fl={}; for _,p in pairs(manager.machine.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
 for p=1,2 do local n='P'..p..' '; local f=ff+(p-1)*w[1]//2; local q=f%w[1]; local function put(k,v) fl[n..k]:set_value(v and 1 or 0) end
  put('Left',q<w[2]); put('Right',q>=w[2]); local v=(f//97)%4; put('Up',v==1 and f%40<20); put('Down',v==3 and f%40<20); for i=1,3 do put('Button '..i,i==w[4] and f%w[3]<w[3]//2) end end end}
dofile('study/rec.lua')
