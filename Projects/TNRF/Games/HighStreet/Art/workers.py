# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/workers.py
#  Description: Build the road crew and parking patrol as four rigid meshes with world-space pivots.
# ======================================================================================================================

import bpy
from math import sin, cos, tau
from mathutils import Vector

road = role == "Melee"
coat, shade, light = (("12bdc9", "113559", "74ffff") if team == "Teal"
                      else ("f24147", "641933", "ff9672"))
gold, brass, orange, tape = "ffca58", "b76a24", "ff7513", "fff5cb"
steel, iron, ink, leather = "9caecd", "455273", "0a1020", "5c3531"
pivots = dict(Body=(0, 0, .49), LegL=(.16, 0, .48), LegR=(-.16, 0, .48), Arm=(-.33, 0, .91))
parts = {name: ([], [], []) for name in pivots}


def loft(rings, *tones):
    verts, faces, colors = parts[part]
    start = len(verts)
    n = len(rings[0])
    for ring in rings:
        verts.extend(ring)
    faces.append(tuple(reversed(range(start, start + n))))
    colors.append(tones[0])
    for j in range(len(rings) - 1):
        for i in range(n):
            a, b = start + i, start + (i + 1) % n
            faces.append((a, b, b + n, a + n))
            colors.append(tones[j % len(tones)])
        start += n
    faces.append(tuple(range(start, start + n)))
    colors.append(tones[-1])


def form(x, y, n, rows, *tones):
    loft([[(x + w*sin(tau*i/n), y - d*cos(tau*i/n), z) for i in range(n)]
          for z, w, d in rows], *tones)


def rod(a, b, r, color, end=None, n=6):
    a, b = Vector(a), Vector(b)
    w = (b - a).normalized()
    u = w.orthogonal().normalized()
    v = w.cross(u)
    loft([[p + radius*(cos(tau*i/n)*u + sin(tau*i/n)*v) for i in range(n)]
          for p, radius in [(a, r), (b, end if end is not None else r)]], color)


for side, part in [(-1, "LegR"), (1, "LegL")]:
    x = side*.16
    form(x, -.063, 6, [(0, .15, .20), (.06, .158, .215), (.145, .15, .206),
                       (.22, .123, .13)], ink, leather, iron)
    form(x, 0, 6, [(.12, .115, .12), (.28, .142, .155), (.314, .15, .16),
                   (.53, .124, .13)], shade, gold, iron)

part = "Body"
form(0, 0, 10, [(.32, .32, .27), (.37, .34, .29), (.51, .311, .273),
                (.60, .324, .28), (.715, .342, .298), (.775, .34, .295),
                (.96, .32, .26), (1.02, .25, .236)], gold, coat, leather, orange, tape, orange, shade)
form(0, -.055, 10, [(.92, .25, .23), (1.08, .326, .308), (1.36, .346, .32),
                     (1.48, .23, .24)], shade, ink, iron)
for side in (-1, 1):
    x = .114 * side
    rod((x, -.344, 1.197), (x, -.367, 1.191), .052, gold, .045)
    part = "Arm" if side < 0 else "Body"
    x = .368*side
    rod((x, 0, .93), (x*1.14, -.07, .66), .126, shade, .109)
    rod((x*1.14, -.07, .66), (x*1.19, -.344, .74), .12, iron, .086)
    form(x*1.19, -.35, 6, [(.63, .077, .087), (.715, .122, .127), (.83, .094, .088)], leather, brass)
    form(x, 0, 8, [(.802, .177, .212), (.853, .19, .225), (1.013, .154, .18),
                   (1.05, .083, .106)], gold, coat, light)
    part = "Body"

def block(x, y, z, a, b, h, color):
    loft([[(x-a, y-b, t), (x+a, y-b, t), (x+a, y+b, t), (x-a, y+b, t)]
          for t in (z-h, z+h)], color)


block(0, -.278, .554, .089, .022, .068, gold)
block(0, -.305, .554, .046, .011, .032, leather)
for s in (-1, 1):
    rod((s*.146, -.265, .715), (s*.161, -.212, .952), .037, tape, n=4)
    rod((s*.146, .265, .715), (s*.161, .212, .952), .037, tape, n=4)

if road:
    # Rolled hard-hat brim and protective centre rib.
    form(0, -.06, 12, [(1.296, .39, .425), (1.35, .425, .45), (1.389, .342, .357),
                       (1.56, .302, .311), (1.65, .197, .218)], brass, gold, coat, light)
    loft([[(-.056, y, z), (.056, y, z), (.056, y, z+.077), (-.056, y, z+.077)]
          for y, z in [(-.404, 1.34), (-.344, 1.536), (-.204, 1.633), (.088, 1.633),
                       (.227, 1.536), (.289, 1.34)]][::-1], orange, gold, orange, gold, orange)
    # A buckler made from a No Entry sign.
    x, z = .399, .764
    for y, r, color in [(-.402, .349, shade), (-.457, .36, gold), (-.477, .324, tape),
                        (-.492, .289, "d52a25")]:
        rod((x, y+.065, z), (x, y, z), r, color, n=12)
    block(x, -.497, z, .233, .013, .059, tape)

    part = "Arm"
    # The spade is held blade-up. A brass socket joins the shaft to the blade.
    rod((-.385, -.323, .297), (-.5, -.392, 1.129), .045, leather)
    rod((-.486, -.38, 1.024), (-.517, -.399, 1.252), .068, brass)
    for s in (-1, 1):
        rod((-.39, -.33, .36), (-.381+s*.084, -.322, .211), .022, gold, n=5)
    rod((-.49, -.32, .211), (-.272, -.32, .211), .038, leather)
    loft([[(x-w, -.41, z), (x, -.469, z), (x+w, -.41, z), (x, -.369, z)]
          for z, x, w in [(1.116, -.5, .076), (1.178, -.514, .178),
                          (1.427, -.554, .189), (1.47, -.561, .187)]], iron, steel, tape)
    rod((-.5, -.47, 1.129), (-.54, -.47, 1.32), .029, iron, .006, 4)
else:
    # The parking patrol doubles as temporary traffic management.
    form(0, -.06, 10, [(1.281, .394, .438), (1.336, .451, .46),
                       (1.396, .34, .34), (1.494, .267, .264), (1.61, .18, .178),
                       (1.755, .071, .07), (1.791, .067, .065)],
         gold, coat, shade, tape, orange, gold)
    # Citation pad with a clip, a typed line and a red wax seal.
    block(.433, -.435, .792, .154, .033, .214, leather)
    block(.433, -.478, .792, .132, .014, .189, tape)
    block(.433, -.50, .972, .073, .014, .039, brass)
    for i in range(3):
        block(.433, -.495, .889-.05*i, .085, .006, .01, iron)
    rod((.488, -.497, .683), (.488, -.519, .683), .049, "e7342b", n=8)

    # Rolled fines in a leather tube strapped to the back.
    form(.087, .311, 8, [(.429, .144, .12), (.486, .154, .145),
                         (.956, .168, .151), (1.012, .174, .157)], brass, leather, gold)
    for i in (-1, 0, 1):
        x = .087+i*.091
        end = (x+i*.07, .392, 1.309-abs(i)*.131)
        rod((x, .319, .96), end, .049, tape, .06)
        rod((x+i*.048, .369, end[2]-.084), (x+i*.065, .381, end[2]-.048), .063, coat)

    part = "Arm"
    # Compact crossbow. Bow limbs flare outward then sweep back to the string.
    x = -.455
    block(x, -.368, .84, .076, .329, .062, leather)
    block(x, -.612, .846, .118, .068, .065, brass)
    block(x, -.236, .872, .089, .031, .072, steel)
    for s in (-1, 1):
        tip = (x+s*.345, -.453, .852)
        elbow = (x+s*.217, -.614, .85)
        rod((x, -.595, .85), elbow, .076, coat, .062)
        rod(elbow, tip, .063, shade, .035)
        rod((tip[0], tip[1], .803), (tip[0], tip[1], .894), .042, gold)
        rod(tip, (x, -.233, .92), .009, tape, n=4)
    rod((x, -.231, .923), (x, -.778, .923), .037, tape)
    rod((x, -.763, .923), (x, -.938, .923), .083, light, .003)
    rod((x, -.744, .923), (x, -.785, .923), .085, gold)

for part, (verts, faces, colors) in parts.items():
    name = f"{team} {role} {part}"
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    ids = {}
    for c in dict.fromkeys(colors):
        mat = bpy.data.materials.get(c) or bpy.data.materials.new(c)
        mat.diffuse_color = tuple((k / 255)**2.2 for k in bytes.fromhex(c)) + (1,)
        ids[c] = len(mesh.materials)
        mesh.materials.append(mat)
    for poly, c in zip(mesh.polygons, colors):
        poly.material_index = ids[c]
    mesh.update()
    ob = bpy.data.objects.new(name, mesh)
    ob["part"], ob["pivot"] = part, pivots[part]
    scene.collection.objects.link(ob)
