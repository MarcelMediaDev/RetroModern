# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/clicker.py
#  Description: Models the Crazy Wheel spring housing and its independently pivoted clicker blade.
# ======================================================================================================================

from math import asin, atan2, cos, hypot, pi, sin, sqrt, tau

import bpy


PIVOT = (0, -.071, 2.690)
# Clear the outgoing pin before the following sector is centred.
TIP_DISTANCE = .140
TIP_RADIUS = .011
SHOULDER_X, SHOULDER_Z, SHOULDER_RADIUS = .041, .023, .018


def _part(label, rings, material, collection, origin, flat_from=None):
    # Each end loop winds anticlockwise when viewed from the last station.
    n = len(rings[0])
    points = [point for ring in rings for point in ring]
    faces = [tuple(reversed(range(n)))]
    for start in range(0, len(points) - n, n):
        for i in range(n):
            a, b = start + i, start + (i + 1) % n
            faces.append((a, b, b + n, a + n))
    faces.append(tuple(range(len(points) - n, len(points))))
    mesh = bpy.data.meshes.new("Clicker | " + label)
    mesh.from_pydata(points, [], faces)
    for face in mesh.polygons:
        face.use_smooth = face.loop_total == 4 and (flat_from is None or face.index <= n * flat_from)
    mesh.materials.append(material)
    mesh.update()
    obj = bpy.data.objects.new(mesh.name, mesh)
    obj.location = origin
    collection.objects.link(obj)
    return obj


def _blade():
    # Common external tangents join both shoulder arcs to the circular nose.
    span = TIP_DISTANCE + SHOULDER_Z
    angle = atan2(SHOULDER_X, span) + asin((SHOULDER_RADIUS - TIP_RADIUS) / hypot(SHOULDER_X, span))
    arcs = (
        (SHOULDER_X, SHOULDER_Z, SHOULDER_RADIUS, -angle, pi / 2, 8),
        (-SHOULDER_X, SHOULDER_Z, SHOULDER_RADIUS, pi / 2, pi + angle, 8),
        (0, -TIP_DISTANCE, TIP_RADIUS, pi + angle, tau - angle, 14),
    )
    # Roll the outside edge over a raised lip and down onto the inset face.
    rings = []
    for y, inset in (
        (.012, .004), (.011, .0015), (.008, 0), (-.007, 0),
        (-.010, .0009), (-.0115, .0024), (-.012, .004), (-.012, .005),
        (-.0114, .0064), (-.0095, .0076), (-.009, .0088),
    ):
        ring = []
        for x, z, radius, first, last, steps in arcs:
            r = radius - inset
            for i in range(steps + 1):
                a = first + (last - first) * i / steps
                ring.append((x + r * cos(a), y, z + r * sin(a)))
        rings.append(ring)
    return rings


def _sag(x):
    # Seat the saddle on the stationary 1.26 m radius bezel.
    return 1.260 - sqrt(1.260 ** 2 - x ** 2)


def _frame(y, width, height, radius, crown):
    ring = []
    for corner, (sx, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        cx, cz = sx * (width - radius), sz * (height - radius)
        for i in range(7):
            a = (corner + i / 6) * pi / 2
            x, z = cx + radius * cos(a), cz + radius * sin(a)
            ring.append((x, y, z + crown * (.008 - _sag(x))))
        if corner in (0, 2):
            for i in range(1, 16):
                x = cx * (1 - i / 8)
                ring.append((x, y, sz * height + crown * (.008 - _sag(x))))
    return ring


def _housing():
    # The outer casting follows the arc. The recess has a level floor for the guides.
    return [_frame(*station) for station in (
        (.048, .196, .044, .011, 1), (.046, .201, .049, .016, 1),
        (.042, .204, .052, .019, 1), (.038, .205, .053, .020, 1),
        (-.042, .205, .053, .020, 1), (-.048, .203, .051, .018, 1),
        (-.051, .200, .048, .015, 1), (-.052, .196, .044, .011, 1),
        (-.052, .130, .035, .014, 0), (-.052, .126, .034, .012, 0),
        (-.051, .123, .033, .011, 0),
        (-.048, .121, .031, .009, 0), (-.044, .120, .030, .008, 0),
        (-.010, .120, .030, .008, 0), (-.007, .119, .029, .007, 0),
        (-.006, .116, .026, .004, 0),
    )]


def _round(y, radius, sides=32):
    return [(radius * cos(tau * i / sides), y, radius * sin(tau * i / sides)) for i in range(sides)]


def _screw():
    # Integral washer, rounded head and a recessed six-sided socket.
    rings = [_round(y, r, 24) for y, r in (
        (.0003, .010), (-.0007, .010), (-.0014, .0094), (-.0014, .008),
        (-.0028, .008), (-.0038, .0075), (-.0043, .0066), (-.0043, .0048),
    )]
    for y, r in ((-.0043, .0036), (-.0038, .0031), (-.0018, .0031)):
        ring = []
        for i in range(24):
            a = tau * i / 24
            d = r / cos((i % 4 - 2) * tau / 24)
            ring.append((d * cos(a), y, d * sin(a)))
        rings.append(ring)
    return rings


def _guide(side):
    # Turned guide rod with a collar at each spring seat.
    profile = (
        (.021, .011), (.026, .017), (.029, .018), (.034, .018),
        (.035, .017), (.035, .008), (.098, .008), (.098, .019),
        (.099, .020), (.102, .020), (.103, .018), (.114, .018),
        (.118, .016), (.121, .011),
    )
    return [[(side * x, v, side * w) for v, _, w in _round(0, r, 24)] for x, r in profile]


def _spring(side):
    # Sweep the round wire normal to its helical path. The two coils have opposite hands.
    turns = 8
    steps = turns * 16
    radius, wire = .0137, .0031
    start, end = .0378, .0952
    pitch = (end - start) / (tau * turns)
    length = hypot(radius, pitch)
    rings = []
    for i in range(steps + 1):
        a = tau * turns * i / steps
        c, s = cos(a), sin(a)
        ring = []
        for j in range(8):
            b = tau * j / 8
            r = radius + wire * cos(b)
            offset = wire * sin(b) / length
            ring.append((side * (start + pitch * a) - radius * offset,
                         r * c - side * pitch * s * offset,
                         r * s + side * pitch * c * offset))
        rings.append(ring)
    return rings


def build(material, collection):
    """Return the blade at rest. Rotate its local Y axis to deflect it against a peg."""
    z = PIVOT[2]
    _part("Saddle", _housing(), material, collection, (0, 0, z))
    for side, label in ((-1, "L"), (1, "R")):
        x = side * .161
        for dz, row in ((.028, "Upper"), (-.012, "Lower")):
            _part(f"{row} screw {label}", _screw(), material, collection,
                  (x, -.052, z + dz - _sag(x)), flat_from=8)
        _part("Guide " + label, _guide(side), material, collection, (0, -.034, z))
        _part("Spring " + label, _spring(side), material, collection, (0, -.034, z))

    bearing = [_round(y, r) for y, r in (
        (-.005, .023), (-.008, .026), (-.050, .026), (-.054, .023),
        (-.055, .019), (-.055, .016), (-.059, .016),
    )]
    _part("Pivot bearing", bearing, material, collection, (0, 0, z))
    _part("Pivot screw", _screw(), material, collection, (0, -.080, z), flat_from=8)
    return _part("Blade", _blade(), material, collection, PIVOT)
