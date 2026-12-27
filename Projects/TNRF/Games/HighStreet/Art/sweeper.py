# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/sweeper.py
#  Description: Build the two-wheeled borough siege sweeper with its own rotary broom and armoured driver.
# ======================================================================================================================

import bpy
from math import sin, cos, pi, tau
from mathutils import Vector

enamel, shadow, glint = ('12bdc9', '14315b', '77ffff') if team == 'Teal' else ('f24147', '631936', 'ff9584')
ink, iron, steel, chrome = '111728', '324055', '8096a3', 'deeaf5'
bronze, gold, sun = '94552d', 'edac41', 'ffe291'
wood, oak, hi, safety = '57332b', 'a95c29', 'ff8519', 'ffe73d'
pivots = {'Body': (0, 0, .55), 'LegL': (.76, .25, .56), 'LegR': (-.76, .25, .56),
          'Arm': (0, -.81, .25)}
part = 'Body'


def loft(name, rings, colors):
    size = len(rings[0])
    faces = [tuple(reversed(range(size)))]
    tones = [colors[0]]
    for row, _ in enumerate(rings[1:]):
        for j in range(size):
            a, b = row * size + j, row * size + (j + 1) % size
            faces.append((a, b, b + size, a + size))
            tones.append(colors[row % len(colors)])
    faces.append(tuple(range((len(rings) - 1) * size, len(rings) * size)))
    tones.append(colors[-1])
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([v for ring in rings for v in ring], [], faces)
    slots = {}
    for color in dict.fromkeys(tones):
        mat = bpy.data.materials.get(color) or bpy.data.materials.new(color)
        mat.diffuse_color = tuple((k / 255) ** 2.2 for k in bytes.fromhex(color)) + (1,)
        slots[color] = len(mesh.materials)
        mesh.materials.append(mat)
    for face, color in zip(mesh.polygons, tones):
        face.material_index = slots[color]
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    obj['part'], obj['pivot'] = part, pivots[part]
    scene.collection.objects.link(obj)


def lathe(name, pos, axis, profile, colors, n=10):
    w = Vector(axis).normalized()
    u = w.orthogonal().normalized()
    v = w.cross(u)
    rim = [cos(i * tau / n) * u + sin(i * tau / n) * v for i in range(n)]
    loft(name, [[Vector(pos) + t * w + r * p for p in rim] for t, r in profile], colors)


def shell(name, rows, colors, n=8):
    loft(name, [[(x + rx * sin(t), y - ry * cos(t), z) for t in
                 [(i + .5) * tau / n for i in range(n)]] for x, y, z, rx, ry in rows], colors)


shell('Enamel ash hopper', [(0, .09, .36, .54, .76), (0, .08, .48, .68, .85),
      (0, .12, .88, .73, .88), (0, .12, .95, .75, .9), (0, .12, 1, .62, .76)],
      [iron, shadow, gold, enamel])
for sign, part in [(-1, 'LegR'), (1, 'LegL')]:
    pivot = pivots[part]
    axle = sign, 0, 0
    lathe('Iron tyre', pivot, axle, [(-.12, .51), (-.09, .56), (.08, .56), (.125, .51),
          (.125, .455), (.09, .415)], [iron, ink, iron, gold, bronze], 12)
    for j in range(6):
        t = tau * j / 6
        lathe('Oak spoke', (sign * .87, .25, .56), (0, sin(t), cos(t)), [(.12, .056), (.435, .077)], [oak], 4)
    lathe('Hub boss', pivot, axle, [(.08, .215), (.155, .195), (.175, .14), (.212, .105)],
          [shadow, enamel, gold], 8)

part = 'Arm'
lathe('Broom crown', pivots[part], (0, 0, 1), [(-.03, .63), (.04, .65), (.08, .62),
      (.15, .36), (.24, .27), (.28, .16)], [ink, gold, enamel, shadow, gold], 12)
for j in range(16):
    a = j * tau / 16
    p = (.495 * sin(a), -.81 - .495 * cos(a), .255)
    axis = sin(a + .34), -cos(a + .34), -.68
    lathe('Broom tuft', p, axis, [(0, .118), (.31, .151)], [iron if j % 2 else ink], 5)
part = 'Body'
lathe('Drive shaft', (0, -.81, .42), (0, .39, .31), [(0, .14), (.57, .17)], [bronze], 6)


# A little watchman leaning over the tiller. His safety stripes wrap all the way round.
shell('Reflective tabard', [(.135, .21, .94, .32, .25), (.135, .20, 1.09, .365, .31),
      (.135, .18, 1.165, .38, .315), (.135, .155, 1.38, .405, .33),
      (.135, .14, 1.445, .3, .26)], [hi, chrome, safety, shadow])
shell('Gorget', [(.135, .125, 1.35, .3, .285), (.135, .115, 1.43, .374, .31),
      (.135, .09, 1.52, .33, .31)], [bronze, steel])
shell('Sallet', [(.135, .09, 1.47, .28, .29), (.135, .075, 1.54, .354, .39),
      (.135, .075, 1.735, .374, .395), (.135, .075, 1.81, .36, .36)], [iron, ink, steel])
for sign in (-1, 1):
    x = .135 + sign * .106
    lathe('Lantern eye', (x, -.291, 1.633), (0, -1, 0), [(0, .056), (.035, .049)], [sun], 5)
    lathe('Ear guard', (.135 + sign * .31, .078, 1.63), (sign, 0, 0),
          [(0, .117), (.064, .106), (.085, .074)], [shadow, gold], 6)
shell('Borough hard hat', [(.135, .02, 1.72, .453, .506), (.135, .02, 1.784, .464, .517),
      (.135, .065, 1.82, .414, .42), (.135, .076, 1.972, .354, .361),
      (.135, .086, 2.069, .209, .216)], [bronze, safety, hi, 'ffaf1e'], 10)
lathe('Crown rib', (.135, .086, 1.98), (0, -1, 0), [(-.29, .055), (-.12, .14),
      (.15, .14), (.315, .062)], [hi, safety, hi], 5)
lathe('Guild seal', (.135, -.306, 1.88), (0, -1, 0), [(0, .097), (.027, .076)], [enamel], 6)
lathe('Tiller', (-.21, -.336, 1.197), (1, 0, 0), [(0, .04), (.70, .04)], [wood], 5)
lathe('Steering column', (.135, -.336, .967), (0, 0, 1), [(0, .061), (.23, .048)], [bronze], 6)
for sign in (-1, 1):
    x = .135 + sign * .33
    lathe('Sleeve', (x, .18, 1.286), (-sign * .12, -1, -.18),
          [(0, .154), (.195, .135), (.26, .153), (.433, .111)], [enamel, gold, iron], 6)
    lathe('Gauntlet', (x - sign * .06, -.241, 1.21), (0, -1, 0),
          [(0, .126), (.146, .118), (.189, .077)], [wood, bronze], 6)


# Left-hand culverin, with a recessed black muzzle and brass retaining bands.
lathe('Bolt cradle', (-.512, -.02, .935), (0, 0, 1), [(0, .197), (.275, .147)], [bronze], 6)
lathe('Pothole mortar', (-.516, .452, 1.16), (0, -1, .195),
      [(0, .138), (.097, .221), (.212, .224), (.26, .20), (.713, .166), (.769, .175),
       (1.053, .153), (1.105, .201), (1.22, .202), (1.24, .136), (1.13, .134)],
      [bronze, gold, iron, enamel, gold, iron, bronze, gold, sun, ink], 8)
lathe('Breech rivet', (-.70, .1, 1.215), (-1, 0, 0), [(0, .082), (.048, .058)], [gold], 6)
for sign in (-1, 1):
    # Shielded mudguards over the wheels leave the hubs and oak spokes exposed.
    x = sign * .785
    shell('Wheel arch', [(x, .25, 1.082, .182, .438), (x, .25, 1.162, .2, .46),
          (x, .25, 1.212, .174, .39)], [gold, enamel], 6)
    shell('Quarter shield', [(sign * .399, -.485, .812, .157, .144),
          (sign * .411, -.492, .915, .239, .171), (sign * .445, -.428, 1.061, .22, .159)],
          [gold, enamel], 5)

# Sweeper gearbox, enamel badge and warning beacon above the rear collection bin.
lathe('Gearbox', (0, -.77, .5), (0, 0, 1), [(0, .158), (.143, .212), (.21, .195),
      (.27, .123)], [iron, gold, enamel], 8)
lathe('Gearbox bolt', (0, -.77, .745), (0, 0, 1), [(0, .087), (.074, .08)], [sun], 6)
shell('Rear stowage', [(0, .777, .66, .561, .243), (0, .764, 1.119, .603, .235),
      (0, .764, 1.182, .608, .239), (0, .749, 1.264, .477, .142)],
      [enamel, gold, shadow])
lathe('Flashing lantern', (.42, .724, 1.208), (0, 0, 1), [(0, .136), (.095, .145),
      (.135, .106), (.302, .092), (.355, .055)], [iron, gold, 'ff641b', safety], 6)

