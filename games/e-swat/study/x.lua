local m=manager.machine; local O='build'
for t,s in pairs(m.memory.shares) do print('SHARE',t,s.size) end
for t,r in pairs(m.memory.regions) do print('REGION',t,r.size); local b={}; for i=0,r.size-1 do b[#b+1]=string.char(r:read_u8(i)) end; local h=io.open(O..'/rgn_'..t:sub(2):gsub('[:/]','_')..'.bin','wb'); h:write(table.concat(b)); h:close() end
for t,d in pairs(m.devices) do print('DEV',t,d.name) end
for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do print('PORT',t,n,x.mask,x.defvalue); if x.settings then for k,v in pairs(x.settings) do print('   ',k,v) end end end end
for k,v in pairs(m.devices[':maincpu'].spaces) do print('SPACE',k) end
m:exit()
