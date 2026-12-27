# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/vault_plates.py
#  Description: Mint enamel symbols, payout numerals and theatrical glass for the in-world Vault cabinet.
# ======================================================================================================================

"""Rebuild only The Vault's original artwork. The sprite slots are shared with Boards.lua."""

import argparse
from math import cos, pi, sin, tau

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from payday_plates import GAME, coordinates, image, ramp, stamp


PRIZES = (2, 5, 8, 10, 15, 20, 25, 30, 40, 50, 75, 100, 150, 200)
GOLD = ('#84330c', '#ec871b', '#fffda5', '#ffffdd')
JADE = ('#044632', '#06ab61', '#69ff57', '#efffaa')
RUBY = ('#740530', '#e30632', '#ff5361', '#ffe7b3')
LILAC = ('#4c148f', '#8d2ced', '#ed78ff', '#fff2ff')
AZURE = ('#081a83', '#007aee', '#31eefe', '#effffb')
ROSE = ('#7e0344', '#ec1475', '#ff7ab7', '#fff3ee')
S = 3


def rgb(colour):
    return tuple(bytes.fromhex(colour[1:]))


def enlarge(values):
    return tuple(round(x*S) for x in values)


def caster(mask, hue, widen=0):
    if widen:
        mask = mask.filter(ImageFilter.MaxFilter(1+2*widen))
    cast = Image.new('RGBA', mask.size, hue)
    cast.putalpha(mask)
    return cast


def emboss(canvas, mask, colours, rim=2, depth=3):
    """A bevel with warm reflected light, a burnished raised edge and a dark recess."""
    l, t, r, b = mask.getbbox()
    x, y = coordinates(*mask.size)
    v = (y+mask.height/2-t+.14*(x+mask.width/2-.5*(r+l)))/(b-t)
    low, mid, high, white = map(rgb, colours)
    metal = image(ramp(v, [(-.15, mid), (.03, white), (.23, high), (.47, mid), (.59, low),
                           (.87, mid), (1.06, high)]))
    metal.putalpha(mask)
    edge = caster(mask, '#271226', rim*S)
    canvas.alpha_composite(edge, (0,depth*S))
    canvas.alpha_composite(caster(mask, '#9f5713', rim*S))
    canvas.alpha_composite(caster(mask, '#fff3a6', max(0,rim*S-2)), (0,-S))
    canvas.alpha_composite(metal)


def glitter(draw, x, y, r, colour='#fffde7'):
    draw.polygon(enlarge((x-r, y, x-.18*r, y-.22*r, x, y-1.28*r, x+.18*r, y-.22*r,
                          x+r, y, x+.18*r, y+.19*r, x, y+1.28*r, x-.18*r, y+.19*r)), fill=colour)


def symbol(index):
    tile = Image.new('RGBA', enlarge((140,126)))
    shape = Image.new('L', tile.size)
    mask = ImageDraw.Draw(shape)
    d = ImageDraw.Draw(tile)
    hue = (RUBY, GOLD, AZURE, JADE, LILAC, GOLD, ROSE, AZURE, ROSE)[index]
    if index == 0:  # Ruby heart
        ring = (70,29, 83,18, 102,18, 117,32, 119,51, 110,68, 70,105, 30,68, 21,51, 23,32, 38,18, 57,18)
        mask.polygon(enlarge(ring), fill=255)
        emboss(tile, shape, hue)
        d.polygon(enlarge((27,48, 40,24, 55,24, 70,35, 85,24, 101,24, 112,48, 70,91)), fill='#ff3652')
        d.polygon(enlarge((27,48, 49,46, 70,91)), fill='#ff91a0')
        d.polygon(enlarge((112,48, 91,46, 70,91)), fill='#b90431')
        d.polygon(enlarge((49,46, 70,35, 91,46, 70,91)), fill='#dc0033')
        glitter(d,43,31,13)
    elif index == 1:  # Imperial crown
        mask.polygon(enlarge((21,36, 49,56, 70,19, 91,56, 119,36, 105,97, 35,97)), fill=255)
        for x,y in ((22,36),(118,36),(70,19)):
            mask.ellipse(enlarge((x-7,y-7,x+7,y+7)), fill=255)
        emboss(tile,shape,hue,2)
        d.rounded_rectangle(enlarge((32,80,108,98)),radius=5*S, fill='#fff794', outline='#a8510d', width=2*S)
        d.rounded_rectangle(enlarge((37,85,103,93)),radius=3*S, fill='#e9910e')
        for x in (45,70,95):
            d.ellipse(enlarge((x-4,85,x+4,93)), fill='#ee2b50')
        d.polygon(enlarge((70,39,84,59,70,78,56,59)), fill='#fffbc0')
        d.polygon(enlarge((70,44,80,59,70,72,60,59)), fill='#f10a3d')
        glitter(d,69,15,11)
    elif index == 2:  # Cut sapphire
        mask.polygon(enlarge((17,48,38,22,102,22,123,48,70,102)), fill=255)
        emboss(tile,shape,hue,2)
        for poly,colour in [((17,48,44,48,70,102),'#01aaff'), ((123,48,96,48,70,102),'#0054df'),
                            ((44,48,96,48,70,102),'#48f2fa'), ((38,22,70,22,44,48),'#9affff'),
                            ((70,22,102,22,96,48),'#35bfff'), ((44,48,70,22,96,48),'#eefffe')]:
            d.polygon(enlarge(poly),fill=colour)
        glitter(d,38,27,14)
    elif index == 3:  # Four-leaf charm
        for x,y in ((49,39),(91,39),(49,76),(91,76)):
            mask.ellipse(enlarge((x-23,y-22,x+23,y+22)),fill=255)
        mask.line(enlarge((70,56,69,82,67,96,58,107)),fill=255,width=9*S)
        emboss(tile,shape,hue)
        for x,y in ((49,39),(91,39),(49,76),(91,76)):
            d.ellipse(enlarge((x-17,y-16,x+17,y+16)),fill='#29de65')
            d.ellipse(enlarge((x-11,y-13,x+7,y-5)),fill='#bcff76')
            d.line(enlarge((70,57,x,y)),fill='#087445',width=3*S)
        d.ellipse(enlarge((61,48,79,66)),fill='#ffdf55')
        glitter(d,43,27,11)
    elif index == 4:  # Sterling purse
        mask.ellipse(enlarge((29,36,111,102)),fill=255)
        mask.polygon(enlarge((49,16,63,22,71,14,80,22,94,16,86,40,54,40)),fill=255)
        mask.rounded_rectangle(enlarge((26,82,114,100)),9*S,fill=255)
        emboss(tile,shape,hue)
        d.rounded_rectangle(enlarge((47,33,94,42)),3*S,fill='#ffc444',outline='#fffcb7',width=S)
        font=ImageFont.truetype('C:/Windows/Fonts/ariblk.ttf',62*S)
        d.text(enlarge((69,68)), '£', anchor='mm', font=font, fill='#fffdb2',
               stroke_width=2*S, stroke_fill='#451875')
        glitter(d,94,31,11)
    elif index == 5:  # Locker key
        mask.line(enlarge((53,44,110,97)),width=16*S,fill=255)
        for x,y in ((102,90),(87,76)):
            mask.line(enlarge((x,y,x-14,y+15)),width=12*S,fill=255)
        mask.ellipse(enlarge((21,14,79,72)),fill=255)
        mask.ellipse(enlarge((36,29,64,57)),fill=0)
        emboss(tile,shape,hue)
        d.line(enlarge((75,58,113,94)),fill='#fff688',width=4*S)
        glitter(d,31,24,13)
    elif index == 6:  # Satin gift
        mask.rounded_rectangle(enlarge((32,45,108,101)),4*S,fill=255)
        mask.rounded_rectangle(enlarge((25,35,115,57)),4*S,fill=255)
        emboss(tile,shape,hue)
        d.line(enlarge((32,59,108,59)),fill='#7c1248',width=5*S)
        d.rectangle(enlarge((61,36,79,101)),fill='#ffdc54')
        for x in (56,84):
            d.ellipse(enlarge((x-15,14,x+15,40)),fill='#ef9510',outline='#fffbbd',width=3*S)
            d.ellipse(enlarge((x-8,22,x+8,32)),fill='#b94228')
        d.ellipse(enlarge((61,27,79,43)),fill='#fff19a')
        glitter(d,95,20,11)
    elif index == 7:  # North star
        points=[(70+sin(i*pi/5)*(51 if i%2==0 else 24),62-cos(i*pi/5)*(51 if i%2==0 else 24)) for i in range(10)]
        mask.polygon([enlarge(p) for p in points],fill=255)
        emboss(tile,shape,hue)
        for i in range(10):
            d.polygon([enlarge(points[i]),enlarge(points[(i+1)%10]),enlarge((70,62))],
                      fill=('#1782ff','#b5fffe','#0661f9','#65eaff','#0050d6','#1ba3fe',
                            '#2a6dff','#68fff1','#087fff','#eeffff')[i])
        glitter(d,69,22,13)
    else:  # Lucky horse shoe
        mask.arc(enlarge((28,18,112,103)),0,180,fill=255,width=20*S)
        for x in (38,102):
            mask.rounded_rectangle(enlarge((x-10,25,x+10,61)),4*S,fill=255)
            mask.rounded_rectangle(enlarge((x-15,16,x+15,30)),4*S,fill=255)
        emboss(tile,shape,hue)
        for x,y in ((38,43),(38,62),(48,84),(70,93),(92,84),(102,62),(102,43)):
            d.ellipse(enlarge((x-5,y-5,x+5,y+5)),fill='#ffe887',outline='#8b3215',width=S)
        glitter(d,32,20,13)
    return tile.resize((140,126), Image.Resampling.LANCZOS)


def backing():
    x,y=coordinates(140,126)
    r=np.hypot(x,y)
    base=ramp(y,[(-63,(6,19,26)),(-40,(9,45,49)),(22,(3,27,38)),(62,(8,64,63))])
    base+=np.exp(-(r/55)**2)[...,None]*(11,47,37)
    base*=np.clip(1-.24*(x/69)**4,.6,1)[...,None]
    base[y<-58]=(25,84,79)
    base[y<-61]=(180,174,105)
    base[x<-68]=(11,16,21)
    base[(abs(x)>66)&(abs(y)>59)]=(241,205,116)
    return image(base).convert('RGBA')


def plates():
    seals=Image.new('RGB',(1260,126))
    for index in range(9):
        icon=symbol(index)
        tile=backing()
        tile.alpha_composite(caster(icon.getchannel('A').filter(ImageFilter.GaussianBlur(4)),'#020912'), (1,5))
        tile.alpha_composite(icon)
        seals.paste(tile,(index*140,0))
    return seals


def amount(value,width,height,large):
    font=ImageFont.truetype('C:/Windows/Fonts/ariblk.ttf',230)
    shape=Image.new('L',(920,376))
    d=ImageDraw.Draw(shape)
    d.text((15,250),str(value),font=font,fill=255,anchor='ls')
    d.text((15+d.textlength(str(value),font=font),250),'x',font=ImageFont.truetype('C:/Windows/Fonts/ariblk.ttf',155),
           fill=255,anchor='ls')
    shape=shape.crop(shape.getbbox())
    w,h=shape.size
    limit=int(.86*width) if large else 118
    h2=int(.52*height) if large else (59 if value<100 else 50)
    w2=min(limit,round(w*h2/h))
    shape=shape.resize((2*w2,2*h2),Image.Resampling.LANCZOS)
    x,y=coordinates(shape.width,shape.height)
    stops=((-1,(255,232,133)),(-.36,(255,255,244)),(.02,(255,248,202)),
           (.08,(255,189,60)),(.69,(255,221,92)),(1,(255,244,192)))
    if value<20 and not large:
        stops=((-1,(227,255,233)),(-.18,(255,255,255)),(.2,(196,243,220)),(1,(255,255,255)))
    elif value>=100 and not large:
        stops=((-1,(255,231,153)),(-.48,(255,252,197)),(.32,(255,131,62)),(1,(255,199,71)))
    face=image(ramp((y+x*.08)/h2,stops))
    face.putalpha(shape)
    icon=Image.new('RGBA',(2*width,2*height))
    ox,oy=width-w2,height-h2
    for colour,dy,fat in [('#061116',16,8),('#8c3b0e',11,7),('#fff88c',1,6),('#803000',1,3)] if large else [
            ('#03111b',7,3),('#722817' if value>=20 else '#0b5050',4,2)]:
        icon.alpha_composite(caster(shape,colour,fat),(ox,oy+dy))
    icon.alpha_composite(face,(ox,oy))
    return icon.resize((width,height),Image.Resampling.LANCZOS)


def awards():
    tiles=Image.new('RGB',(140,126*len(PRIZES)))
    for i,value in enumerate(PRIZES):
        tile=backing()
        tile.alpha_composite(amount(value,140,126,False))
        tiles.paste(tile,(0,i*126))
    return tiles


def winners():
    w,h=520,296
    rows=Image.new('RGBA',(3*w,5*h))
    for i,value in enumerate(PRIZES):
        rows.paste(amount(value,w,h,True),(w*(i%3),h*(i//3)))
    return rows


def inlay():
    w,h=560,320
    x,y=coordinates(w,h)
    # A curved banknote cartouche with a raised gold lip, inset fillets and chased edging.
    length=np.hypot(np.maximum(abs(x)-168,0),y)
    a=np.arctan2(y,x)
    metal=ramp(np.cos(3*a)+.29*np.sin(11*a)+.19*np.sin(.06*x), [
        (-1.5,(131,61,11)),(-.7,(205,105,14)),(-.22,(255,178,36)),(.40,(255,231,130)),(1.5,(255,255,236))])
    v=np.hypot(x/230,y/124)
    center=ramp(v,[(0,(13,121,68)),(.74,(1,78,59)),(1.34,(1,21,32))])
    center*=1+(.015*np.sin(x/3+y*.35)+.012*np.sin(x/3-y*.35))[...,None]
    edge=np.interp(length,[77,78,80,82,86,87,90,92,97,100,101,104,108,109],
                   [0,.94,1.25,.57,.86,.27,1.23,1.1,.82,.61,.36,1.23,.71,.36])
    plate=np.where((length>77)[...,None],metal*edge[...,None],center)
    plate[(length>81)&(length<86)] *= .45
    plate[(length>91)&(length<97)] *= (1+.20*np.cos(360*a))[(length>91)&(length<97),None]
    body=image(plate)
    body.putalpha(image(255*np.clip(110-length,0,1)))
    for cx in (24,536):
        ImageDraw.Draw(body).ellipse((cx-10,150,cx+10,170),fill='#f4fcd8',outline='#a2530e',width=3)
    body.alpha_composite(symbol(1).resize((119,107),Image.Resampling.LANCZOS),(220,0))
    return body


def border(selected):
    x,y=coordinates(190,176)
    r=np.hypot(np.maximum(abs(x)-49,0),np.maximum(abs(y)-42,0))
    distance=abs(r-18)
    glow=158*np.exp(-(distance/16)**2)+180*np.exp(-(distance/3.1)**2)
    front=ramp(distance,[(0,(255,255,251)),(3,(255,244,127)),(7,(250,144,8))] if selected else
               [(0,(225,255,255)),(4,(105,255,246)),(9,(19,201,188))])
    front[(r<19)&(r>13)]=(255,255,229) if selected else (219,255,252)
    ring=image(front)
    ring.putalpha(image(glow+np.clip(16-r,0,1)*27))
    d=ImageDraw.Draw(ring)
    for x,y in ((37,34),(153,142)):
        d.polygon((x,y-20,x+4,y-4,x+17,y,x+4,y+4,x,y+20,x-4,y+4,x-17,y,x-4,y-4),fill='#ffffef')
    return ring


def radiance():
    x,y=coordinates(868,868)
    r=np.hypot(x,y)
    a=np.arctan2(y,x)
    spokes=.18+.52*np.maximum(np.cos(19*a),0)**4+.31*np.maximum(np.cos(53*a+.3),0)**7
    beams=spokes*420*np.maximum(0,1-r/428)**1.25
    body=image(ramp(r,[(42,(255,250,157)),(230,(255,203,78)),(401,(255,130,31))]))
    body.putalpha(image(beams))
    return body


def sweep():
    x,y=coordinates(670,1512)
    line=x+.252*y
    power=51*np.exp(-(line/70)**2)+44*np.exp(-((line-68)/12)**2)+17*np.exp(-((line+80)/18)**2)
    return image(np.stack([x*0+255,x*0+253,x*0+209,power],axis=-1))


def spark():
    x,y=coordinates(120,120)
    body=Image.new('RGBA',(120,120),(255,208,40))
    body.putalpha(image(230*np.exp(-((x*x+y*y)/444))))
    body.paste((255,255,232,255),(11,0,109,120),stamp(98,120,4,.145))
    return body


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage',action='store_true',help='Write an offline review under Build.')
    root=GAME.parents[3]/'Build/CrazyWheelStudioPreview/VaultDisplay' if parser.parse_args().stage else GAME
    target=root/'Interfaces/Boards'
    target.mkdir(parents=True,exist_ok=True)
    for name,art in [('seals',plates()),('awards',awards()),('numbers',winners()),('cartouche',inlay()),
                     ('pick',border(True)),('hover',border(False)),('burst',radiance()),('sweep',sweep()),('spark',spark())]:
        path=target/('vault-'+name+'.png')
        tmp=path.with_suffix('.png.tmp')
        art.save(tmp,format='PNG',compress_level=8)
        tmp.replace(path)
