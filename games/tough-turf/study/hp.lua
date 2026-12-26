-- rec.lua, noting when a word of an enemy's record changes while he is hit
dofile('study/rec.lua'); local s=manager.machine.devices[':maincpu'].spaces['program']; local o=io.open(os.getenv('OUT')..'/hp.txt','w'); local w={}
EXTRA[1]=function(f) if f>1300 then for i=0,1 do for k=0x3c,0xfe,2 do local a=0x201200+i*256+k; local v=s:read_u16(a); if w[a] and w[a]~=v then o:write(string.format('%d %d +%x %04x>%04x\n',f,i,k,w[a],v)) end; w[a]=v end end end; o:flush() end
