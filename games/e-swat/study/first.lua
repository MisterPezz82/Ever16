local m=manager.machine; local c=m.devices[':maincpu']; local l={}; local last
for i=1,400 do local pc=c.state['CURPC'].value; if pc~=last then l[#l+1]=string.format('%x',pc) last=pc end emu.wait(1e-6) end
print('PCS '..table.concat(l,' ')..' SP '..string.format('%x',c.state['SP'].value)); m:exit()
