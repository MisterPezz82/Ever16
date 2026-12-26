-- how often each decryption state is on, by interrupt level and place in the program
local m=manager.machine; local c=m.devices[':maincpu']; local s=c.spaces['opcodes']; local f=0; local H={}
local fl={}; for t,q in pairs(m.ioport.ports) do for n,x in pairs(q.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
C=emu.add_machine_frame_notifier(function() f=f+1; local c=f%400; set('Coin 1',f>300 and c<6); set('1 Player Start',c>=30 and c<36); set('P1 Button 1',f%12<5); set('P1 Button 2',f%90<5); set('P1 Right',f%60<45); if f>4000 then for k,q in pairs(H) do print(string.format('STATE %s n %d pc %x-%x frames %d-%d',k,q.n,q.lo,q.hi,q.f0,q.f1)) end m:exit() end end)
while true do emu.wait(1/60/40.13); local h=0; for a=0x600,0x680,2 do h=(h*33+s:read_u16(a))&0xffffffff end
 local pc=c.state['CURPC'].value; local k=string.format('%08x I%x',h,(c.state['SR'].value>>8)&7); local q=H[k]; if not q then q={n=0,lo=pc,hi=pc,f0=f}; H[k]=q end; q.n=q.n+1; if pc<q.lo then q.lo=pc end; if pc>q.hi then q.hi=pc end; q.f1=f end
