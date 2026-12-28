# SPDX-License-Identifier: GPL-3.0-or-later
"""Puts the converter into one HTML file that needs nothing else: python bundle.py OUTPUT.html"""
import re,sys,json,base64,zlib
from pathlib import Path
here=Path(__file__).resolve().parent; b64=lambda b:base64.b64encode(b).decode(); out=[]
for n in('zip','common','fd1094','riotcity','eswat','alien','batch','sets','scaling','history','card','index'):       # each file becomes a function of its own, so that names cannot clash
    s=(here/'src'/(n+'.js')).read_text(encoding='utf-8'); names=re.findall(r'^export (?:async )?(?:const|function|class) (\w+)',s,re.M); again=re.findall(r'^export (\{[^}]+\}) from .\./(\w+)\.js.;\n',s,re.M)
    more=re.search(r'^export const W=.*$',s,re.M)
    if more: names+=re.findall(r', (\w+)=\(',more[0])
    s=re.sub(r"^export \{[^}]+\} from .*\n",'',s,flags=re.M)
    s=re.sub(r"import \* as (\w+) from '\./(\w+)\.js';",r'const \1=M_\2;',s); s=re.sub(r"import (\{[^}]+\}) from '\./(\w+)\.js';",r'const \1=M_\2;',s); s=re.sub(r'^export ','',s,flags=re.M)
    assert 'import ' not in re.sub(r'//.*','',s)
    out.append('const M_%s=(()=>{\n%s\nreturn{%s};})();'%(n,s.strip(),','.join(names+['%s:M_%s.%s'%(x.strip(),m,x.strip()) for g,m in again for x in g.strip('{}').split(',')])))
def deflate(b): c=zlib.compressobj(9,zlib.DEFLATED,-15); return c.compress(b)+c.flush()
data={g:dict(json=json.loads((here/'data'/(g+'.json')).read_text()),bin=b64(deflate((here/'data'/(g+'.bin')).read_bytes()))) for g in('riot-city','e-swat','alien-syndrome','shinobi','monster-lair','tough-turf','golden-axe','altered-beast','bay-route','dynamite-dux')}
p=(here/'page.html').read_text(encoding='utf-8')
note='Ever16 converter. GPL-3.0-or-later. Source and full licence: https://github.com/MisterPezz82/Ever16\n\nThe FD1094 part is translated from MAME, under these terms (BSD-3-Clause):\nCopyright Nicola Salmoria, Andreas Naive, Charles MacDonald\n\n'+(here.parent/'licences/BSD-3-Clause.txt').read_text(encoding='utf-8').strip(); assert '--' not in note
for k,v in(('@NOTICE@',note),('@LOGO@','data:image/png;base64,'+b64((here.parent/'docs/logo.png').read_bytes())),('@CODE@','\n'.join(out)),('@DATA@',json.dumps(data,separators=(',',':')))): p=p.replace(k,v)
assert '</script' not in p[p.index('<script>'):p.rindex('</script>')]
Path(sys.argv[1]).write_text(p,encoding='utf-8',newline='\n'); print(sys.argv[1],len(p)//1024,'KB')
