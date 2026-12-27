# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/hub.py
#  Description: Builds the stationary Crazy Wheel centre medallion and its two tiers of raised lettering.
# ======================================================================================================================

from math import cos, sin, tau

import bpy


def _mount(mesh, material, collection, slots):
    # Separate the inlays for finish tests. The saved maquette uses just one clay.
    for _ in range(slots):
        mesh.materials.append(material)
    obj = bpy.data.objects.new(mesh.name, mesh)
    obj.location.z = 1.385
    collection.objects.link(obj)


def _turned(name, profile, sides, centres, material, collection, slots):
    vertices, faces, finishes = [], [], []
    for x, z in centres:
        start = len(vertices)
        for radius, depth, finish in profile:
            base = len(vertices)
            for j in range(sides):
                angle = tau * j / sides
                lift = 0
                region = finish
                if finish is None:
                    # Broad alternating rays with a rolled crest on each bright stripe.
                    lift = .003 * radius / .4 * cos(20 * angle)
                    region = ((j + 3) // 6) % 2
                vertices.append((x + radius * cos(angle), -depth - lift, z + radius * sin(angle)))
                if base > start:
                    a, b = base + j, base + (j + 1) % sides
                    faces.append((a - sides, a, b, b - sides))
                    finishes.append(region)
        faces.append(tuple(range(start, start + sides)))
        faces.append(tuple(reversed(range(len(vertices) - sides, len(vertices)))))
        finishes.extend((0, profile[-1][2]))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    _mount(mesh, material, collection, slots)
    for face, finish in zip(mesh.polygons, finishes):
        face.material_index = finish
        face.use_smooth = face.loop_total == 4
    mesh.update()


def _medallion(material, collection):
    # Radius and depth in metres, followed by the slot for the incoming strip.
    bezel = [
        (.008, .042, 0), (.04, .042, None), (.20, .042, None), (.389, .042, None),
        (.4, .042, None), (.402, .049, 2), (.405, .053, 2), (.41, .053, 2),
        (.413, .05, 2), (.415, .047, 2), (.443, .047, 3), (.446, .054, 2),
        (.449, .057, 2), (.454, .058, 2), (.458, .056, 2), (.461, .051, 2),
        (.461, .012, 3), (.455, .005, 3),
    ]
    _turned("Hub | Spiral medallion", bezel, 240, [(0, 0)], material, collection, 4)
    stud = [
        (.002, .065, 0), (.006, .064, 0), (.009, .061, 0), (.010, .057, 0),
        (.010, .054, 0), (.012, .054, 1), (.013, .052, 1), (.013, .046, 1),
    ]
    centres = [(.429 * cos(tau * i / 48), .429 * sin(tau * i / 48)) for i in range(48)]
    _turned("Hub | Bulbs", stud, 16, centres, material, collection, 2)


# Hand-drawn signwriter's capitals on a 100-unit grid. Four coordinates specify a
# quadratic control and end point. The second contours punch out the R and A.
_GLYPHS = {
    'C': [[(96, 97), (94, 65), (76, 65), (72, 83, 57, 83), (35, 83, 35, 50),
           (35, 16, 58, 16), (75, 16, 78, 36), (98, 32), (94, -2, 54, -2),
           (9, -2, 5, 44), (-2, 50), (5, 56), (10, 102, 56, 102), (73, 102, 83, 94)]],
    'R': [[(1, 100), (58, 100), (97, 100, 97, 72), (97, 54, 74, 48),
           (87, 44, 89, 26), (91, 10, 99, 7), (97, -2), (66, -2, 62, 23),
           (59, 40, 44, 40), (40, 40), (40, 13), (49, 9), (49, 0), (1, 0),
           (1, 9), (10, 14), (10, 86), (1, 91)],
          [(40, 57), (50, 57), (68, 57, 68, 71), (68, 84, 50, 84), (40, 84)]],
    'A': [[(0, 0), (0, 10), (8, 14), (34, 86), (29, 92), (29, 100),
           (71, 100), (71, 92), (66, 86), (92, 14), (100, 10), (100, 0),
           (57, 0), (57, 10), (64, 14), (60, 26), (36, 26), (32, 14),
           (39, 10), (39, 0)], [(38, 43), (58, 43), (48, 75)]],
    'Z': [[(4, 100), (96, 100), (96, 85), (39, 17), (63, 17),
           (75, 17, 80, 36), (98, 36), (95, 0), (3, 0), (3, 15),
           (60, 83), (40, 83), (24, 83, 20, 67), (3, 67)]],
    'Y': [[(0, 100), (44, 100), (44, 91), (37, 87), (52, 60), (66, 87),
           (59, 91), (59, 100), (100, 100), (100, 91), (92, 86), (65, 40),
           (65, 15), (77, 10), (77, 0), (23, 0), (23, 10), (35, 15),
           (35, 40), (8, 86), (0, 91)]],
    'W': [[(0, 100), (32, 100), (32, 85), (27, 83), (35, 39), (46, 88),
           (57, 88), (67, 39), (74, 83), (69, 85), (69, 100), (100, 100),
           (100, 85), (94, 82), (78, 0), (58, 0), (50, 40), (42, 0),
           (22, 0), (6, 82), (0, 85)]],
    'H': [[(1, 100), (44, 100), (44, 85), (37, 83), (37, 61), (63, 61),
           (63, 83), (56, 85), (56, 100), (99, 100), (99, 85), (91, 83),
           (91, 17), (99, 15), (99, 0), (56, 0), (56, 15), (63, 17),
           (63, 40), (37, 40), (37, 17), (44, 15), (44, 0), (1, 0),
           (1, 15), (9, 17), (9, 83), (1, 85)]],
    'E': [[(2, 100), (96, 100), (96, 69), (78, 69), (74, 81), (39, 81),
           (39, 60), (69, 60), (69, 42), (39, 42), (39, 19), (75, 19),
           (79, 32), (97, 32), (97, 0), (2, 0), (2, 15), (11, 17),
           (11, 83), (2, 85)]],
    'L': [[(2, 100), (53, 100), (53, 85), (41, 82), (41, 20), (72, 20),
           (77, 39), (97, 39), (97, 0), (2, 0), (2, 15), (11, 17), (11, 83), (2, 85)]],
}


def _outline(commands):
    points = []
    for command in commands:
        if len(command) == 4:
            a, b = points[-1]
            u, v, x, z = command
            for i in range(1, 9):
                t = i / 9
                s = 1 - t
                points.append((s*s*a + 2*s*t*u + t*t*x, s*s*b + 2*s*t*v + t*t*z))
        points.append(command[-2:])
    return points


def _letters(word):
    main = word == 'CRAZY'
    widths = (138, 126, 136, 119, 134) if main else (122, 94, 85, 85, 83)
    gap = 12 if main else 14
    left = -(sum(widths) + 4 * gap) / 2
    for letter, width in zip(word, widths):
        for contour in _GLYPHS[letter]:
            path = []
            for u, v in _outline(contour):
                x = left + width * u / 100
                if main:
                    flare = (x / 350) ** 2
                    z = -12 - 91 * flare + v * (1.96 + .54 * flare)
                else:
                    z = -224 - 61 * (x / 260) ** 2 + 1.18 * v
                    x *= 1 + .0013 * (v - 50)
                path.append((x, z))
            yield path
        left += width + gap


def _flourishes():
    for side in (-1, 1):
        scroll = _outline([(29, -57), (321, -79, 323, -149), (323, -174, 297, -167),
                           (280, -160, 296, -143), (305, -118, 29, -65)])
        yield [(side * x, z) for x, z in scroll]
    for x, z, r in [(0, -59, 19), (0, 278, 49), (-90, 252, 29), (90, 252, 29)]:
        yield [(x + r * u, z + r * v) for u, v in
               [(0, 1), (.24, .23), (.8, 0), (.24, -.23), (0, -1), (-.24, -.23), (-.8, 0), (-.24, .23)]]


def _relief(name, paths, back, front, bevel, material, collection, *, face=False):
    # Work in millimetres until tessellation so Blender can resolve the small serifs.
    curve = bpy.data.curves.new(name, 'CURVE')
    curve.dimensions = '2D'
    curve.fill_mode = 'BOTH'
    curve.extrude = (front - back) / 2 - bevel
    curve.bevel_depth = bevel
    curve.bevel_resolution = 2
    for path in paths:
        spline = curve.splines.new('POLY')
        spline.points.add(len(path) - 1)
        for point, (x, z) in zip(spline.points, path):
            point.co = (x, z, 0, 1)
        spline.use_cyclic_u = True
    source = bpy.data.objects.new(name, curve)
    collection.objects.link(source)
    try:
        graph = bpy.context.evaluated_depsgraph_get()
        mesh = bpy.data.meshes.new_from_object(source.evaluated_get(graph))
    finally:
        bpy.data.objects.remove(source, do_unlink=True)
        bpy.data.curves.remove(curve)
    mesh.name = name
    _mount(mesh, material, collection, 2 if face else 1)
    if face:
        for polygon in mesh.polygons:
            polygon.material_index = 0 if polygon.normal.z > .99 else 1
    for vertex in mesh.vertices:
        x, z, lift = vertex.co
        vertex.co = (x / 1000, -((front + back) / 2 + lift) / 1000, z / 1000)
    mesh.update()


def build(material, collection):
    """Add fixed meshes facing -Y, with the wheel face at Y = 0."""
    _medallion(material, collection)
    _relief("Hub | Flourishes", _flourishes(), 37, 66, 1.6, material, collection)
    for word in ('CRAZY', 'WHEEL'):
        paths = list(_letters(word))
        shadow = [[(x + 4, z - 10) for x, z in path] for path in paths]
        _relief(f"Hub | {word} | Shadow", shadow, 35, 70, 2.4, material, collection)
        _relief(f"Hub | {word} | Face", paths, 65, 95, 3 if word == 'CRAZY' else 2,
                material, collection, face=True)
