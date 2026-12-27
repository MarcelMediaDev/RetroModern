# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/escarpment.py
#  Description: Fit broken slate beds and mossy outcrops to the existing jungle island boundaries.
# ======================================================================================================================

from math import cos, hypot, sin
from random import Random
import runpy


def build(root, emit):
    crowns = []
    rim = {}

    def collect(name, verts, faces, colour):
        if name != 'Moss crown':
            return
        points = [tuple(round(float(c), 6) for c in p) for p in verts]
        crowns.append(points)
        # Neighbouring cells wind opposite ways along their shared edge.
        # This leaves even the short edges at a hook tip sealed.
        for a, b in zip(points[-1:] + points[:-1], points):
            if (b, a) in rim:
                del rim[b, a]
            else:
                rim[a, b] = True

    runpy.run_path(str(root / 'groves.py'), dict(root=root, mesh=collect, cyl=lambda *args: None))
    assert rim and len({a for a, b in rim}) == len(rim)
    assert {a for a, b in rim} == {b for a, b in rim}

    def patch(tile, vertices, value, warmth=0.):
        rgb = (value * (1 + warmth), value, value * (1 - warmth))
        emit(tile, vertices, [tuple(range(len(vertices)))], rgb)

    for top in crowns:
        x, y, z = top[0]
        exposure = .95 + .09*sin(x*.61 - y*.41) + .11*cos(y*.45 + x*.36)
        wet = sin(x*.38 + y*.21) + .44*cos(y*.7 - x*.23)
        patch(3 if wet > .77 else 2, top, exposure, .08*wet)

    def profile(p):
        # The same ledge displacement on either side of a joint keeps the
        # surface continuous. Preserve both the planting height and ground contact.
        x, y, h = p
        dx, dy = .14*cos(.84*x + .23*y), .13*sin(.81*y - .52*x)
        split = .41 + .09*cos(.83*x + .62*y)
        lip = .84 + .09*sin(1.76*y - .73*x)
        return [(x, y, -.29), (x+dx, y+dy, h*split),
                (x+dx*.61, y+dy*.61, h*(split+.08)),
                (x-dx*.58, y-dy*.58, h*lip), p]

    rng = Random(7803)
    for a, b in rim:
        left, right = profile(a), profile(b)
        x, y, h = a
        vein = sin(.64*x + .29*y) + .37*cos(y*1.21 - x*.65)
        light = .87 + .11*vein + rng.uniform(-.06, .06)
        for j, (tile, value) in enumerate(((0, .78), (0, .43), (1, .93), (2, .88))):
            patch(tile, [left[j], right[j], right[j+1], left[j+1]], light*value, vein*.07)

        # Split the long flat stretches with irregular prisms of weathered
        # stone. Their backs end inside the bank. Their toes stay within the
        # 44 cm setback used by the original marching contour.
        dx, dy = b[0]-x, b[1]-y
        width = hypot(dx, dy)
        if width < .85 or abs(x)+abs(y) > 96 or rng.random() > .57:
            continue
        tx, ty = dx/width, dy/width
        height = rng.uniform(.57, 1.16) * (h+b[2])*.5
        depth = rng.uniform(.31, .425)
        shoulder = rng.uniform(.35, .48)
        tilt = rng.uniform(-.14, .14)
        divide = rng.uniform(.31, .58)
        moss = rng.random() < .63
        # Fan the front facets around a chisel point, with an inset at the
        # bedding plane and an asymmetric bevel at the crown.
        shape = [(-1., -.65), (-.87, rng.uniform(.42, .78)),
                 (rng.uniform(-.42, .39), 1.), (.84, rng.uniform(.41, .79)), (1., -.65)]

        def ring(z, scale, reach):
            row = []
            for u, v in shape:
                along = width * (.5 + u*scale*shoulder)
                out = depth * (v*reach if v > 0 else v)
                row.append((x+tx*along+ty*out, y+ty*along-tx*out, z*height*(1+u*tilt)))
            return row

        floor = ring(-.37, 1, 1)
        for levels, tile, value in [
            ((divide, .96, .78), 0, .97),
            ((divide+.065, 1, .96), 0, .53),
            ((.87, .86, .89), 1, 1.13),
            ((1., .64, .56), 2 if moss else 1, 1.29),
        ]:
            ledge = ring(*levels)
            for i in range(4):
                patch(tile, [floor[i], floor[i+1], ledge[i+1], ledge[i]],
                      value*light*(1.04 if i in (1, 2) else .86), vein*.065)
            floor = ledge
        patch(2 if moss else 1, floor, 1.23*light, .07*vein)

