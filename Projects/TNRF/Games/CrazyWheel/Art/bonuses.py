# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/bonuses.py
#  Description: Builds the four raised white bonus emblems on the Crazy Wheel clay rotor.
# ======================================================================================================================

from math import cos, sin, tau

import bpy


def _oval(x, z, rx, rz, count=24):
    return [(x + rx * cos(tau * i / count), z + rz * sin(tau * i / count)) for i in range(count)]


def _payday(raise_shape):
    # Curved lower edges separate the coins even at a shallow viewing angle.
    for x, bottom, height, depth in ((-17, -32, 5, 6), (21, -44, 3, 12)):
        for i in range(height):
            z = bottom + 16 * i
            rim = [(x + 29 * cos(tau * j / 24), z + 10 * sin(tau * j / 24)) for j in range(12, 25)]
            raise_shape(rim + [(x + 29, z + 14), (x - 29, z + 14)], 0, depth + 0.6 * i, i % 2)
        raise_shape(_oval(x, z + 14, 29, 10), 0, depth + 3, 2)

    # A face-on token leans against the two stacks.
    raise_shape(_oval(-22, -29, 27, 27), 0, 15)
    raise_shape(_oval(-22, -29, 21, 21), 14, 17, 1)
    raise_shape([(-22, -13), (-17, -24), (-7, -29), (-17, -34),
                 (-22, -45), (-27, -34), (-37, -29), (-27, -24)], 16, 20, 3)


def _pink_slip(raise_shape):
    raise_shape([(-48, -40), (48, -40), (48, 40), (-48, 40)], 0, 6)
    raise_shape([(-47, -39), (0, 6), (47, -39)], 5, 9, 1)
    raise_shape([(-48, 40), (48, 40), (4, -10), (-4, -10)], 5, 13, 2)
    raise_shape(_oval(0, -6, 13, 13), 8, 17, 3)
    raise_shape(_oval(0, -6, 6, 6, 16), 16, 20, 1)


def _vault(raise_shape):
    raise_shape(_oval(0, 0, 50, 50, 40), 0, 7)
    raise_shape(_oval(0, 0, 38, 38, 32), 6, 10, 1)
    for i in range(8):
        a = tau * i / 8
        raise_shape(_oval(44 * cos(a), 44 * sin(a), 3, 3, 8), 6, 10, 2)

    for i in range(5):
        a = tau * i / 5
        bar = [(-4, 6), (4, 6), (4, 28), (3, 35), (-3, 35), (-4, 28)]
        raise_shape([(x * cos(a) - z * sin(a), x * sin(a) + z * cos(a)) for x, z in bar], 9, 15, 2)
    raise_shape(_oval(0, 0, 14, 14), 9, 17, 3)
    raise_shape(_oval(0, 0, 8, 8, 16), 16, 20, 2)


def _blast_off(raise_shape):
    # Compact silhouette so the window and fins stay readable at numeral height.
    raise_shape([(-11, -24), (-13, -39), (-7, -35), (0, -50),
                 (7, -35), (13, -39), (11, -24)], 0, 6)
    raise_shape([(-6, -25), (0, -40), (6, -25)], 5, 10, 1)
    raise_shape([(-16, -27), (16, -27), (13, -15), (-13, -15)], 0, 11, 3)
    for side in (-1, 1):
        fin = [(16, 9), (29, 1), (37, -12), (39, -32), (25, -21), (12, -17)]
        raise_shape([(side * x, z) for x, z in fin], 0, 8, 2)
    half = [(15, -19), (21, 0), (21, 12), (18, 24), (11, 37), (0, 50)]
    raise_shape(half + [(-x, z) for x, z in reversed(half[:-1])], 0, 12, 1)
    raise_shape([(-17, 26), (17, 26), (11, 37), (0, 50), (-11, 37)], 11, 15, 2)
    raise_shape(_oval(0, 9, 12, 12), 11, 16)
    raise_shape(_oval(0, 9, 8, 8), 15, 20, 3)
    raise_shape([(-4, -19), (0, -30), (4, -19), (0, -5)], 9, 18, 2)


def build(kind, material):
    """Return the emblem in the same face plane and depth axis as the numeral meshes."""
    vertices, faces, inlays = [], [], []

    def raise_shape(outline, back, front, finish=0):
        edges = list(zip(outline, outline[1:] + outline[:1]))
        if sum(x * v - z * u for (x, z), (u, v) in edges) < 0:
            outline = outline[::-1]
        n = len(outline)
        inlays.extend([finish] * (n + 2))
        start = len(vertices)
        for depth in (back, front):
            vertices.extend((x, z, depth) for x, z in outline)
        faces.append(tuple(reversed(range(start, start + n))))
        faces.append(tuple(range(start + n, start + 2 * n)))
        for i in range(n):
            a, b = start + i, start + (i + 1) % n
            faces.append((a, b, b + n, a + n))

    builders = {"Payday": _payday, "Pink Slip": _pink_slip, "The Vault": _vault, "Blast Off": _blast_off}
    builders[kind](raise_shape)
    mesh = bpy.data.meshes.new(kind)
    mesh.from_pydata(vertices, [], faces)
    for _ in range(4):
        mesh.materials.append(material)
    for polygon, finish in zip(mesh.polygons, inlays, strict=True):
        polygon.material_index = finish
    mesh.update()
    return mesh
