# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/payday_controls.py
#  Description: Paint the Payday plunger and two enamel multiplier plates at twice the table resolution.
# ======================================================================================================================

from math import cos, pi, sin, tau
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from table_art import gradient, rgba


OUTPUT = Path(__file__).resolve().parents[5] / 'Build/CrazyWheelStudioPreview/PaydayAssets/Controls'
SCALE = 6


def save(name, image):
    size = tuple(n*2//SCALE for n in image.size)
    path = OUTPUT / (name+'.png')
    tmp = path.with_suffix('.png.tmp')
    image.resize(size,Image.Resampling.LANCZOS).save(tmp,'PNG',compress_level=8)
    tmp.replace(path)


def coordinates(w,h):
    return np.meshgrid(*[(np.arange(n*SCALE,dtype=np.float32)+.5)/SCALE for n in (w,h)])


def metal(v):
    return gradient(v, (77,28,4), (146,64,11), (244,149,17), (255,224,105), (255,255,226))


def glow(offset, width):
    return np.exp(-(offset/width)**2)


def studded_ring(rgb, radius, angle, width, count):
    # Distance to the nearest bulb. Its socket is darker than the turned
    # brass around it, with a small off-centre glint on the glass.
    u = np.sin(count*angle*.5)*(2*width/count)
    v = radius-width
    d = np.hypot(u,v)
    rgb[d<2.43] = (91,29,9)
    rgb += glow(d,2.86)[:,:,None]*(189,90,19)
    rgb[d<1.77] = (255,244,164)
    rgb[np.hypot(u+.22,v+.33)<1.39] = (255,255,241)


def lettering(image, y):
    # Original condensed sign lettering. Skew the face of the type as on
    # the betting ticket, keeping the stems heavy at 720p.
    ink = Image.new('L',image.size)
    draw = ImageDraw.Draw(ink)

    def contour(points,fill=255):
        draw.polygon([((x+22.8+(10-z)*.095)*SCALE,(z+35.1)*SCALE) for x,z in points],fill)

    contour([(0,0),(14,0),(14,4.9),(5.8,4.9),(5.8,8.4),(13,8.4),(13,13.1),(5.8,13.1),(5.8,21),(0,21)])
    contour([(15.5,0),(21.3,0),(21.3,16.1),(28.2,16.1),(28.2,21),(15.5,21)])
    contour([(29.6,0),(35.4,0),(35.4,21),(29.6,21)])
    contour([(37.6,0),(47.3,0),(50.4,.5),(52.6,2.1),(53.8,4.4),(54.2,7.2),(53.8,10),
             (52.5,12.3),(50.3,13.9),(47.3,14.4),(43.4,14.4),(43.4,21),(37.6,21)])
    contour([(43.4,4.5),(46.6,4.5),(47.9,5.2),(48.4,7.2),(47.9,9.1),(46.6,9.9),(43.4,9.9)],0)
    shadow = ink.filter(ImageFilter.MaxFilter(15)).filter(ImageFilter.GaussianBlur(7))
    image.paste('#280016',(0,18,image.width,image.height+18),shadow)
    for offset,outline,colour in [(12,13,'#5d1008'),(6,11,'#9b3009'),(0,11,'#691300'),(5,1,'#bc5d12')]:
        mask = ink.filter(ImageFilter.MaxFilter(outline)) if outline>1 else ink
        image.paste(colour,(0,offset,image.width,image.height+offset),mask)
    fill = gradient((y-35)/21,(255,255,255),(255,255,236),(255,232,137))
    image.paste(rgba(fill,np.ones_like(y)),mask=ink)


def button():
    x,y = coordinates(100,100)
    r = np.hypot(x-50,y-48)
    a = np.arctan2(y-48,x-50)
    reflection = .18*np.cos(5*a)+.24*np.sin(2*a+.72)
    bottom = np.hypot(x-50,y-51)
    body = metal(.39+.26*np.cos((x-45)/8)+.14*np.sin(x/3))
    body[bottom>46.3] = (62,19,7)
    # Two rolled lips frame the chaser lamps, with a deep recess around
    # the stem of the button.
    for edge,value in ((47,.21),(46.4,.74),(45.2,.47),(44.6,.18),(39.1,.84),(38.1,.36),(37.3,.06)):
        body[r<edge] = metal(value+reflection[r<edge])
    studded_ring(body,r,a,41.95,28)
    stem = np.hypot(x-50,y-49.5)
    body[stem<35.6] = (62,2,12)
    body[stem<34.7] = (150,4,14)
    body += (glow(stem-33.3,.55)*glow(x-50,24))[:,:,None]*(160,53,4)
    u,v = (x-50)/34,(y-45.6)/33.5
    cap = np.hypot(u,v)
    red = gradient(.48+.59*v,(255,74,49),(242,12,20),(185,1,18),(224,6,23),(255,50,3))
    red += (.5+.5*np.sin(18*a))[:,:,None]*(12,6,0)
    red -= np.clip((cap-.75)*4,0,1)[:,:,None]*(85,11,15)
    red += glow(cap-.977,.025)[:,:,None]*(113,53,23)
    red += (glow(v-.7,.107)*glow(u,.47))[:,:,None]*(82,60,10)
    # Curved softbox corners in the upper portion of the glass.
    light = (v+.22*u*u<-.07)*np.clip(-.32*v+.08,0,.6)
    light *= np.clip((.92-cap)*15,0,1)
    light += glow(cap-.85,.05)*glow(u+.25,.48)*glow(v+.8,.30)*.75
    light += glow(v+.68,.075)*glow(u+.42,.17)*.55
    red += light[:,:,None]*np.maximum(0,255-red)
    body[cap<=1] = red[cap<=1]
    alpha = np.where((bottom<47)|(r<47),1,.55*glow(np.maximum(bottom-46,0),1.9))
    image = rgba(body,alpha)
    lettering(image,y)
    return image


def crest(image, sun, x, y):
    # The silhouettes repeat the physical dies, simplified for a 30 px face.
    mask = Image.new('L',image.size)
    draw = ImageDraw.Draw(mask)
    def shape(points):
        draw.polygon([((u+(23 if sun else 122))*SCALE,(31-v)*SCALE) for u,v in points],255)

    def star(cx,cy,size):
        shape([(cx+r*cos(i*pi/4),cy+r*sin(i*pi/4)) for i,r in enumerate((size,size*.36)*4)])

    if sun:
        star(0,0,13.7)
        for i in range(8):
            if i%2:
                a = i*pi/4
                shape([(r*cos(a+b),r*sin(a+b)) for r,b in ((13,0),(9,-.22),(6.2,0),(9,.22))])
    else:
        arc = [(-1+11*cos(a),11*sin(a)) for a in np.linspace(pi/3,5*pi/3,40)]
        arc.extend((4.5-8.15*sin(a),-9.53*cos(a)) for a in np.linspace(0,pi,32))
        shape(arc)
        star(5.8,1,5.7)
        star(8.8,7.7,2.3)
        star(3.8,-5.7,2.5)
    image.paste('#490709' if sun else '#021442',(0,6,image.width,image.height+6),
                mask.filter(ImageFilter.MaxFilter(7)))
    ink = metal(.76+.17*np.sin((x-y)*.34)-.013*(y-31))
    image.paste(rgba(ink,np.ones_like(y)),mask=mask)


def plaque(sun):
    # Keep the text well flat and dark. All live multiplier text is drawn
    # by the game, centred at 90,31 on the red plate and 55,31 on the blue.
    x,y = coordinates(145,64)
    if not sun:
        x = 145-x
    v = y-31
    r = np.hypot(x-23,v)
    a = np.arctan2(v,x-23)
    # The narrow end has chamfered corners like the cabinet's pay window.
    shoulder = 24-np.hypot(np.minimum(x-27,0),v)
    edge = np.minimum.reduce([shoulder,143-x,.707*(159-x-abs(v))])
    edge = np.maximum(edge,22-r)
    foil = .21*np.sin(x*.11-.7)+.12*np.sin(x*.25)+.1*np.cos(v*.32)
    body = metal(.26+foil)
    for depth,tone in ((0,.1),(.65,.8),(1.65,.48),(3,.09),(3.9,.81)):
        body[edge>=depth] = metal(tone+foil[edge>=depth])
    palette = ((171,6,17),(99,0,19),(219,20,32)) if sun else ((4,76,178),(4,25,82),(4,109,215))
    enamel = gradient(.5+v/38,*palette)
    enamel += (v+.0019*(x-86)**2<-4)[:,:,None]*(19,17,18)
    enamel += (.5+.5*np.cos(36*a))[:,:,None]*(14,7,6)
    enamel *= (.65+.35*np.clip((edge-4.8)/4,0,1))[:,:,None]
    field = edge>=4.8
    body[field] = enamel[field]
    lip = .22*np.sin(2*a+.72)+.10*np.cos(5*a)
    for radius,value in ((22,.06),(21.15,.78),(19.85,.34),(18.95,.11),(17,.79),(16,.23)):
        body[r<=radius] = metal(value+lip[r<=radius])
    pearls = np.hypot(r-18,np.sin(16*a)*1.125)
    body[pearls<.69] = (255,243,161)
    bright = (248,24,25) if sun else (0,125,252)
    centre = gradient(r/15.3,bright,palette[0],palette[1])
    centre += (.5+.5*np.cos(16*a))[:,:,None]*(31,18,10)
    body[r<15.3] = centre[r<15.3]
    # Lower edge of the brass casting and contact shadow.
    base = np.roll(edge,2*SCALE,axis=0)
    alpha = np.where((edge>=0)|(base>=0),1,.6*glow(np.minimum(base,0),1.6))
    body[(edge<0)&(base<0)] = (26,6,7)
    image = rgba(body,alpha)
    crest(image,sun,x,y)
    return image


if __name__ == '__main__':
    OUTPUT.mkdir(parents=True,exist_ok=True)
    save('Flip',button())
    save('Sun',plaque(True))
    save('Moon',plaque(False))
