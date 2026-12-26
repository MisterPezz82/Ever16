-- rec.lua, but the buttons depend on nothing but the frame number: the same presses reach the game whatever it does (for the comparison of tools/mcu.S with the 8751)
-- SHIFT=n: they come n frames later, for a game whose stage began n frames later
local sh=tonumber(os.getenv('SHIFT') or '0')
_G.EXTRA={function(f0) if f0<800 then return end; local f=f0-sh; local fl={}; for _,p in pairs(manager.machine.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
 local on=f>=1150; local function r(k,s) return ((f//s)*7919+k*104729)%1009 end; local function put(n,v) fl[n]:set_value(on and v and 1 or 0) end
 for p=1,2 do local n='P'..p..' '; local w=r(p,37)%10; put(n..'Right',w<6); put(n..'Left',w==6); put(n..'Up',w==7 or w==1); put(n..'Down',w==8 or w==2)
  local b=r(p+5,23)%8; for i=1,3 do put(n..'Button '..i,f%10<5 and (b==i or b==i+3)) end end end}
dofile('study/rec.lua')
