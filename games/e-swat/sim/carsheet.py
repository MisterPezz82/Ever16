"""carsheet.py TAG frames...: the lower half of the picture at the start of each stage with the car, the arcade's drawing beside ours"""
import sys; sys.path[:0]=['tools','sim']
from PIL import Image
from compare import model
tag,F=sys.argv[1],[int(x) for x in sys.argv[2:]]; A=(0,1,2,6,7,8,9,11,12); S=Image.new('RGB',(648*len(F),118*len(A)))
for k,a in enumerate(A):
    for i,f in enumerate(F):
        p=f'build/play/{tag}{a}/d{f:05d}'
        try: S.paste(Image.fromarray(model(p+'.bin')[0][110:]),(648*i,118*k)); S.paste(Image.open(p+'.png').convert('RGB').resize((320,224),0).crop((0,110,320,224)),(648*i+322,118*k))
        except Exception as e: print(a,f,e)
S.save('build/sheet_car.png')
