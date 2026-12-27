# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/broadcast_art.py
#  Description: Draw the smoked-glass broadcast controls, clock and enamel selectors for Crazy Wheel.
# ======================================================================================================================

"""Stage overlay sprites only. The table installer owns asset IDs and scene links."""

from math import cos, pi, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from table_art import TYPE, gradient, rgba
from tickets import foil


OUT = Path(__file__).resolve().parents[5] / 'Build/CrazyWheelStudioPreview/OnAirArt'
S = 3


def grid(w, h, scale=S):
    return np.meshgrid(*[(np.arange(n*scale, dtype=np.float32)+.5)/scale for n in (w,h)])


def clip(x):
    return np.clip(x, 0, 1)


def glass(w, h, radius, opacity, scale=S):
    # Signed distance in display pixels keeps the glancing edge the same
    # weight on the small switches, long captions and receipt.
    x, y = grid(w, h, scale)
    vx = np.abs(x-w*.5) - (w*.5-radius-1.25)
    vy = np.abs(y-h*.5+.38) - (h*.5-radius-1.25)
    d = radius - np.hypot(np.maximum(0,vx),np.maximum(0,vy)) - np.minimum(0,np.maximum(vx,vy))
    top = np.exp(-y/min(7,h*.19))
    alpha = clip(d*scale+.5)
    fall = np.exp(-1.45*np.maximum(0,-d)) * (.48-.22*top)
    # Leave the outer texels clear even when the image is upscaled.
    fall *= clip((np.minimum(np.minimum(x,w-x),np.minimum(y,h-y))-.25)*1.3)
    # Soft reflected light across the upper lip with a deep black interior.
    tint = 10 + 22*top + 4*np.exp(-((x/w-.2)*4)**2)*top
    rim = clip((.76-d)*scale+.5) * (.40+.38*top)
    cover = opacity + (1-opacity)*rim
    value = (tint*opacity*(1-rim) + 255*rim)/cover
    a = alpha*cover + (1-alpha)*fall
    value *= np.divide(alpha*cover, a, out=np.zeros_like(a), where=a>0)
    return rgba(value[:,:,None], a)


def button(save, key):
    # Carve holes in the icon itself so it works over changing footage.
    n = 12
    mask = Image.new('L', (40*n,40*n))
    d = ImageDraw.Draw(mask)

    def dot(x,y,r,fill=255):
        d.ellipse(((x-r)*n,(y-r)*n,(x+r)*n,(y+r)*n),fill)

    def polygon(points):
        d.polygon([(x*n,y*n) for x,y in points],255)

    def stroke(points,width=2.1):
        d.line([(x*n,y*n) for x,y in points],255,round(width*n))
        for x,y in points:
            dot(x,y,width*.5)

    def arc(x,y,r,start,end,width):
        angles = np.linspace(start*pi/180,end*pi/180,96)
        stroke([(x+r*cos(a),y+r*sin(a)) for a in angles],width)

    if key in ('sound','quiet'):
        d.rounded_rectangle((9*n,15.5*n,16*n,23.7*n),1.25*n,255)
        polygon([(13,16),(18.7,11.38),(18.7,27.82),(13,23.2)])
        stroke([(18.4,12.1),(18.4,27.1)],1.85)
        if key=='sound':
            arc(18,19.6,6.6,-38,38,2.15)
            arc(18,19.6,11.15,-41,41,2.15)
        else:
            stroke([(23.25,16.35),(29.75,22.85)])
            stroke([(23.25,22.85),(29.75,16.35)])
    elif key=='feed':
        d.rounded_rectangle((10*n,11.6*n,30*n,25.9*n),5.2*n,255)
        polygon([(13.2,24.6),(12.7,29.2),(20.25,24.75)])
        for x in [15.1,20,24.9]:
            dot(x,18.85,1.4,0)
    elif key=='view':
        for sign in [-1,1]:
            stroke([(20+10.4*u,19.6+sign*6.94*(1-u*u)) for u in np.linspace(-1,1,64)],2.05)
        dot(20,19.6,3.95)
        dot(21.35,18.3,.87,0)
    elif key=='info':
        arc(20,19.6,9.05,0,360,2.05)
        dot(20,15.4,1.52)
        stroke([(20,19.5),(20,24.1)],2.6)
    elif key=='tag':
        arc(20.4,19.55,8.92,199,504,2.18)
        stroke([(8.95,13.25),(11.28,18.55),(16.32,16.05)],2.05)
        stroke([(20.4,14.7),(20.4,19.8),(23.8,22.15)],1.95)
    icon = mask.resize((40*S,40*S),Image.Resampling.LANCZOS)
    art = glass(40,40,18.75,.69)
    art.paste('white', mask=icon)
    save(key,art)


def wallet():
    # Preserve the original balance and total text centres on the canvas.
    art=Image.new("RGBA",(276*S,78*S))
    art.alpha_composite(glass(142,70,34,.67),(2*S,4*S))
    art.alpha_composite(glass(128,70,34,.67),(145*S,4*S))
    return art


def plates(save):
    save("wallet",wallet())
    # Opaque inset matching the printed ticket footer. Keep the foil edge exposed.
    inset = Image.new('RGBA',(198,49))
    foil(inset,(0,0,197,48),24,'#140d17 #43261c #170f1c')
    save('boostPlate',inset)
    for name,w in [('hintPlate',250),('lockPlate',162)]:
        h = 34
        save(name,glass(w,h,h/2-1.25,.79))
    save('sheet',glass(430,530,21,.94,2))
    receipt = glass(674,96,19,.89,2)
    d = ImageDraw.Draw(receipt)
    for x in (282,475):
        for y in range(18,174):
            v = int(15+67*min(1,(y-18)/24,(174-y)/24))
            d.line((x*2-1,y,x*2,y),(v,v,v,241))
    save('receipt',receipt)


def countdown(save):
    x, y = grid(68,68)
    x, y = x-34,y-34
    r = np.hypot(x,y)
    backing = 11 + 12*np.exp(-((y+33)/11)**2) + 49*np.exp(-((r-31.5)/1.2)**4)
    save('clock',rgba(backing[:,:,None],clip((33.3-r)*S+.5)*.85))
    # With a twelve-second betting window, five cached frames span one
    # second. The independent pearl follows the exact live fraction.
    angle = np.arctan2(x,-y)%(2*pi)
    for i in range(1,61):
        end = i*pi/30
        distance = np.where(angle<=end,abs(r-31.5),np.minimum(
            np.hypot(x,y+31.5),np.hypot(x-31.5*sin(end),y+31.5*cos(end))))
        ink = (255,255,255) if i>15 else (255,192,65) if i>10 else (255,132,50) if i>5 else (255,81,63)
        save('arc'+str(i),rgba(ink,clip((1.22-distance)*S+.5)))
    x,y = grid(21,21)
    r = np.hypot(x-10.5,y-10.5)
    save('arctip',rgba((255,255,255),clip((2.37-r)*S+.5)+.40*np.exp(-(r/4.15)**2)))


def pointer(save, index, palette):
    # Match the seven vertices and three enamel colours of blast_stage.pointer.
    # Work in the dial's coordinates to keep the clipped corners and facets.
    n = 9
    size = 80*n
    x,y = grid(80,80,n)
    u,v = (x-40)/.269,(y-33.75)/.269
    outline = [(-131,-82),(-120,-94),(120,-94),(131,-82),(9,133),(0,140),(-9,133)]
    mask = Image.new('L',(size,size))
    draw = ImageDraw.Draw(mask)
    def point(q,k):
        return ((40+.269*q[0]*k)*n,(33.75+.269*q[1]*k)*n)

    draw.polygon([point(q,1) for q in outline],255)
    shadow = Image.new('L',mask.size)
    shadow.paste(mask,(0,round(n*1.8)))
    art = Image.new('RGBA',mask.size)
    art.putalpha(shadow.filter(ImageFilter.GaussianBlur(n*1.45)).point(lambda a:a*.72))
    d = ImageDraw.Draw(art)
    # Each cut catches a different reflection at the studio's light angle.
    edges = [(1,('#ffcf71','#fff9ce','#ecad42','#9d470e','#ffd65d','#ffecab','#d68118')),
             (.94,('#fffdf6','#fffdf7','#fffffa','#fff2c3','#ffbc37','#ffd982','#fff9df')),
             (.875,(palette[0],)*7),
             (.82,(palette[3],palette[2],palette[1],palette[3],palette[2],palette[1],palette[1]))]
    for k,colours in edges:
        for i,col in enumerate(colours):
            d.polygon([point(outline[i-1],k),point(outline[i],k),point((0,0),k)],col)

    # Bright face with an off-axis softbox, a dark inner seat and a gold core.
    light = .54+.24*v/110+.29*np.exp(-((u+18)**2+(v+39)**2)/4800)
    light += .21*clip((-v-18-.25*u)/3)
    tone = gradient(clip(light),*[bytes.fromhex(c[1:]) for c in palette])
    face = Image.new('L',art.size)
    ImageDraw.Draw(face).polygon([point(q,.739) for q in outline],255)
    art.paste(Image.fromarray(np.uint8(tone)),mask=face)
    for k,c in ((.215,palette[0]),(.146,'#fff4b4')):
        d.polygon([point(q,k) for q in outline],c)
    save('rocket'+str(index),art.resize((80*S,80*S),Image.Resampling.LANCZOS))


def prize_type(save):
    """Mint the characters separately so every award can use the same face."""
    scale=6
    font=ImageFont.truetype(str(TYPE),25*scale)
    x,y=grid(22,30,scale)
    # A narrow reflection across the upper half and an amber lower bevel.
    face=gradient(np.interp(y+.11*x,[6,9,13,15,17,22,25],[0,.16,.30,.44,.62,.85,1]),
                  (255,255,239),(255,252,178),(255,226,95),(244,157,18),
                  (255,195,29),(255,234,112),(255,173,28))
    for char,key in zip('0123456789£,',[str(i) for i in range(10)]+['GBP','Comma']):
        mask=Image.new('L',(22*scale,30*scale))
        ImageDraw.Draw(mask).text((11*scale,23*scale),char,font=font,anchor='ms',
                                  fill=255,stroke_width=2,stroke_fill=255)
        outer=mask.filter(ImageFilter.MaxFilter(15))
        shadow=outer.filter(ImageFilter.GaussianBlur(5))
        art=Image.new('RGBA',mask.size)
        art.paste((10,3,0,213),(0,16),shadow)
        for dy,ink in [(13,'#351202'),(9,'#733002'),(5,'#a65505'),(0,'#431901')]:
            art.paste(ink,(0,dy),outer)
        art.paste('#fff7ac',(0,0),mask.filter(ImageFilter.MaxFilter(7)))
        field=np.asarray(mask.filter(ImageFilter.GaussianBlur(3)),dtype=np.float32)/255
        gy,gx=np.gradient(field)
        bevel=np.clip((gy+.55*gx)*5,-1,1)
        rgb=face+bevel[:,:,None]*np.array([92,132,97])
        art.paste(rgba(rgb,np.ones_like(field)),(0,0),mask)
        save('winGold'+key,art.resize((22*S,30*S),Image.Resampling.LANCZOS))


def build(out=OUT):
    out.mkdir(parents=True,exist_ok=True)
    def save(name,image):
        path = out / (name + '.png')
        tmp = path.with_suffix('.png.tmp')
        image.save(tmp,'PNG',compress_level=8)
        tmp.replace(path)

    for name in ('feed','sound','quiet','view','info','tag'):
        button(save,name)
    plates(save)
    prize_type(save)
    countdown(save)
    pointer(save,1,('#06492e','#00c76b','#32ff86','#c9ffe5'))
    pointer(save,2,('#032774','#00b2fa','#1fd9ff','#b7fcff'))
    pointer(save,3,('#a43409','#ff9c0d','#ffdd29','#fffbc6'))


if __name__=='__main__':
    build()
