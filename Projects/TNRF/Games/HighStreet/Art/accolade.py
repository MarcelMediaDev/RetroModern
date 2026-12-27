# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/accolade.py
#  Description: Bake the transparent brass and enamel kill crest for the match portrait rail.
# ======================================================================================================================

from pathlib import Path
from PIL import Image, ImageDraw
from math import exp
import runpy

root=Path(__file__).resolve().parent
pack=runpy.run_path(str(root/'packed.py'))
save,guid=pack['save'],pack['guid']
out=root.parent/'Assets/Match'

def texture(name,img):
    import io
    data=io.BytesIO()
    img.resize((img.width//2,img.height//2),Image.Resampling.LANCZOS).save(data,format='PNG')
    path=out/(name+'.png')
    if not path.with_suffix('.png.meta').exists():
        save(path.with_suffix('.png.meta'),dict(format='rm.meta',version=1,data=dict(
            id=guid('Match/'+path.name),importer='texture',importerVersion=1,settings=dict(srgb=False),subAssets={})))
    save(path,data.getvalue())

def bake():
    # Transparent border and shadow. Both portraits are separate live images.
    art=Image.new('RGBA',(480*4,100*4))
    d=ImageDraw.Draw(art)
    def p(coords,c):
        d.polygon([4*v for v in coords],c)
    def disc(x,y,r,c):
        d.ellipse([(x-r)*4,(y-r)*4,(x+r)*4,(y+r)*4],c)
    for i in range(400):
        f=exp(-((i/4-45)/19)**2)
        d.line((230,i,1690,i),(7,9,14,int(112*f)))
    for x in (58,422):
        p([x-13,65,x+13,65,x+11,79,x,86,x-11,79],'#271810')
        p([x-11,65,x+11,65,x+9,78,x,84,x-9,78],'#a46d33')
        p([x-8,68,x+8,68,x+7,77,x,81,x-7,77],'#4e311b')
        disc(x,76,2,'#ffe2a1')
        if x==58:
            for s in (-1,1):
                for i in range(3):
                    a=x+s*(35-2*i)
                    b=26+i*7
                    p([x+s*20,b+6,a,b,a-s*2,b+9,x+s*20,b+18],'#69431e')
                    p([x+s*21,b+7,a,b,a-s*3,b+6,x+s*20,b+14],'#dba354')
                    p([x+s*21,b+7,a,b,a-s*2,b+3],'#ffeab0')
        for r,c in [(29,'#211413'),(28,'#ac6a27'),(27,'#f7cd78'),(25,'#7b4315'),(24,'#28170e'),(23,(0,0,0,0))]:
            disc(x,44,r,c)
        d.arc(((x-27)*4,68,(x+27)*4,284),193,311,'#fff4ba',5)
    for i in range(-548,549):
        f=1-(i/549)**2
        for j in range(-28,29):
            a=f*f*(.65*exp(-(j/12)**2)+.65*exp(-(j/4)**2))
            if a>.01:
                art.putpixel((960+i,286+j),(int(38+105*exp(-(j/3)**2)),175,255,min(255,int(255*a))))
    texture('Enemy',art)

    # The same monochrome relief is lit by the team tint in Board.lua.
    def seal(name,shapes):
        icon=Image.new('RGBA',(256,256))
        draw=ImageDraw.Draw(icon)
        for i in range(128,0,-1):
            v=int(28+47*(1-i/128))
            draw.ellipse((128-i,128-i,128+i,128+i),(v,v,v))
        for dy,c in [(3,'#171717'),(-1,'#ffffff'),(0,'#dedede')]:
            for shape in shapes:
                draw.polygon([v*4+(dy*4 if i%2 else 0) for i,v in enumerate(shape)],c)
        texture(name,icon)
    seal('Sir',[[12,15,23,20,23,14,30,16,32,7,35,16,42,14,42,20,52,15,49,26,32,33,15,26],
                [21,32,32,37,43,32,40,46,24,46],[21,49,43,49,46,54,18,54]])
    seal('Inhibitor',[[32,6,45,26,32,44,19,26],[11,28,20,37,25,49,39,49,44,37,53,28,46,54,18,54]])
    seal('Core',[[32,5,41,24,32,41,23,24],[8,19,19,26,26,45,38,45,45,26,56,19,47,49,32,56,17,49]])
    seal('Wave',[[12,y,32,y+10,52,y,50,y+9,32,y+18,14,y+9] for y in (13,31)])
    seal('dragon',[[6,14,24,20,32,34,40,20,58,14,51,32,46,26,40,42,32,54,24,42,18,26,13,32],[28,12,36,12,32,24]])
    seal('herald',[[9,15,26,23,32,13,38,23,55,15,49,37,32,51,15,37,21,32,32,41,43,32,32,26,15,37]])
    seal('baron',[[9,14,24,29,32,6,40,29,55,14,48,41,16,41],[19,45,45,45,32,54]])
    fonts=root.parents[2]/'Interfaces/Fonts'
    name='PTSerif-Bold.ttf'
    save(out/name,(fonts/name).read_bytes())
    save(out/(name+'.meta'),dict(format='rm.meta',version=1,data=dict(
        id=guid('Match/'+name),importer='font',importerVersion=1,settings={},subAssets={})))
    save(root/'PTSerif-OFL.txt',(fonts/'PTSerif-OFL.txt').read_bytes())

if __name__=='__main__':
    bake()
