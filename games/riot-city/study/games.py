import subprocess,xml.etree.ElementTree as E,sys
x=subprocess.run(['wsl','-e','bash','-c','mame -listxml $(mame -listsource | grep -E "sega/(segas16[ab]|system16|segas18)" | cut -d" " -f1)'],capture_output=True).stdout
r=E.fromstring(x)
for src in('sega/segas16a.cpp','sega/segas16b.cpp','sega/segas18.cpp'):
    print('=====',src)
    for m in r.findall('machine'):
        if m.get('sourcefile')!=src or m.get('cloneof') or m.get('isdevice')=='yes': continue
        g={}
        for q in m.findall('rom'): g[q.get('region')]=g.get(q.get('region'),0)+int(q.get('size'))//1024
        ch=[c.get('name')+('@%.1f'%(int(c.get('clock') or 0)/1e6)) for c in m.findall('chip')]
        i=m.find('input'); d=m.find('driver'); c=[(k.get('type'),k.get('buttons')) for k in i.findall('control')][:2]
        print(m.get('name'),'|',m.findtext('description'),m.findtext('year'),m.findtext('manufacturer'),'|',d.get('status'),'|',{k:v for k,v in g.items() if k not in('proms','plds')},'|',ch,'| pl',i.get('players'),c,[x.get('rotate') for x in m.findall('display')])
        cl=[(k.get('name'),k.findtext('description')) for k in r.findall('machine') if k.get('cloneof')==m.get('name')]; print('     clones',[ (a,b) for a,b in cl][:9])
