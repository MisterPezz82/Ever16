import sys
f=[l.split() for l in open(sys.argv[1]+'/frames.txt')]; step=int(sys.argv[2])
for a in range(0,len(f)-step+1,step):
    x,y=f[a],f[a+step-1]; g=lambda r,k:int(r[r.index(k)+1])
    print('%d scene %s on time %d%% defer %d big %d alloc %d'%(a,y[2],100*(g(y,'frames')-g(x,'frames'))/(step-1),g(y,'defer')-g(x,'defer'),g(y,'big')-g(x,'big'),g(y,'alloc')-g(x,'alloc')))
