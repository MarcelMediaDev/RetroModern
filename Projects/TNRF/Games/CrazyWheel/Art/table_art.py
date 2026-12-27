# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/table_art.py
#  Description: Draw the betting chips, controls and broadcast marks for the Crazy Wheel table.
# ======================================================================================================================

from pathlib import Path
import ast

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ART = Path(__file__).resolve().parent
OUTPUT = ART.parents[4] / 'Build/CrazyWheelStudioPreview/BetArt'
TYPE = ART.parent / 'Interfaces/Fonts/Lato-Bold.ttf'
CHIPS = (
    ('0.10', (70, 73, 80)),
    ('0.50', (246, 142, 9)),
    ('1', (38, 37, 39)),
    ('5', (222, 11, 31)),
    ('25', (8, 153, 49)),
    ('100', (15, 13, 25)),
    ('500', (112, 1, 204)),
)


def save(name, image):
    path = OUTPUT / (name+'.png')
    tmp = path.with_suffix('.png.tmp')
    image.save(tmp, 'PNG', compress_level=8)
    tmp.replace(path)


def grid(size):
    axis = np.arange(size, dtype=np.float32)
    x, y = np.meshgrid(*[(axis+.5)*2/size - 1]*2)
    return x, y, np.hypot(x, y), np.arctan2(y, x)


def gradient(t, *colours):
    return np.stack([np.interp(t, np.linspace(0, 1, len(channel)), channel) for channel in zip(*colours)], -1)


def rgba(rgb, alpha):
    h, w = alpha.shape
    data = np.empty((h, w, 4), np.uint8)
    data[:, :, :3] = np.clip(rgb, 0, 255)
    data[:, :, 3] = np.clip(alpha*255, 0, 255)
    return Image.fromarray(data)


def gold(a):
    return gradient(.5+.5*np.sin(4*a-.5), (123, 55, 2), (235, 147, 13), (255, 214, 93), (255, 255, 208))


def text_mask(text, size, width, height, outline=2):
    font = ImageFont.truetype(str(TYPE), 164)
    x, y, right, bottom = font.getbbox(text, stroke_width=outline)
    ink = Image.new('L', (right-x+2, bottom-y+2))
    ImageDraw.Draw(ink).text((1-x, 1-y), text, font=font, fill=255, stroke_width=outline)
    scale = min(width/ink.width, height/ink.height)
    ink = ink.resize((round(ink.width*scale), round(ink.height*scale)), Image.Resampling.LANCZOS)
    mask = Image.new('L', (size, size))
    mask.paste(ink, ((size-ink.width)//2, (size-ink.height)//2))
    return mask


def relief(image, mask):
    n = image.width
    shadow = Image.new('L', image.size)
    shadow.paste(mask, (0, n//55))
    shadow = shadow.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(n*.012))
    dark = Image.new('RGBA', image.size, '#18040c')
    dark.putalpha(shadow.point(lambda v: v*.84))
    image.alpha_composite(dark)
    image.paste((255, 255, 252, 255), mask=mask)


def chip(index, label, base):
    x, y, _, _ = grid(192)
    # A milled lower edge peeks out from behind the porcelain face.
    radius = .961
    r = np.hypot(x, y+.036)/radius
    a = np.arctan2(y+.036, x)
    side = np.hypot(x*.994, y-.036)/radius
    alpha = np.clip((1-np.minimum(side, r))*94+.5, 0, 1)
    colour = np.array(base)
    polish = .7+.16*np.cos(7*x)+.12*np.cos(12*x)
    face = colour * polish[:, :, None] * .5
    white = np.array((255, 248, 230))
    segment = np.cos(12*a)
    edge = (segment > .08) | ((segment < -.83) & (abs(r-.862) < .04))
    if index == 1:
        edge = ~edge
    inserts = np.where(edge[:, :, None], white, colour)
    bounce = .46+.54*np.cos(10*x+.8)**4
    bevel = .92-.27*y-.11*x
    face[side <= 1] = np.where((np.cos(12*np.arctan2(y-.036, x)) > 0)[:, :, None],
                              white*.73, colour*.71)[side <= 1] * bounce[side <= 1, None]

    def layer(limit, ink):
        face[r <= limit] = np.broadcast_to(ink, face.shape)[r <= limit]

    layer(1, white*bevel[:, :, None])
    layer(.965, colour*.53)
    layer(.947, inserts*bevel[:, :, None])
    layer(.773, colour*.56)
    layer(.747, white*bevel[:, :, None])
    layer(.713, colour*.49)
    gloss = np.maximum(0, 1-r**2)
    glaze = (gloss*.46+.58-.18*y)[:, :, None]*colour
    glaze += (19*np.exp(-((y-.54)*5)**2)+9*np.cos(3*a-.5)**10)[:, :, None]
    layer(.669, glaze)
    shine = (np.clip(-.1-y-.23*x*x, 0, .5)*.42+.058)*(y+.23*x*x < -.09)
    shine += .4*np.exp(-((r-.86)/.14)**2)*np.cos(a+1.95)**18
    face += np.clip(255-face, 0, 255)*shine[:, :, None]
    sprite = rgba(face, alpha)
    save(f'stack{index}', sprite)
    mask = text_mask(label, 192, 113, 65 if len(label) < 3 else 50, 4)
    mask = mask.transform(mask.size, Image.Transform.AFFINE, (1, 0, 0, 0, 1, 4))
    relief(sprite, mask)
    save(f'chip{index}', sprite)


def group():
    x, y, r, a = grid(224)
    # Six-colour enamel with a turned, gold-plated lip and a small chip inlay.
    enamel = gradient((a/np.pi+1)/2, (6, 229, 166), (2, 175, 254), (238, 213, 57), (248, 112, 18),
                      (229, 19, 117), (109, 36, 232), (242, 142, 27), (6, 229, 166))
    polished = gold(a)
    metal = (.72+.28*np.cos((r-.05)*62))[:, :, None]*polished
    colour = np.where((r < .858)[:, :, None], enamel*(1-.58*r[:, :, None]**2), metal)
    colour += (np.exp(-((r-.58)/.18)**2)*39 + np.clip(-y-.25*x*x, 0, .5)*60)[:, :, None]
    colour += np.exp(-((r-.78)/.018)**2)[:, :, None]*(110, 100, 70)
    colour += ((y+.2*x*x < -.13)*.18)[:, :, None]*np.maximum(0, 255-colour)
    colour[(r > .846) & (r < .874)] = (66, 31, 54)
    colour[r < .444] = (112, 56, 13)
    colour[r < .412] = polished[r < .412]
    colour[(r < .388) & ((np.cos(8*a) > -.14) | (r < .26))] = (255, 255, 242)
    colour[r < .205] = polished[r < .205]
    colour[r < .164] = (255, 245, 192)
    save('group', rgba(colour, (1-r)*108))


def illumination():
    _, _, r, _ = grid(288)
    d = abs(r-.745)
    alpha = np.exp(-d/.103)*.77 + .93*np.exp(-(d/.035)**2)
    alpha *= np.clip((1-r)*8, 0, 1)
    rgb = gradient(np.clip(d/.096, 0, 1), (255, 255, 217), (255, 228, 5), (255, 122, 0))
    save('halo', rgba(rgb, alpha))


def controls():
    n = 192
    x, y, r, a = grid(n)
    for name in ('double', 'undo', 'repeat'):
        crimson = name == 'double'
        rgb = gradient((y+1)/2, *((180, 57, 75), (127, 26, 43), (70, 14, 27)) if crimson else
                       ((77, 64, 68), (26, 16, 22), (10, 8, 11)))
        rgb += (np.exp(-((r-.948)/.016)**2)*(75-46*y)+14*(y+.23*x*x < -.23))[:, :, None]
        base = rgba(rgb, np.minimum(.965, (1-r)*90))
        mask = Image.new('L', base.size)
        draw = ImageDraw.Draw(mask)
        if crimson:
            mask = text_mask('×2', n, 116, 78, 3)
        elif name == 'undo':
            draw.arc((82, 56, 151, 138), 270, 450, fill=255, width=14)
            draw.rectangle((62, 56, 117, 69), fill=255)
            draw.rectangle((57, 125, 117, 138), fill=255)
            draw.polygon([(36, 62), (77, 29), (77, 97)], fill=255)
        else:
            draw.arc((43, 43, 149, 149), 200, 355, fill=255, width=14)
            draw.arc((43, 43, 149, 149), 20, 175, fill=255, width=14)
            draw.polygon([(145, 104), (115, 68), (161, 60)], fill=255)
            draw.polygon([(47, 88), (77, 124), (31, 132)], fill=255)
        relief(base, mask)
        save(name, base)

def lettering(word, n):
    # Reuse the signwriter's contours as data without loading Blender's Python runtime.
    hub = ast.parse((ART / 'hub.py').read_text('utf8'))
    letters = ast.literal_eval(next(node.value for node in hub.body if isinstance(node, ast.Assign)
                                    and node.targets[0].id == '_GLYPHS'))
    mask = Image.new('L', (n, n))
    draw = ImageDraw.Draw(mask)
    top = word == 'CRAZY'
    width, height = (.169, .199) if top else (.145, .17)
    for i, ch in enumerate(word):
        for hole, commands in enumerate(letters[ch]):
            points = []
            for command in commands:
                u, v = command[-2:]
                if len(command) == 4:
                    p, q = points[-1]
                    a, b = command[:2]
                    for step in range(1, 10):
                        t = step/10
                        s = 1-t
                        points.append((s*s*p+2*s*t*a+t*t*u, s*s*q+2*s*t*b+t*t*v))
                points.append((u, v))
            path = []
            for u, v in points:
                x = width*((i-2)*1.075 + u*.01-.5)
                y = (.445 if top else .686) + .25*x*x - v*.01*height - .12*x
                path.append(((.50+x+.16*(.5-y)-(.019 if top else 0))*n, y*n))
            draw.polygon(path, fill=0 if hole else 255)
    return mask


def logo():
    n = 448
    x, y, r, a = grid(n)
    flare = np.sin(18*a-3.5*r)
    light = np.exp(-((x+.33)**2+(y+.42)**2)*2.9)
    face = (105, 0, 21)+light[:, :, None]*(140, 28, 19)
    face += ((flare > 0)*.6+flare*.4)[:, :, None]*(49, 13, 2)
    metal = gold(a)
    face[r > .855] = metal[r > .855]
    face[(r > .876) & (r < .927)] = (83, 23, 1)
    studs = np.hypot(r-.901, np.sin(24*a)/24)
    face[studs < .018] = (255, 247, 145)
    face += np.exp(-studs[:, :, None]*49)*(180, 123, 39)
    emblem = rgba(face, (.95-r)*204)
    for word, colours in [('CRAZY', ((255, 255, 202), (255, 233, 39), (255, 126, 0))),
                          ('WHEEL', ((255, 255, 255), (255, 255, 234), (255, 209, 145)))]:
        mask = lettering(word, n)
        outer = mask.filter(ImageFilter.MaxFilter(15))
        shadow = Image.new('L', mask.size)
        shadow.paste(outer, (1, 14))
        emblem.paste('#26021b', mask=shadow)
        emblem.paste('#651120', mask=outer)
        edge = mask.filter(ImageFilter.MaxFilter(5))
        emblem.paste('#fff09d', mask=edge)
        gradient_y = (y+1+.12*x-.11*x*x-(.485 if word == 'CRAZY' else 1.025))*2.58
        ink = rgba(gradient(gradient_y, *colours), np.ones_like(y))
        emblem.paste(ink, mask=mask)
    draw = ImageDraw.Draw(emblem)
    for px, py, size in [(.5, .174, .046), (.411, .191, .024), (.589, .155, .024), (.508, .791, .039)]:
        draw.polygon([((px+u*size)*n, (py+v*size)*n) for u, v in
                      [(0, 1), (.25, .25), (1, 0), (.25, -.25), (0, -1), (-.25, -.25), (-1, 0), (-.25, .25)]],
                     fill='#ffec9c')
    save('logo', emblem)


def provider():
    emblem = Image.new('RGBA', (688, 160))
    draw = ImageDraw.Draw(emblem)
    # The two ribbon ends meet at different depths in the folded D.
    draw.polygon([(30, 5), (67, 25), (43, 155), (3, 155)], fill='#f6f3ed')
    draw.polygon([(30, 5), (90, 5), (38, 55), (24, 41)], fill='#c5bebf')
    draw.polygon([(3, 155), (43, 155), (116, 102), (123, 68)], fill='#aca8ac')
    draw.polygon([(30, 5), (93, 5), (123, 16), (147, 37), (158, 68), (158, 91),
                  (141, 124), (119, 142), (87, 154), (3, 155), (94, 109), (106, 97),
                  (110, 83), (105, 66), (94, 56)], fill='white')
    font = ImageFont.truetype(str(TYPE), 72)
    for text, y in [('DEVOLUTION', 5), ('GAMES', 84)]:
        draw.text((186, y), text, font=font, fill='white', stroke_width=2, anchor='lt')
    shadow = Image.new('RGBA', emblem.size)
    shadow.putalpha(emblem.getchannel('A').filter(ImageFilter.GaussianBlur(5)).point(lambda v: v*.8))
    shadow.alpha_composite(emblem)
    save('provider', shadow)


if __name__ == '__main__':
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for i, (label, colour) in enumerate(CHIPS, 1):
        chip(i, label, colour)
    group()
    illumination()
    controls()
    logo()
    provider()
