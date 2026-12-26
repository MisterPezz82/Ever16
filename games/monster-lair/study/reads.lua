-- every word of the program read as data in a whole run, and every word fetched as code: build/out/reads.bin, one byte a word, 1 data, 2 code
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local q=cpu.spaces['opcodes']; local R={}; local C={}; local f=0
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
math.randomseed(tonumber(os.getenv('SEED') or '1'))
local T1,T2; local function hook() if T1 then T1:remove() end T1=s:install_read_tap(0,0x3ffff,'d',function(o) R[o]=true end); if q then if T2 then T2:remove() end T2=q:install_read_tap(0,0x3ffff,'o',function(o) C[o]=true end) end end
hook()
N=emu.add_machine_frame_notifier(function() f=f+1; if f<30 or f%50==0 then hook() end; local c=f%400; set('Coin 1',f>1500 and c<6); set('Coin 2',f>1500 and c>=10 and c<16); set('1 Player Start',c>=30 and c<36); set('2 Players Start',c>=50 and c<56)
 for p=1,2 do set('P'..p..' Button 1',f%(8+p)<4); set('P'..p..' Button 2',f%(50+7*p)<20) if f%30==0 then set('P'..p..' Right',math.random()<0.6); set('P'..p..' Left',math.random()<0.1); set('P'..p..' Up',math.random()<0.3); set('P'..p..' Down',math.random()<0.3) end end
 if f>=tonumber(os.getenv('FRAMES') or '6000') then local h=io.open('build/out/reads.bin','wb'); for a=0,0x3fffe,2 do h:write(string.char((R[a] and 1 or 0)|(C[a] and 2 or 0))) end h:close(); m:exit() end end)
