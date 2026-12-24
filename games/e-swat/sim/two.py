import glob,sys
for r in sys.argv[1:]:
    o=[]
    for f in sorted(glob.glob(f'build/play/{r}/d*.bin')):
        w=open(f,'rb').read()[73732:]; g=lambda a:int.from_bytes(w[a:a+2],'big')
        o.append((int(f[-9:-4]),hex(w[0xc467]),hex(w[0xc468]),'lives',g(0xc80e),g(0xc84e),'energy',g(0xc810),g(0xc850),'cam',g(0xcd0c),'free',g(0xc700)//2))
    print(r,*o[::max(1,len(o)//6)],sep='\n  ')
