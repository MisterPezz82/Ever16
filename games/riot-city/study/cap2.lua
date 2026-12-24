-- start at scene N, play with both players, save the picture state twice a second
local MODE=os.getenv("MODE")
local m=manager.machine; local N=tonumber(os.getenv("N")); local dir=os.getenv("OUT"); local cpu=m.devices[":maincpu"]
local r=m.memory.regions[":maincpu"]; 
local function rb(a) return r:read_u8(a) end
local off=(rb(0x2425)==0 and rb(0x2424)==0) and 0x2425 or nil; print("imm",string.format("%02x %02x %02x %02x",rb(0x2422),rb(0x2423),rb(0x2424),rb(0x2425)))
print("attract")
local function hold(name,on) for t,p in pairs(m.ioport.ports) do local x=p.fields[name]; if x then x:set_value(on and 1 or 0) end end end
local f=0; local names={":workram",":textram",":tileram",":paletteram",":sprites"}; local h=io.open(dir.."/cap.bin","wb")
local log=io.open(dir.."/log.txt","w"); local seed=N*31; math.randomseed(N+7)
local dirs={"Right","Right","Right","Left","Up","Down","Right"}; local cur={1,1}
SUB=emu.add_machine_frame_notifier(function() f=f+1
 local w=m.memory.shares[":workram"]; local wb=function(a) return w:read_u8(a-0xc000) end
 if MODE=="die" then hold("Coin 1",f>=120 and f<126); hold("1 Player Start",f>=200 and f<208) end
 if false then for i,p in ipairs{"P1","P2"} do
  if f%30==i then cur[i]=math.random(#dirs) end
  for _,d in ipairs{"Right","Left","Up","Down"} do hold(p.." "..d,dirs[cur[i]]==d) end
  hold(p.." Button 1",(f+i*3)%10<5); hold(p.." Button 2",(f+i*41)%140<6); end end
 if f>400 and f%30==0 then
  log:write(string.format("%d scene %d x %d y %d\n",f,wb(0xeceb),w:read_u16(0xedcc-0xc000),w:read_u16(0xedd0-0xc000))); log:flush()
  for _,n in ipairs(names) do local s=m.memory.shares[n]; local b={}; for i=0,s.size-1 do b[#b+1]=string.char(s:read_u8(i)) end; h:write(table.concat(b)) end
  if f%600==0 then m.video:snapshot() end end
end)
