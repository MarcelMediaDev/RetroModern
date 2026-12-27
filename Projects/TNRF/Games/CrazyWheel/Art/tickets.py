# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/tickets.py
#  Description: Draw the eight Crazy Wheel betting tickets at three times the 720p broadcast size.
# ======================================================================================================================

from math import cos, sin, tau
from pathlib import Path

import numpy as np
from PIL import Image, ImageColor, ImageDraw, ImageFont, ImageFilter


OUT = Path(__file__).resolve().parents[5] / 'Build/CrazyWheelStudioPreview/BetArt'
SIZE = (450, 231)
GOLD = '#fffcca #ffcd39 #b46915 #ffe899 #ffc122 #fff9ac'
SILVER = '#d4efff #818ca4 #e9ffff #5e596d #cad7f4'
INKS = (
    '#d0fff8 #65d9d6 #217d7d #08373d #021318',
    '#fffbd3 #ffdc54 #d28b14 #723505 #220e02',
    '#ffe9ee #ff90ae #cb3463 #801237 #2a0414',
    '#feecff #c298f0 #7a51ab #4b275f #160b37',
    '#aeefff #3299f1 #07599e #072c6b #010f31',
    '#ffccff #ff60cd #c61599 #77015e #340334',
    '#e1ffad #83d636 #348020 #0b4119 #001e12',
    '#ffddba #ff5346 #cb1526 #83051b #38030e',
)


def gradient(size, colours, horizontal=False):
    shades = [ImageColor.getrgb(c) for c in colours.split()]
    n = size[0] if horizontal else size[1]
    t = np.linspace(0, n - 1, len(shades))
    ramp = np.stack([np.interp(np.arange(n), t, c) for c in zip(*shades)], axis=-1)
    bar = Image.fromarray(ramp.astype('uint8')[None, :, :])
    if not horizontal:
        bar = bar.transpose(Image.Transpose.TRANSPOSE)
    return bar.resize(size)


def mask(size=SIZE):
    return Image.new('L', size)


def shape(image, draw, colours, horizontal=False):
    stencil = mask(image.size)
    draw(ImageDraw.Draw(stencil))
    box = stencil.getbbox()
    if box:
        x, y, r, b = box
        image.paste(gradient((r-x, b-y), colours, horizontal), box, stencil.crop(box))


def ellipse(image, bounds, colours, horizontal=False):
    shape(image, lambda d: d.ellipse(bounds, 255), colours, horizontal)


def foil(image, bounds, radius, colours):
    shape(image, lambda d: d.rounded_rectangle(bounds, radius, 255), colours, True)


def shadow(image, stencil, offset=5, blur=4):
    image.paste('#18031f', (0, offset, image.width, image.height+offset),
                stencil.filter(ImageFilter.GaussianBlur(blur)).point(lambda t: int(.78*t)))


def star(d, x, y, r, colour, points=4):
    d.polygon([(x+cos(k*tau/(2*points))*r*(.35 if k%2 else 1),
                y+sin(k*tau/(2*points))*r*(.35 if k%2 else 1))
               for k in range(2*points)], colour)


def engraved(image, word, font, rect, colours, tilt=False):
    # Fit by visible outlines. Georgia has descending old-style numerals.
    face = ImageFont.truetype(font+'.ttf', 220)
    label = mask((220*len(word)+240, 350))
    ImageDraw.Draw(label).text((24, 24), word, 255, font=face)
    label = label.crop(label.getbbox())
    if tilt:
        label = label.transform((label.width+60, label.height), Image.Transform.AFFINE,
                                (1, .20, -56, 0, 1, 0), Image.Resampling.BICUBIC)
        label = label.rotate(6, expand=True, resample=Image.Resampling.BICUBIC)
        label = label.crop(label.getbbox())
    x, y, w, h = rect
    label = label.resize((w,h), Image.Resampling.LANCZOS)
    glyphs = mask()
    glyphs.paste(label, (x,y))
    spread = glyphs.filter(ImageFilter.MaxFilter(7 if tilt else 3))
    shadow(image, spread, 9 if tilt else 4, 3)
    if tilt:
        for z in range(7, -1, -1):
            image.paste('#251126' if z > 4 else '#93320b', (0,z,450,231+z), spread)
        image.paste('#fffcd4', (0,-2,450,229), glyphs)
    image.paste(gradient((w,h), colours), (x,y), label)


def corner(d, ox, oy, sx, sy, colour):
    def line(pts, width):
        d.line([(ox+sx*x,oy+sy*y) for x,y in pts], colour, width, 'curve')
    for axis in (0,1):
        pts = [(0,0),(35,0),(39,3),(36,7),(33,4),(24,6),(11,5),(16,11),(23,14),
               (26,11),(29,16),(26,20),(21,19),(17,13),(10,12),(5,7)]
        line([(y,x) if axis else (x,y) for x,y in pts], 3)
    star(d,ox+sx*19,oy+sy*19,6,colour)


def paper(index):
    pearl, bright, mid, shade, deep = INKS[index].split()
    y,x = np.mgrid[:231,:450]
    r = np.hypot((x-215)/236, (y-80)/150)
    a = np.arctan2(y-106, x-216)
    # Guilloche and fingered sunrays fade behind the title.
    rays = np.cos(19*a+5*r)
    curls = np.cos(.6*y+10*np.sin(x*.064+y*.07))
    light = .42 + .42*np.maximum(0, 1-r) + .07*rays + .025*curls
    light += .24*np.exp(-((x+.91*y-160)/83)**2) - .21*y/231
    light += np.random.default_rng(index).normal(0,.018,y.shape)
    field = np.asarray(gradient((256,1), f'{shade} {mid} {bright}', True))[0]
    image = Image.fromarray(field[np.clip(light*255,0,255).astype(int)]).convert('RGBA')
    d = ImageDraw.Draw(image)
    rim = gradient(SIZE,f'{pearl} {bright} {pearl} {mid} {pearl} {bright}',True)
    stencil = mask()
    edge = ImageDraw.Draw(stencil)
    for i,w in ((1,5),(8,2),(13,3),(20,1)):
        edge.rectangle((i,i,449-i,230-i),outline=255,width=w)
    image.paste(rim,(0,0),stencil)
    for i in (5,16):
        d.rectangle((i,i,449-i,230-i), outline=shade, width=2)
    d.line((1,1,448,1),pearl,2)
    d.line((1,229,448,229),deep,2)
    for i in range(25,430,8):
        for j in (11,219):
            d.line((i,j-3,i-3,j+3),pearl)
    for i,sx in ((25,1),(424,-1)):
        for j,sy in ((25,1),(205,-1)):
            corner(d,i,j+2,sx,sy,shade)
            corner(d,i,j,sx,sy,pearl)
    # Narrow glints across the die-stamped relief.
    across = (x+.86*y-83)
    edge = np.maximum(np.abs((x-225)/225),np.abs((y-115)/115))
    shine = np.exp(-(across/30)**2)+np.exp(-((across-373)/52)**2)
    shine *= .07+.53*np.clip((edge-.80)*5,0,1)
    sheen = Image.fromarray(np.uint8(255*shine))
    image.paste('#fffae8',(0,0),sheen)
    return image


def number(image, index, value):
    pearl, bright, mid, shade, deep = INKS[index].split()
    leaves = mask()
    d = ImageDraw.Draw(leaves)
    for side in (-1,1):
        for n in range(10):
            a = .42+n*.117
            x, y = 225+side*154*cos(a), 42+116*sin(a)
            for sign in (-1,1):
                b = a+sign*.62
                u,v = side*sin(b),-cos(b)
                d.polygon([(x,y),(x+11*u-4*v,y+11*v+4*u),(x+28*u,y+28*v),
                           (x+16*u+4*v,y+16*v-4*u)],105)
            d.line([(x,y),(225+side*154*cos(a+.125),42+116*sin(a+.125))],160,2)
    image.paste(pearl,(0,0),leaves)
    outline = [(0,-68),(19,-60),(56,-52),(70,-46),(74,-35),(69,32),(64,43),
               (54,48),(19,57),(0,66)]
    def shield(d, scale, y=101):
        right = [(225+round(x*scale),y+round(h*scale)) for x,h in outline]
        d.polygon(right+[(450-x,z) for x,z in reversed(right)],255)
    cut = mask()
    shield(ImageDraw.Draw(cut), 1.03)
    shadow(image,cut,6,6)
    shape(image,lambda d:shield(d,1.03),deep)
    shape(image,lambda d:shield(d,1),f'{pearl} #fffdda {bright} {pearl} {bright}',True)
    shape(image,lambda d:shield(d,.94),f'{shade} {deep} {deep} {shade}')
    shape(image,lambda d:shield(d,.89),f'{shade} {deep} {shade}')
    w = 88 if value==10 else 51
    engraved(image,str(value),'georgiab',(225-w//2,59,w,78),'#fffdea #ffffff #fffdf7 #ffe7b6')


def footer(image, label):
    w = 137 if label.startswith('BONUS') else 111
    x = 225-w//2
    foil(image,(x-49,168,499-x,228),30,'#2b0b03')
    foil(image,(x-47,168,497-x,224),28,GOLD)
    foil(image,(x-43,172,493-x,220),24,'#140d17 #43261c #170f1c')
    engraved(image,label,'arialbd',(x-13,181,w+26,30),'#ffffff #fff5ba #ffd883')


def bonus_stub(image,index):
    pearl, bright, mid, shade, deep = INKS[index].split()
    foil(image,(17,17,75,212),3, f'{bright} {pearl} {bright}')
    foil(image,(20,20,70,209),3, f'{deep} {shade} {deep}')
    d = ImageDraw.Draw(image)
    for y in range(24,211,12):
        d.ellipse((79,y,83,y+5),deep)
    for y in (50,178):
        star(d,45,y+2,16,deep,5)
        star(d,45,y,15,'#ffde6d',5)
    ellipse(image,(19,88,72,142),GOLD,True)
    ellipse(image,(23,92,68,137),f'{pearl} {bright} {shade} {deep}')
    star(d,45,114,15,'#fff4bc')


def payday(image):
    for x,y,n in ((289,153,3),(341,154,5),(267,158,2)):
        for k in range(n):
            h = y-k*12
            ellipse(image,(x-37,h-13,x+37,h+13),'#642900')
            foil(image,(x-36,h-10,x+36,h+7),7,'#a25000 #ffd611 #fff195 #ee9002 #743200 #e6ae05')
            ellipse(image,(x-36,h-19,x+36,h+3),'#fffaca #ffd31c #ffa005')
            ellipse(image,(x-29,h-16,x+29,h-1),'#e58e08 #ffe735 #ffc20b')
    d = ImageDraw.Draw(image)
    for x,y in ((317,88),(263,113),(370,145)):
        star(d,x,y,14,'#fffbdc')


def slip(image):
    d = ImageDraw.Draw(image)
    def sheet(points,c):
        shape(image,lambda m:m.polygon(points,255),c)
    a,b,c,e = (278,85),(395,108),(381,172),(265,151)
    d.polygon([(x,y+4) for x,y in (a,b,c,e)],'#49144e')
    sheet([a,b,c,e],'#ff99c1 #fffbf6')
    sheet([e,(330,116),c],'#ffffff #ffd9ee #ff8fb6')
    d.line([e,(330,116),c],'#d45b9d',2)
    sheet([a,(329,144),b],'#a5195a')
    sheet([a,(329,137),b],'#fffdfb #ffa4bf')
    d.line([a,b],'white',3)
    ellipse(image,(317,120,339,143),GOLD,True)
    ellipse(image,(321,124,335,139),'#ff9275 #a5002b')
    star(d,322,123,8,'#fffad8')


def vault(image):
    cx,cy = 318,118
    def disk(r,palette):
        ellipse(image,(cx-r,cy-r,cx+r,cy+r),palette,True)
    disk(63,'#171318')
    disk(60,SILVER)
    disk(53,'#070914')
    disk(50,'#342f42 #828999 #252938')
    d = ImageDraw.Draw(image)
    for i in range(12):
        dx,dy = cos(i*tau/12),sin(i*tau/12)
        x,y = cx+43*dx,cy+43*dy
        d.ellipse((x-3,y-3,x+3,y+3),'#161621')
        d.ellipse((x-2,y-3,x+2,y),'#ffffff')
        if i%2==0:
            d.line((cx+30*dx,cy+30*dy,cx,cy),'#1d1823',13)
            d.line((cx+30*dx,cy+30*dy,cx,cy),'#cbd3de',8)
            ellipse(image,(cx+30*dx-7,cy+30*dy-7,cx+30*dx+7,cy+30*dy+7),SILVER)
    disk(21,'#0e0b25')
    disk(18,SILVER)
    disk(11,'#34334e')
    disk(8,SILVER)
    star(d,277,79,14,'#ffffff')


def rocket(image):
    def sheet(points,c):
        shape(image,lambda m:m.polygon([(.85*(x-408)+335,.85*(y-31)+63) for x,y in points],255),c,True)
    sheet([(336,141),(283,179),(297,151),(253,168),(311,112)],'#ff4700 #fc3 #fff')
    sheet([(326,123),(278,159),(311,119)],'#ffb903 #fff5bf #ffffff')
    sheet([(307,130),(335,148),(365,89),(345,76)],'#5e2639 #141320 #802825')
    sheet([(298,99),(260,113),(302,117),(342,82)],'#8a0006 #ff442f #f40720')
    sheet([(339,116),(346,165),(367,132),(370,91)],'#9c011b #ff4542 #e70c0e')
    sheet([(296,120),(312,91),(332,69),(354,54),(404,35),(389,79),(367,108),
           (348,125),(322,141)],'#514353 #ffeef2 #ffffff #d3d2db #656674')
    sheet([(303,116),(321,89),(355,57),(386,47),(335,95)],'#ccc5df #ffffff #fff0ef')
    sheet([(353,55),(378,41),(408,31),(390,78)],'#ffe7de #ff553b #eb0015 #890101')
    sheet([(294,123),(285,142),(321,121),(337,108)],'#9b0f19 #ed1521 #ff9699')
    ellipse(image,(264,98,296,130),'#5c5170 #fcfdff #b1aec2')
    ellipse(image,(267,101,293,127),'#100e14 #124572 #072746')
    ellipse(image,(270,105,282,116),'#ffffff #b0dbff #4274a2')
    star(ImageDraw.Draw(image),270,105,13,'#fff6ed')


def ticket(index):
    image = paper(index)
    if index < 4:
        value = (1,2,5,10)[index]
        number(image,index,value)
        footer(image, f'PAYS {value}X')
    else:
        bonus_stub(image,index)
        (payday,slip,vault,rocket)[index-4](image)
        blocks = (
            [('PAYDAY',104,42,202,68)],
            [('PINK',106,39,148,57),('SLIP',106,94,145,59)],
            [('THE',112,39,105,54),('VAULT',98,89,158,62)],
            [('BLAST',95,38,176,59),('OFF',106,91,118,60)],
        )
        for word,*rect in blocks[index-4]:
            engraved(image,word,'ariblk',rect,'#fffedc #fff580 #ffce22 #ffef88 #f18d1b',True)
        footer(image,'BONUS GAME')
    return image



def badge(index):
    # History appears at only 30 px. Give the foil and numbers heavier outlines.
    image = Image.new('RGBA', SIZE)
    pearl, bright, mid, shade, deep = INKS[index].split()

    def frame(d, radius):
        if index < 4:
            right = [(0,-.92),(.23,-.83),(.78,-.76),(.99,-.58),(.92,.46),
                     (.82,.62),(.58,.71),(.25,.76),(0,.92)]
            points = right+[(-x,y) for x,y in reversed(right)]
            d.polygon([(115+x*radius,115+y*radius) for x,y in points],255)
        else:
            d.ellipse((115-radius,115-radius,115+radius,115+radius),255)

    for radius,colour in ((114,'#160825'),(110,'#fff9c0 #fbeb90 #cea147 #ffe582 #fcecb2'),
                          (100,deep),(96,f'{bright} {mid} {shade} {deep}')):
        shape(image,lambda d:frame(d,radius),colour)
    if index < 4:
        width = 112 if index == 3 else 64
        engraved(image,str((1,2,5,10)[index]),'ariblk',(115-width//2,65,width,98),
                 '#ffffff #fff9ec #ffeba0')
    else:
        art = Image.new('RGBA', SIZE)
        (payday,slip,vault,rocket)[index-4](art)
        w,h = ((153,111),(152,103),(164,164),(147,135))[index-4]
        art = art.crop(art.getbbox()).resize((w,h),Image.Resampling.LANCZOS)
        image.alpha_composite(art,(115-w//2,115-h//2))
    return image.crop((0,0,231,231)).resize((112,112),Image.Resampling.LANCZOS)


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for index in range(8):
        for name,draw in (('ticket',ticket),('mark',badge)):
            png = OUT / f'{name}{index+1}.png'
            tmp = png.with_suffix('.png.tmp')
            draw(index).save(tmp,format='PNG')
            tmp.replace(png)

