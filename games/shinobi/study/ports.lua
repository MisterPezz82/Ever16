for t,p in pairs(manager.machine.ioport.ports) do for n,x in pairs(p.fields) do print(t,string.format('%02x',x.mask),n) end end manager.machine:exit()
