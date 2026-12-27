# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/slip_plates.py
#  Description: Paint the Pink Slip backglass, chute indicators, tray amounts and impact lights for Boards.lua.
# ======================================================================================================================

"""Run on its own. The cabinet's 275 pin caps and brass feed mouths remain physical geometry."""

import argparse

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from payday_plates import GAME, coordinates, image, ramp


PRIZES = (2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 30, 40, 100)
SCALE = 1300 / 1.696
BRASS = [(0, (108, 41, 14)), (.23, (255, 174, 37)), (.42, (255, 253, 193)),
         (.6, (255, 205, 64)), (.84, (181, 66, 11)), (1, (252, 172, 78))]


def wash(power, colour):
    layer = Image.new('RGBA', power.shape[::-1], colour)
    layer.putalpha(image(255*power))
    return layer


def postmark():
    # A blind-stamped echo of the envelope and wax seal on the hanging sign.
    face = Image.new('L', (760, 530))
    d = ImageDraw.Draw(face)
    d.rounded_rectangle((17, 23, 743, 507), radius=52, outline=255, width=20)
    d.line((41, 484, 354, 189, 406, 189, 719, 484), fill=255, width=16)
    d.polygon((37, 63, 380, 340, 723, 63), fill=0)
    d.line((37, 63, 380, 340, 723, 63), fill=255, width=26)
    d.ellipse((279, 193, 481, 395), fill=0, outline=255, width=18)
    d.ellipse((310, 224, 450, 364), fill=255)
    return np.asarray(face.filter(ImageFilter.GaussianBlur(2)), dtype=np.float32)/255


def glass():
    x, y = coordinates(1300, 1600)
    a, r = np.arctan2(y, x), np.hypot(x, y)
    silk = .5+.5*np.cos(22*a+3.7*r/650)
    panel = ramp(y, [(-800, (75, 1, 59)), (-640, (226, 16, 103)), (-260, (191, 4, 108)),
                     (80, (151, 4, 109)), (491, (209, 9, 129)), (650, (99, 0, 85)), (800, (45, 4, 54))])
    panel *= (.90+.11*silk+.052*silk**7-.4*(x/650)**6)[..., None]
    panel += np.exp(-(r/423)**2)[..., None]*(45, 11, 52)
    mark = postmark()
    panel[535:1065, 270:1030] += mark[..., None]*(27, 12, 14)
    panel[542:1072, 270:1030] -= mark[..., None]*(17, 9, 7)
    # Backlit rails and a silk-screened recess behind each real pin. The first
    # centre is 493 mm above the studio floor, as installed by studio_screens.
    rim = abs(abs(x)-637)
    panel += np.exp(-(rim/31)**2)[..., None]*(138, 21, 46)
    panel[rim < 3] = (255, 192, 111)
    dy = ((y+800)*2.084/1600 - (2.286-.493-18*.084))*1600/2.084
    spacing = .084*1600/2.084
    row = np.round(dy/spacing)
    dx = (x+row*.055*SCALE)%(.11*SCALE)-.055*SCALE
    socket = np.hypot(dx, dy-row*spacing)
    socket[(row<0)|(row>=19)|(abs(x)>610)] = 1000
    panel *= (1-.36*np.exp(-(socket/24)**2))[..., None]
    panel += np.exp(-((socket-15)/2.5)**2)[..., None]*(54, 24, 21)
    # Marker lights below all thirteen mouths. The live arrow covers just one.
    feed = abs((x+.065*SCALE)%(.13*SCALE)-.065*SCALE)
    chevron = (y+800)+.58*feed
    panel[(feed<23)&(chevron>154)&(chevron<163)] = (252, 101, 152)
    panel[(y+800>=1405)] = (67, 1, 55)
    rail = np.clip((y+800-1403)/10, 0, 1)
    panel[(rail>0)&(rail<1)] = ramp(rail[(rail>0)&(rail<1)], BRASS)
    return image(panel)


def tray(value, lit):
    # Fixed type height so low and high awards read as a single row at the
    # wide broadcast framing. Compress 100x horizontally into the same well.
    x,y = coordinates(84, 92)
    rim = np.hypot(np.maximum(0,abs(x)-31),np.maximum(0,abs(y)-35))
    base = ramp(y, [(-46,(114, 8, 80)), (-20,(60, 3, 64)), (31,(38, 1, 44)), (46,(174, 10, 73))])
    if lit:
        base = ramp(y,[(-46,(255,253,122)), (-25,(249,88,9)), (0,(212,9,18)),
                       (32,(255,100,6)), (46,(255,249,157))])
    base[rim>5] = ramp((rim[rim>5]-5)/6, BRASS)
    base[rim>10] = (255, 255, 194) if lit else (85, 8, 56)
    body = image(base).convert('RGBA')
    font = 'C:/Windows/Fonts/ariblk.ttf'
    mask = Image.new('L', (610, 237))
    d = ImageDraw.Draw(mask)
    d.text((0, 200), str(value), font=ImageFont.truetype(font, 208), fill=255, anchor='ls')
    d.text((mask.getbbox()[2]+7, 200), 'x', font=ImageFont.truetype(font, 142), fill=255, anchor='ls')
    mask = mask.crop(mask.getbbox())
    w,h = (69 if value>=10 else 63), (47 if value==100 else 52)
    mask = mask.resize((w,h), Image.Resampling.LANCZOS)
    fill = ramp(np.linspace(0,1,h)[:,None]+np.zeros((h,w)), [
        (0,(255,232,155)), (.37,(255,255,252)), (.53,(255,251,209)),
        (.56,(255,198,38) if value>=20 else (255,151,195)), (.85,(255,234,166)), (1,(255,255,240))])
    face = image(fill)
    face.putalpha(mask)
    cast = Image.new('L',body.size)
    offset = ((84-w)//2,(90-h)//2)
    cast.paste(mask,offset)
    body.paste('#360224', (0,2,84,94), cast.filter(ImageFilter.MaxFilter(7)))
    body.paste('#b43b12' if value>=20 else '#920451', (0,3,84,95), cast.filter(ImageFilter.MaxFilter(3)))
    body.alpha_composite(face,offset)
    return body


def prizes():
    sheet = Image.new('RGB', (168,92*len(PRIZES)))
    for i, value in enumerate(PRIZES):
        for lit in (0,1):
            sheet.paste(tray(value, lit), (lit*84, i*92))
    return sheet


def arrow():
    x,y = coordinates(160, 128)
    glow = wash(1.45*np.exp(-(x/48)**2-(y/42)**2), '#ff8b18')
    for h in (-11,18):
        line = y-h+.61*abs(x)
        band = ramp(line, [(-8,(255,255,250)), (3,(255,251,134)), (15,(255,192,27))])
        band[(line<=-8)|(line>=15)] = (142,42,5)
        band[(line>-9)&(line<-5)] = (255,255,229)
        clip = np.maximum(abs(x)-38,abs(line-3)-14)
        face = image(band)
        face.putalpha(image(255*(1.3-clip)))
        glow.alpha_composite(face)
    return glow


def chase():
    x,y = coordinates(200, 378)
    beam = np.exp(-(x/37)**6)+.75*np.exp(-((abs(x)-37)/3)**2)
    shine = .5*np.maximum(0,1-(y/189)**2)**2*beam
    return wash(shine,'#ffbc3b')


def halo():
    # A plum eclipse behind the pearl leaves it readable even over white pins.
    x,y = coordinates(164, 164)
    r = np.hypot(x,y)
    light = wash(1.45*np.exp(-(r/44)**2), '#ff9c06')
    light.alpha_composite(wash(1.3*np.exp(-((r-29)/6)**2), '#fffa66'))
    light.alpha_composite(wash(1.12*np.clip((32-r)/10,0,1), '#270021'))
    return light


def strike():
    x,y = coordinates(180,180)
    r,a = np.hypot(x,y),np.arctan2(y,x)
    flash = wash(1.33*np.exp(-(r/39)**2), '#ff7900')
    flare = np.exp(-((r-22)/5)**2)+.87*np.exp(-((r-36)/2)**2)
    rays = (np.cos(a*8+.8)*.5+.5)**19*np.maximum(0,1-r/88)**.7
    flash.alpha_composite(wash(flare+1.38*rays, '#ffffbf'))
    return flash


def winner():
    x,y = coordinates(640, 920)
    h = 460-y
    beam = abs(x)/(40+.26*h)
    rays = 1+.36*np.cos(28*np.arctan2(x,h))+.56*np.cos(85*np.arctan2(x,h))**8
    fan = wash(.88*rays*np.exp(-beam**2)*(1-h/920)**1.8, '#ffad0c')
    edge = np.exp(-((abs(x)-39)/5)**2)
    fan.alpha_composite(wash((.47*edge+.78*np.exp(-(x/46)**2))*(1-h/920)**2, '#fff894'))
    return fan


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage', action='store_true', help='Write an offline review under Build.')
    target = GAME.parents[3]/'Build/CrazyWheelStudioPreview/Pink/Screen' if parser.parse_args().stage else GAME
    target = target/'Interfaces/Boards'
    target.mkdir(parents=True,exist_ok=True)
    for name,mint in [('field',glass), ('prizes',prizes), ('cue',arrow), ('chase',chase),
                      ('halo',halo), ('strike',strike), ('winner',winner)]:
        path = target/('slip-'+name+'.png')
        tmp = path.with_suffix('.png.tmp')
        mint().save(tmp,format='PNG',compress_level=8)
        tmp.replace(path)
