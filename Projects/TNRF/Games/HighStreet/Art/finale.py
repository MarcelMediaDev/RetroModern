# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/finale.py
#  Description: Bake the separate metal, light and type layers for the match ending.
# ======================================================================================================================

from io import BytesIO
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np
import random

def bake(out,save,guid):
    def emit(name,image):
        stream=BytesIO()
        image.save(stream,'PNG')
        path=out/('Final'+name+'.png')
        save(path,stream.getvalue())
        save(path.with_suffix('.png.meta'),dict(format='rm.meta',version=1,data=dict(
            id=guid('Match/'+path.name),importer='texture',importerVersion=1,settings=dict(srgb=False),subAssets={})))

    for win in [True,False]:
        key='Win' if win else 'Loss'
        edge,hot,deep,mid,lit,dark=('ffebad','fffce8','573116','c28a40','56faff','064577') if win else (
            'ff9571','ffeab9','451020','a13228','ff482b','770e23')
        def start(w,h):
            canvas=Image.new('RGBA',(w*2,h*2))
            return canvas,ImageDraw.Draw(canvas)
        def shape(c,*p):
            d.polygon([(2*x,2*y) for x,y in p],fill='#'+c)
        def gem(x,y,r,h):
            a,b,c,e=(x,y-h),(x+r,y),(x,y+h),(x-r,y)
            shape(deep,a,b,c,e)
            shape(edge,a,b,(x,y+h-4),e)
            shape(dark,(x,y-h+6),(x+r-4,y),(x,y+h-7),(x-r+4,y))
            shape(lit,(x,y-h+6),(x+r-4,y),(x,y+3),(x-r+4,y))
            shape(hot,(x,y-h+5),(x,y),(x-r+4,y))
        im,d=start(336,340)
        for i in reversed(range(5)):
            x,y=8+i*34,8+i*63
            a=(x,y)
            b=(x+86,y+53-i*5)
            c=(324,96+i*22)
            f=(304,170+i*26)
            e=(x+49,y+84-i*7)
            shape('080f19',a,b,c,f,e)
            shape(deep,a,b,c,(303,163+i*26),e)
            shape(mid,a,b,c,(287,133+i*26),(x+47,y+69-i*6))
            shape(edge,a,b,c,(x+78,y+58-i*5))
            shape(hot,a,(x+78,y+58-i*5),(x+40,y+39))
            shape(dark,(x+27,y+35),(x+80,y+66-i*5),(309,115+i*24),(302,149+i*24),(x+59,y+72-i*6))
            shape(lit,(x+27,y+35),(x+80,y+66-i*5),(309,115+i*24),(x+83,y+71-i*5))
            shape('071526',(x+56,y+61),(x+96,y+78-i*5),(302,149+i*24))
        if not win: im=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        emit(key+'Left',im)
        emit(key+'Right',im.transpose(Image.Transpose.FLIP_LEFT_RIGHT))

        im,d=start(800,360)
        for j,col in [(0,'080a13'),(4,mid),(8,edge),(11,deep),(16,'081522'),(24,dark),(26,'091322')]:
            shape(col,(j,180),(80+j,101+j),(296,91+j),(400,12+j),(504,91+j),(720-j,101+j),
                  (800-j,180),(720-j,259-j),(504,269-j),(400,348-j),(296,269-j),(80+j,259-j))
        for x in (0,800):
            def side(c,*pts): shape(c,*[(abs(x-a),b) for a,b in pts])
            side(mid,(5,180),(80,105),(308,95),(400,20),(322,109),(82,114))
            side(hot,(6,180),(80,105),(307,95),(81,108))
            side(edge,(6,180),(82,247),(318,254),(400,335),(300,263),(80,254))
            side(deep,(82,247),(318,254),(400,335),(322,259))
            side(mid,(110,239),(334,243),(400,299),(334,247))
            side(lit,(35,180),(91,125),(327,116),(92,129))
            side(edge,(99,65),(299,85),(248,87))
            side(mid,(185,286),(277,270),(291,279))
            side(dark,(290,93),(333,44),(302,88))
            gem(abs(x-43),180,19,27)
        gem(400,68,36,62)
        gem(400,289,25,47)
        emit(key+'Seal',im)

        im,d=start(680,146)
        word='VICTORY' if win else 'DEFEAT'
        font=ImageFont.truetype(str(out/'PTSerif-Bold.ttf'),220)
        mask=Image.new('L',im.size)
        pen=ImageDraw.Draw(mask)
        x=0
        for ch in word:
            pen.text((x,232),ch,font=font,anchor='ls',fill=255)
            x+=font.getlength(ch)+14
        mask=mask.crop(mask.getbbox()).resize((1210 if win else 1110,182),Image.Resampling.LANCZOS)
        alpha=Image.new('L',im.size)
        alpha.paste(mask,((im.width-mask.width)//2,50))
        for offset,col in [(13,'01030a'),(8,deep),(4,mid),(-3,hot),(0,deep)]:
            im.paste('#'+col,(0,offset,im.width,im.height+offset),alpha.filter(ImageFilter.MaxFilter(5)))
        lines=Image.new('RGBA',im.size)
        stops=[(44,hot),(105,edge),(135,mid),(139,edge),(208,mid),(232,hot)]
        for y in range(im.height):
            rgb=tuple(int(np.interp(y,[k for k,_ in stops],[int(c[i:i+2],16) for _,c in stops])) for i in (0,2,4))
            ImageDraw.Draw(lines).line((0,y,im.width,y),rgb)
        im.paste(lines,(0,0),alpha)
        emit(key+'Type',im)

        y,x=np.mgrid[-1:1:360j,-1:1:720j]
        a=np.arctan2(y,x)
        r=np.hypot(y,x)
        glow=np.clip((1-r)**2*(1+.23*np.sin(27*a)+.13*np.sin(55*a)),0,1)*(r<1)
        for suffix,opacity in [('Aura',glow*2.7),('Flash',np.exp(-abs(y)*28-x*x*6)+np.exp(-abs(x)*58-y*y*9))]:
            im=Image.new('RGBA',(720,360),'#'+lit)
            im.putalpha(Image.fromarray(np.uint8(255*np.clip(opacity,0,1))))
            if suffix=='Flash':
                ImageDraw.Draw(im).polygon([(146,180),(360,178),(574,180),(360,182)],fill='#'+hot)
            emit(key+suffix,im)
        im,d=start(1080,520)
        rng=random.Random(27)
        for _ in range(125):
            x,y=rng.randint(22,1058),rng.randint(20,500)
            size=rng.choice([1,1,1,2,3])
            dx=(x-540)*size*.008
            dy=(y-260)*size*.02
            shape(rng.choice([lit,edge,mid]),(x-dx,y-dy),(x+size,y),(x+dx,y+dy),(x-size,y))
        emit(key+'Dust',im)
