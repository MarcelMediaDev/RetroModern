# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/debt_studio.py
#  Description: Draw the original Debt365 house lettering, stage lights and navigation artwork for Gander.
# ======================================================================================================================

from math import cos, sin, pi, tau
from pathlib import Path
from random import Random

import numpy as np
from PIL import Image, ImageColor, ImageDraw, ImageFont, ImageFilter, ImageChops


UI = Path(__file__).resolve().parents[3] / "Interfaces"
OUT = UI / "Desktop/art"
GOLD = "#fffacc #ffce39 #fff295 #d58a0a #a05108 #ffe46e"
PAL = [("#001650", "#0855cb", "#0dc0ff"), ("#400332", "#bf0861", "#ff5faf"),
       ("#002c20", "#007146", "#58f089"), ("#1b114c", "#5c22b4", "#b04aff")]


def save(img, name, width=None):
    if width:
        img = img.resize((width, round(width*img.height/img.width)), Image.Resampling.LANCZOS)
    path = OUT / f"debt-{name}.png"
    temp = path.with_suffix(".tmp")
    img.save(temp, "PNG")
    if path.is_file() and path.read_bytes() == temp.read_bytes():
        temp.unlink()
    else:
        temp.replace(path)


def shades(t, colours):
    stops = [ImageColor.getrgb(c) for c in colours.split()]
    ramp = np.linspace(0, 1, len(stops))
    return np.stack([np.interp(t, ramp, ch) for ch in zip(*stops)], axis=-1)


def fill(size, colours, horizontal=False):
    n = size[0 if horizontal else 1]
    v = np.linspace(0, 1, n)
    ribbon = shades(v[None, :] if horizontal else v[:, None], colours)
    return Image.fromarray(ribbon.astype("uint8")).resize(size).convert("RGBA")


def ink(canvas, mask, colours, offset=(0, 0)):
    x, y, r, b = mask.getbbox()
    paint = fill((r-x, b-y), colours)
    paint.putalpha(mask.crop((x, y, r, b)))
    canvas.alpha_composite(paint, (x+offset[0], y+offset[1]))


def type_mask(size, word, font, slant=.12, stroke=0, pad=0, spacing=0):
    w, h = size
    face = ImageFont.truetype(str(UI / "Fonts" / (font+"-Bold.ttf")), 210)
    raw = Image.new("L", (round(face.getlength(word))+180, 390))
    drawer = ImageDraw.Draw(raw)
    x = 30
    for c in word:
        drawer.text((x, 0), c, font=face, fill=255, stroke_width=stroke)
        x += face.getlength(c)+spacing
    m = raw.crop(raw.getbbox())
    m = m.resize((int(w-2*pad-h*slant), h-2*pad), Image.Resampling.LANCZOS)
    result = Image.new("L", size)
    result.paste(m, (pad, pad))
    return result.transform(size, Image.Transform.AFFINE, (1, slant, -h*slant, 0, 1, 0),
                            resample=Image.Resampling.BICUBIC)


def brand():
    word = Image.new("RGBA", (920, 210))
    ink(word, type_mask((500, 190), "Debt", "Lato", .21, 4, 6, 2), "#ffffff #ffffff #d2ffea", (0, 4))
    ink(word, type_mask((439, 180), "365", "Lato", .21, 4, 6, 5), "#ffff7c #ffeb29 #ffce00", (480, 14))
    save(word, "brand", 552)
    badge = fill((240, 240), "#00a473 #00604f #003129")
    ink(badge, type_mask((202, 168), "D", "Lato", .23, 9, 1), "#fff898 #ffda15", (19, 36))
    ImageDraw.Draw(badge).polygon([(5, 140), (118, 105), (1, 117)], "#00684b")
    save(badge, "favicon", 90)


def spark(canvas, x, y, r, colour="#fffceb"):
    d = ImageDraw.Draw(canvas)
    d.polygon([(x+cos(i*pi/4)*r*(.17 if i%2 else .8), y+sin(i*pi/4)*r*(.17 if i%2 else 1))
               for i in range(8)], colour)


def title():
    # Layer the cast red edge, brass keylines and bevel before bending the whole sign.
    size = (1550, 318)
    base = type_mask(size, "CRAZY WHEEL", "PTSerif", .155, 3, 49, 7)
    face = Image.new("RGBA", size)
    edge = base.filter(ImageFilter.MaxFilter(23))
    rim = edge.filter(ImageFilter.MaxFilter(11))
    for i in range(28, 0, -2):
        ink(face, rim, "#230413 #420112 #320616", (-i//4, i))
    ink(face, rim, GOLD)
    ink(face, edge, "#500613 #d61422 #750120 #280414")
    ink(face, base.filter(ImageFilter.MaxFilter(9)), "#401012 #521010")
    ink(face, base, "#ffffe0 #fff481 #bc6500 #fff7be")
    inner = base.filter(ImageFilter.MinFilter(9))
    ink(face, inner, "#fffff6 #fffede #fff486 #ffe347 #ffae0a #ffd530 #fff9a6")
    for x,y,r in [(209, 54, 24), (612, 231, 15), (957, 61, 21), (1372, 249, 22)]:
        spark(face, x, y, r)
    yy, xx = np.indices((415, size[0]))
    pos = yy - np.round(17 + 62*(xx/775-1)**2).astype(int)
    sign = Image.fromarray(np.asarray(face)[np.clip(pos, 0, size[1]-1), xx])
    save(sign, "title", 1080)


def background(size, centre, colours, seed, ribs=0):
    w, h = size
    rng = Random(seed)
    y, x = np.indices((h, w), dtype=np.float32)
    dx, dy = x-centre[0], y-centre[1]
    radius = np.hypot(dx, dy)
    theta = np.arctan2(dy, dx)
    rays = np.sin(28*theta+radius*.004)
    v = (1-radius/(h*1.17)) + .11*rays + .06*np.sin(62*theta)
    if ribs:
        v = .55*v + .15*(1-y/h) + .05*np.cos(y*.04+x*.005)
    rgb = shades(np.clip(v, 0, 1), " ".join(colours))
    rgb += (1.8*np.cos(.85*x)*np.cos(.85*y))[:, :, None]
    canvas = Image.fromarray(np.uint8(np.clip(rgb, 0, 255))).convert("RGBA")
    layer = Image.new("RGBA", size)
    d = ImageDraw.Draw(layer)
    for _ in range(w//3):
        xx,yy = rng.randrange(w),rng.randrange(h)
        r = rng.choice([1, 1, 2, 3])
        d.ellipse((xx-r, yy-r, xx+r, yy+r), (240, 255, 210, rng.randrange(35, 145)))
    for _ in range(13 if ribs else 6):
        xx, yy = rng.randint(0, w-1), rng.randint(0, h-1)
        spark(layer, xx, yy, rng.randint(6, 16), (255, 254, 187, rng.randrange(100, 222)))
    canvas.alpha_composite(layer)
    return canvas


def stage():
    # Logical 1232 x 306, with a clear 512 x 288 window to the live studio.
    w,h = 1848,459
    canvas = background((w,h), (535, 185), ("#00151c","#004138","#00854e","#00b66f"), 365, 1)
    shade = Image.new("RGBA", canvas.size)
    d = ImageDraw.Draw(shade)
    # Gold proscenium strands curl inward at the corners.
    points = []
    for side in [0, 1]:
        for j in range(8):
            curve = []
            for i in range(111):
                t = i/110
                x = -32 + (275-j*22)*(1-t)**2 + 24*sin(t*pi) + (188-j*21)*t**4
                y = t*(h+40)-20
                curve.append((1070-x if side else x, y))
            d.line(curve, (69, 245, 167, 85), 11)
            d.line(curve, (7, 30, 23, 140), 8)
            d.line(curve, (247, 178, 47, 245), 4)
            d.line(curve, (255, 249, 163, 255), 2)
            if j%2 == 0:
                last = (-90,-90)
                for x,y in curve:
                    if (x-last[0])**2+(y-last[1])**2 > 25**2:
                        points.append((x,y))
                        last = x,y
    canvas.alpha_composite(shade)
    lamps = Image.new("RGBA", canvas.size)
    d = ImageDraw.Draw(lamps)
    for x,y in points:
        d.ellipse((x-4,y-4,x+4,y+4), "#ffdb56")
        d.ellipse((x-2,y-2,x+2,y+2), "#ffffe8")
    canvas.alpha_composite(lamps.filter(ImageFilter.GaussianBlur(5)))
    canvas.alpha_composite(lamps)
    d = ImageDraw.Draw(canvas)
    for edge, col in [(0, "#2e7b64"), (2, "#09382c"), (5, "#dfa64c"), (7, "#ffeea0"), (9, "#8d5610")]:
        d.rounded_rectangle((1058+edge, 3+edge, 1844-edge, 455-edge), 18-edge, fill=col)
    for x,y,r in [(136, 65, 16),(196, 390, 14),(891, 322, 17),(977, 234, 13),(820, 62, 9)]:
        spark(canvas, x, y, r)
    save(canvas, "stage")


def tiles():
    for i,cols in enumerate(PAL, 1):
        size = (720, 270)
        tile = background(size, (541, 124), cols, 64+i)
        layer = Image.new("RGBA", size)
        d = ImageDraw.Draw(layer)
        for r in (152, 161, 179, 219, 271):
            d.ellipse((542-r, 124-r, 542+r, 124+r), outline=(255,244,186,88), width=3)
        for x in range(-90, 660, 8):
            d.line((x, 267, x+85, 207), (255,245,215,25), 2)
        d.rounded_rectangle((1,1,718,268), 24, outline=(251,254,215,110), width=3)
        tile.alpha_composite(layer)
        save(tile, "tile"+str(i), 600)

    # One flexible luminous button and a masthead shared with the site rail.
    button = fill((600, 130), "#ffffaf #fff045 #ffe11a #ffc314 #ffca1f")
    d = ImageDraw.Draw(button)
    d.rounded_rectangle((1, 2, 598, 129), 24, outline="#fffaa5", width=3)
    save(button, "cta")
    head = fill((1280, 74), "#04755b #005942 #034334").convert("RGB")
    d = ImageDraw.Draw(head, "RGBA")
    for x in range(-80, 1280, 17):
        d.polygon([(x,74),(x+5,74),(x+60,0),(x+55,0)], (198,255,220,8))
    d.line((0,73,1279,73), "#128361")
    save(head, "head")


def promotions():
    # Cover lettering remains sharp when Gander scales the whole window.
    word = Image.new("RGBA", (1120, 168))
    for offset, text, width, tint in [(0, "THE", 251, "#ffffff #eefff3"),
                                      (257, "A38", 307, "#fffb51 #ffcd13"),
                                      (580, "DERBY", 536, "#ffffff #eefff3")]:
        mask = type_mask((width, 150), text, "Lato", .21, 6, 5, 4)
        ink(word, mask, "#001c19 #001c19", (offset+1, 13))
        ink(word, mask, tint, (offset, 4))
    save(word, "derby", 840)
    shade = Image.new("RGBA", (16, 180), "#021c1a")
    shade.putalpha(Image.fromarray(np.clip(np.arange(180)**1.4*.2, 0, 248).astype("uint8")[:, None]).resize(shade.size))
    save(shade, "shade")


def icons():
    sheet = Image.new("RGBA", (1200, 120))
    d = ImageDraw.Draw(sheet)
    c = "#edfff5"
    # Antenna, history, open book, help, wallet, play, mute, arrow, ticket and disclosure.
    for r in (29, 49):
        for a in (0,180):
            d.arc((60-r,60-r,60+r,60+r), a-50, a+50, c, 9)
    d.ellipse((46,46,74,74), c)
    d.arc((137,16,224,103), 208, 515, c, 9)
    d.line((133,18,133,45,160,45),c,9)
    d.line((181,33,181,62,198,74),c,9)
    for dx in (-1,1):
        d.line((300,98,300+dx*27,89,300+dx*46,89,300+dx*46,21,300+dx*23,21,300,31,300,98),c,8)
    d.ellipse((377,16,463,102),outline=c,width=8)
    d.arc((402,33,437,62),180,445,c,9)
    d.line((421,57,421,72),c,8)
    d.ellipse((416,79,425,88),c)
    gold = "#ffe84b"
    d.rounded_rectangle((494,30,583,96),11,outline=gold,width=8)
    d.line((501,30,563,15,565,33),gold,8)
    d.rounded_rectangle((551,51,587,76),6,gold)
    d.polygon(((634,14),(707,60),(634,106)), "#0b2a20")
    d.polygon(((728,45),(751,45),(777,22),(777,98),(751,75),(728,75)),c)
    d.line((790,43,824,77),c,9)
    d.line((790,77,824,43),c,9)
    d.line((856,60,941,60),gold,10)
    d.line((909,25,944,60,909,95),gold,10)
    d.line((980,16,1057,16,1057,102,1040,91,1021,103,1001,91,980,102,980,16),c,8)
    for y in [41,62]:
        d.line((998,y,1040,y),c,7)
    d.line((1121,25,1156,60,1121,95),c,10)
    save(sheet, "icons", 600)


if __name__ == "__main__":
    brand()
    promotions()
    title()
    stage()
    tiles()
    icons()
