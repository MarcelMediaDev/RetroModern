# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/figures.py
#  Description: Draws the raised wood type numerals for the Crazy Wheel tickets.
# ======================================================================================================================

import bpy


# The pen travels counterclockwise on a 100-unit cap height. Pairs end straight
# strokes. The longer entries give two cubic handles and the stroke endpoint.
_STROKES = {
    1: (
        (0, 0), (48, 0), (48, 11),
        (38, 12, 36, 14, 36, 23), (36, 100), (21, 100),
        (17, 93, 11, 89, 0, 87), (0, 76), (13, 76), (13, 23),
        (13, 14, 11, 12, 0, 11),
    ),
    2: (
        (0, 0), (59, 0), (62, 32), (51, 32),
        (49, 23, 47, 21, 40, 21), (20, 21),
        (26, 36, 61, 42, 61, 73),
        (61, 90, 49, 100, 31, 100),
        (13, 100, 1, 89, 1, 74),
        (1, 65, 6, 59, 14, 59),
        (21, 59, 26, 64, 26, 71),
        (26, 77, 22, 81, 16, 81),
        (18, 86, 22, 89, 28, 89),
        (35, 89, 38, 83, 38, 73),
        (38, 51, 0, 38, 0, 9),
    ),
    5: (
        (29, 0),
        (49, 0, 62, 13, 62, 34),
        (62, 53, 52, 64, 36, 64),
        (29, 64, 24, 62, 19, 59), (21, 79), (54, 79), (60, 100),
        (7, 100), (3, 46), (14, 42),
        (18, 48, 22, 51, 27, 51),
        (35, 51, 39, 45, 39, 32),
        (39, 17, 35, 11, 27, 11),
        (21, 11, 17, 14, 15, 19),
        (21, 19, 25, 23, 25, 29),
        (25, 36, 20, 40, 13, 40),
        (5, 40, 0, 34, 0, 26),
        (0, 11, 12, 0, 29, 0),
    ),
}


def _draw(strokes):
    points = [strokes[0]]
    for stroke in strokes[1:]:
        if len(stroke) == 2:
            points.append(stroke)
            continue
        x, y = points[-1]
        a, b, c, d, u, v = stroke
        for i in range(1, 9):
            t = i / 8
            s = 1 - t
            points.append((s**3*x + 3*s*s*t*a + 3*s*t*t*c + t**3*u,
                           s**3*y + 3*s*s*t*b + 3*s*t*t*d + t**3*v))
    if points[-1] == points[0]:
        points.pop()
    return points


def build(label, material):
    """Return one unmounted relief for wheel.fit_label to size and orient."""
    vertices, faces = [], []

    def raise_loop(points):
        base = len(vertices)
        n = len(points)
        for z in (0, 1):
            vertices.extend((x, y, z) for x, y in points)
        for i in range(n):
            a, b = base + i, base + (i + 1) % n
            faces.append((a, b, b + n, a + n))
        return base

    points = _draw(_STROKES[1 if label == 10 else label])
    if label == 10:
        points = [(x * 42 / 48, y) for x, y in points]
    raise_loop(points)
    n = len(points)
    faces.extend((tuple(reversed(range(n))), tuple(range(n, 2 * n))))

    if label == 10:
        # Match the two contours station for station so the counter stays
        # open and the bevel runs continuously around both lips of the zero.
        outer = _draw(((78, 0), (99, 0, 107, 16, 107, 50), (107, 84, 99, 100, 78, 100),
                       (57, 100, 49, 84, 49, 50), (49, 16, 57, 0, 78, 0)))
        inner = _draw(((78, 12), (86, 12, 86, 23, 86, 50), (86, 77, 86, 88, 78, 88),
                       (70, 88, 70, 77, 70, 50), (70, 23, 70, 12, 78, 12)))
        rim = raise_loop(outer)
        hole = raise_loop(inner[::-1])
        n = len(outer)
        for i in range(n):
            j = (i + 1) % n
            quad = (rim + i, rim + j, hole + n - 1 - j, hole + n - 1 - i)
            faces.extend((quad[::-1], tuple(index + n for index in quad)))

    mesh = bpy.data.meshes.new("Numeral " + str(label))
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(material)
    mesh.update()
    return mesh
