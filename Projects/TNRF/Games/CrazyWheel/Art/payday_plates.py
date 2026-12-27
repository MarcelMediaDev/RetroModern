# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/payday_plates.py
#  Description: Mint the two Payday faces and their rolling prize strips for the studio glass.
# ======================================================================================================================

"""Run after board_plates.py. The regular board pass leaves these named plates intact."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont


GAME = Path(__file__).resolve().parents[1]
# Keep in sync with the offsets in Boards.lua.
REEL = (9, 2, 15, 5, 20, 8, 3, 40, 10, 50, 12, 30, 25)


def image(pixels):
    return Image.fromarray(np.clip(pixels, 0, 255).astype(np.uint8))


def ramp(key, stops):
    levels, colours = zip(*stops)
    return np.stack([np.interp(key, levels, channel) for channel in zip(*colours)], axis=-1)


def coordinates(width, height):
    y, x = np.mgrid[:height, :width].astype(np.float32) + .5
    return x - width * .5, y - height * .5


def stamp(width, height, points=4, ratio=.24):
    mask = Image.new("L", (width, height))
    a = np.arange(points * 2) * np.pi / points - np.pi * .5
    r = np.where(np.arange(points * 2) % 2, ratio, 1)
    xy = np.stack([(1 + r * np.cos(a)) * width / 2, (1 + r * np.sin(a)) * height / 2], axis=-1)
    ImageDraw.Draw(mask).polygon(list(map(tuple, xy)), fill=255)
    return mask


def field():
    # A subdued, backlit pattern behind the coins, following the prop's rounded tile motif.
    x, y = coordinates(800, 1200)
    colour = ramp(y, [(-600, (160, 2, 19)), (-340, (239, 17, 41)), (-110, (218, 5, 89)),
                      (95, (155, 6, 129)), (320, (86, 24, 153)), (600, (28, 11, 99))])
    u = np.maximum(abs((x+76)%152-76)-46, 0)
    v = np.maximum(abs((y+76)%152-76)-46, 0)
    pattern = np.clip((22-np.hypot(u, v))*.45, 0, 1)
    colour *= (1 + .075*pattern - .34*(x/400)**4)[..., None]
    for centre, hue in ((-330, (95, 37, 12)), (300, (9, 66, 120))):
        r = np.hypot(x, y-centre)
        colour += np.exp(-(r/336)**2)[..., None]*hue
        shadow = np.hypot(x-8, y-centre-31)
        colour *= (1-.6*np.exp(-((shadow-236)/55)**2))[..., None]
    colour += np.exp(-((x+233)/139)**2-((y-19)/136)**2)[..., None]*(66, 45, 60)
    return image(colour)


def crest(moon):
    size = 98
    if moon:
        shape = Image.new("L", (size, size))
        d = ImageDraw.Draw(shape)
        d.ellipse((8, 7, 88, 87), fill=255)
        d.ellipse((36, -3, 98, 61), fill=0)
        shape.paste(stamp(28, 38), (50, 11))
    else:
        shape = stamp(size, size, points=12, ratio=.65)
        d = ImageDraw.Draw(shape)
        d.ellipse((22, 22, 76, 76), fill=0)
        d.ellipse((27, 27, 71, 71), fill=255)
    return shape.filter(ImageFilter.GaussianBlur(.65))


def medal(moon):
    x, y = coordinates(540, 540)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    # Alternating specular bands across curved gold, milled edge, inner shadow and bezel.
    metal = ramp(np.cos(3*a-.65) + .24*np.cos(7*a-.2), [
        (-1.3, (116, 42, 6)), (-.86, (207, 99, 12)), (-.2, (255, 194, 61)),
        (.33, (255, 231, 130)), (.90, (255, 255, 236)), (1.24, (255, 220, 100))])
    bevel = np.interp(r, [222, 227, 230, 231, 235, 238, 243, 253, 257, 260, 263, 266, 269],
                      [.23, .5, 1.40, 1.18, .46, .74, .53, .72, 1.12, 1.27, .94, .57, .25])
    metal *= bevel[..., None]
    ridge = ((r > 237) & (r < 255)) * (.5+.5*np.sin(152*a+r*.1))**2
    metal += ridge[..., None]*(123, 94, 60)
    if moon:
        colours = [(0, (0, 143, 249)), (154, (7, 91, 215)), (212, (4, 54, 164)), (227, (2, 10, 62))]
        highlight = (8, 129, 218)
    else:
        colours = [(0, (244, 47, 17)), (154, (215, 13, 19)), (212, (166, 4, 21)), (227, (82, 2, 15))]
        highlight = (255, 102, 21)
    enamel = ramp(r, colours)
    enamel += np.exp(-((r-212)/1.3)**2)[..., None]*(68, 52, 48)
    enamel += np.exp(-((x-9)/118)**2-((y-174)/56)**2)[..., None]*highlight
    # The curved enamel catches the same overhead softbox on both faces.
    softbox = np.clip((244-np.hypot(x+66, y+289))*.38, 0, 1)
    enamel += (softbox*np.exp(-((x+78)/197)**2-((y+132)/79)**2))[..., None]*(80, 70, 59)
    sheen = np.exp(-((x+154-.0011*(y-45)**2)/47)**2-((y-53)/142)**2)
    enamel += sheen[..., None]*(46, 35, 25)
    mask = np.clip(r-224, 0, 1)[..., None]
    body = image(enamel*(1-mask) + metal*mask)
    body.putalpha(image(np.clip(269-r, 0, 1)*255))
    seal = crest(moon).resize((86, 86), Image.Resampling.LANCZOS)
    body.paste((85, 34, 3, 255), (227, 82, 313, 168), seal)
    body.paste((255, 188, 37, 255), (227, 79, 313, 165), seal)
    body.paste((255, 242, 185, 255), (227, 75, 313, 161), seal)
    return body


def reel():
    width, height = 418, 156
    result = Image.new("RGBA", (width, height*len(REEL)))
    font = ImageFont.truetype("C:/Windows/Fonts/ariblk.ttf", 164)
    x, y = coordinates(width, height)
    face = image(ramp(y+.08*x, [(-70, (255, 242, 182)), (-27, (255, 255, 250)),
                                 (17, (255, 251, 230)), (47, (255, 220, 134)), (70, (255, 241, 172))]))
    for i, value in enumerate(REEL):
        mask = Image.new("L", (520, 220))
        ImageDraw.Draw(mask).text((5, 5), f"{value}x", font=font, fill=255)
        mask = mask.crop(mask.getbbox())
        mask = mask.resize((min(373, int(138*mask.width/mask.height)), 133), Image.Resampling.LANCZOS)
        shape = Image.new("L", (width, height))
        shape.paste(mask, ((width-mask.width)//2, 7))
        edge = shape.filter(ImageFilter.MaxFilter(13))
        row = Image.new("RGBA", (width, height))
        row.paste("#48180b", (0, 8, width, height+8), edge)
        row.paste("#9f4000", (0, 4, width, height+4), edge)
        row.paste("#ffd371", (0, 0, width, height), edge)
        row.paste("#9e4308", (0, 0, width, height), shape.filter(ImageFilter.MaxFilter(9)))
        row.paste(face, (0, 0), shape)
        result.paste(row, (0, i*height))
    return result


def glass():
    # A pair of long luminous reflections drift gently across the moulded cover.
    x, y = coordinates(1200, 1200)
    u = x+.29*y+.00019*y**2
    a = np.exp(-((u+320)/91)**2) * np.exp(-((y+120)/547)**2)
    b = np.exp(-((u-370)/41)**2) * np.exp(-((y-65)/438)**2)
    c = np.exp(-((u+246)/18)**2) * np.exp(-((y+212)/331)**2)
    return image(np.stack((x*0+254, x*0+244, x*0+242, 51*a+31*b+25*c), axis=-1))


def signal(lit):
    x, y = coordinates(740, 740)
    r = np.hypot(x, y)
    if lit:
        alpha = 198*np.exp(-((r-263)/13)**2) + 99*np.exp(-((r-261)/57)**2)
        return image(np.stack((x*0+255, x*0+231, x*0+151, alpha), axis=-1))
    alpha = 182*np.clip((280-r)/15, 0, 1) + 23*np.exp(-((r-245)/52)**2)
    return image(np.stack((x*0+17, x*0+9, x*0+24, alpha), axis=-1))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", action="store_true", help="Generate under Build for offline review.")
    args = parser.parse_args()
    root = GAME.parents[3]/"Build/CrazyWheelStudioPreview/PaydayDisplay" if args.stage else GAME
    target = root / "Interfaces/Boards"
    target.mkdir(parents=True, exist_ok=True)
    for name, art in [("field", field()), ("sun", medal(False)), ("moon", medal(True)),
                      ("reel", reel()), ("glass", glass()), ("halo", signal(True)), ("dim", signal(False))]:
        path = target / ("pay-"+name+".png")
        tmp = path.with_suffix(".png.tmp")
        art.save(tmp, format="PNG", compress_level=8)
        tmp.replace(path)
