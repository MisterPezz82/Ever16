"""strip.py out.png run rec from to step [cols]: consecutive pictures of the console (build/play/run) under those of MAME (the recording) they show"""
import sys,re; sys.path[:0]=['tools','study']; from cmpsheet import *
out,run,rec,a,b,s=sys.argv[1:7]; a,b,s=int(a),int(b),int(s); W=int(sys.argv[7]) if len(sys.argv)>7 else 6
fr={int(l.split()[0]):int(re.search(r'rec (\d+)',l)[1]) for l in open(f'build/play/{run}/frames.txt')}
F=list(range(a,b,s)); r=Rec(rec); O=Image.new('RGB',(W*324,(len(F)+W-1)//W*460),(90,90,90))
for i,f in enumerate(F):
    r.to(max(1,fr[f]-1)); O.paste(Image.fromarray(picture(r.get())),(i%W*324,i//W*460)); O.paste(Image.fromarray(snap(f'build/play/{run}/s{f:05d}.png')),(i%W*324,i//W*460+226))
O.save(out)
