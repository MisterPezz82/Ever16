-- the test version's arcade program (build/jump_timed.bin) in MAME, on wb32d's board, with the console's side of it (jumping() in host/game.c) done here. JUMP 0-13, PART 0-2, SAFE
local m=manager.machine; local cpu=m.devices[':maincpu']; local s=cpu.spaces['program']; local f=0; local J,P,SAFE=tonumber(os.getenv('JUMP')),tonumber(os.getenv('PART')),tonumber(os.getenv('SAFE') or '1')
local r=m.memory.regions[':maincpu']; local h=io.open('build/jump_timed.bin','rb'); h:seek('set',0x300000); local d=h:read(0x40000); h:close(); for a=0,#d-2,2 do r:write_u16(a,(string.unpack('>I2',d,a+1))) end
for a,v in pairs{[0x512]=1,[0x518]=0,[0x51e]=1,[0x524]=2,[0x52a]=1,[0x530]=4} do r:write_u16(a,v) end
local fl={}; for t,p in pairs(m.ioport.ports) do for n,x in pairs(p.fields) do fl[n]=x end end
local function set(n,v) if fl[n] then fl[n]:set_value(v and 1 or 0) end end
local v=0xff; local sw={[0]=0xbd,0,0xff,SAFE}
-- the board's mapper takes taps away when the program sets it, so it is put back in the first pictures
local function tap() T=s:install_read_tap(0xc42000,0xc42007,'sw',function(a,x,k) sw[2]=v; return 0xff00|sw[(a&7)>>1] end) end
fl['Test Mode'].user_value=0; fl['Coin A'].user_value=0; fl['Coin B'].user_value=0
local b=function(a) return s:read_u8(0xff0000+a) end; local t,t2,t3,done,auto=0,0,0,0,false; local last=''; local deaths={0,0}; local lv={0,0}
math.randomseed(3)
N=emu.add_machine_frame_notifier(function() f=f+1; if f<30 then tap() end; v=0xff; auto=false; local g,al,rd,pt=b(0xc90f),b(0xc03e),b(0xc912),b(0xc910); local shows=b(0xc006)&0x20~=0
 local playing=g&1~=0 and s:read_u16(0x410000+(27*64+24+16)*2)&0x1ff==0x92 and rd<14 and al&12~=0
 if g&1==0 then t,t3,done=0,0,0; v=0x40
 elseif done==0 then if g&0x40~=0 then v=0x10|J; t=t+1; auto=t>120 and t&8~=0 else done=1; t=0 end
 elseif done==1 then if P==0 then done=9 elseif pt&0x80~=0 then done=2 elseif t>=90 then v=0x20 elseif playing then t=t+1 end
 elseif done==2 then if P<2 then done=9 elseif pt&0x80~=0 and shows then t3=t3+1; if t3==200 then v=0x21; done=9 end end end
 set('1 Player Start',f>200 and f%200<6); set('2 Players Start',f>200 and f%200>=60 and f%200<66)
 for p=1,2 do set('P'..p..' Button 1',(f%(8+p)<4 and done==9) or (p==1 and auto)); set('P'..p..' Button 2',f%(50+7*p)<20 and done==9) if f%30==0 then set('P'..p..' Right',math.random()<0.5); set('P'..p..' Left',math.random()<0.2); set('P'..p..' Up',math.random()<0.35); set('P'..p..' Down',math.random()<0.35) end end
 for p=1,2 do local l=done==9 and b(p==1 and 0xe501 or 0xe541)&0x80 or 0; if l<lv[p] then deaths[p]=deaths[p]+1 end; lv[p]=l end
 local l=string.format('round %d part %02x game %02x alive %02x',rd+1,pt&0xc0,g,al&12); if l~=last and f>330 then print(f,l); last=l end
 if f%1000==0 then for _,x in pairs(m.screens) do x:snapshot(string.format('j%d_%d_%05d.png',J,P,f)) break end end
 if f>=tonumber(os.getenv('FRAMES') or '4000') then print('deaths and ends of parts',deaths[1],deaths[2]); m:exit() end end)
