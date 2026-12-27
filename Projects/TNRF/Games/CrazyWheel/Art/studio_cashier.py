# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_cashier.py
#  Description: Model the flared Vault cabinet behind the left side of the Crazy Wheel studio.
# ======================================================================================================================

from math import cos, pi, sin, tau

import bpy

import bonuses


def _frame(width, height, radius, bow=0, rows=1):
    # Counterclockwise in XZ, seen from the camera. Bend the long edges into the waist.
    points = []
    for corner, (sx, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        x, z = sx*(width/2-radius), sz*(height/2-radius)
        for j in range(9):
            a = (corner+j/8)*pi/2
            points.append((x+radius*cos(a), z+radius*sin(a)))
        if corner in (1, 3):
            points.extend((sx*width/2, z*(1-2*j/rows)) for j in range(1, rows))
    return [(x*(1-bow*cos(pi*z/height)**2), z) for x, z in points]


def _shell(name, sections, clay, hollow=False):
    # Each section is a distance from camera and a matching contour. The open throat
    # of the moulding runs back to the prize board, with a continuous rear flange.
    vertices = [(x, depth, z) for depth, outline in sections for x, z in outline]
    n = len(sections[0][1])
    faces = []
    for row in range(len(sections) if hollow else len(sections)-1):
        start = n*row
        step = (start+n) % len(vertices)
        for i in range(n):
            j = (i+1) % n
            faces.append((start+i, start+j, step+j, step+i))
    if not hollow:
        faces.append(tuple(reversed(range(n))))
        faces.append(tuple(range(len(vertices)-n, len(vertices))))
    mesh = bpy.data.meshes.new("Vault | "+name)
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(clay)
    mesh.update()
    return mesh


def _case(clay):
    # A returned outer lip, flat field for the lamps and a second light-catching
    # bead on the inside edge. Keep the outer and inner profiles in one casting.
    sections = [
        (y, _frame(1.368-2*d, 2.28-2*d, .17-d, .316, 36))
        for y, d in ((1.45,.027), (1.442,.009), (1.425,0), (1.208,0),
                     (1.18,.008), (1.157,.025), (1.151,.046), (1.158,.069),
                     (1.174,.082), (1.187,.086), (1.192,.097))
    ]
    sections.extend(
        (y, [(x, z-.077) for x, z in _frame(.61+2*d, 1.79+2*d, .055+d, rows=36)])
        for y, d in ((1.192,.045), (1.179,.036), (1.175,.023), (1.179,.013),
                     (1.192,.003), (1.206,0), (1.424,0), (1.45,.016))
    )
    return _shell("Rolled surround", sections, clay, hollow=True)


def _boss(clay):
    sections = []
    for y, radius in ((.003,.072), (-.011,.08), (-.021,.078), (-.029,.071),
                      (-.029,.062), (-.022,.056)):
        sections.append((y, [(radius*cos(tau*i/32), radius*sin(tau*i/32)) for i in range(32)]))
    return _shell("Star socket", sections, clay)


def _star(clay):
    outline = []
    for i in range(10):
        a = pi/2+tau*i/10
        radius = .051 if i%2 == 0 else .023
        outline.append((radius*cos(a), radius*sin(a)))
    # Ridge lines between the five points catch the softbox from the wide camera.
    star = _shell("Cut star", [(.002, outline), (-.009, outline),
                              (-.026, [(x*.18, z*.18) for x, z in outline])], clay)
    return star


def build(collection, clay):
    def mount(label, data, x, y, z, scale=1):
        item = bpy.data.objects.new("Vault | "+label, data)
        item.location = (-1.335+x, y, z)
        item.scale = (scale, scale, scale)
        collection.objects.link(item)
        return item

    def plate(label, w, h, r, depth, roll):
        return _shell(label, [(y, _frame(w-2*d, h-2*d, r-d)) for y, d in
                              ((depth,0), (roll,0), (.26*roll,.31*roll), (0,roll))], clay)

    mount("Hourglass casting", _case(clay), 0, 0, 1.21)
    socket, star = _boss(clay), _star(clay)
    lens = plate("Belt lens", .208, .048, .021, .092, .011)
    plinth = plate("Shoe sole", .372, .045, .016, .322, .008)
    arch = [(.172*cos(pi*i/24), .154*sin(pi*i/24)) for i in range(25)]
    arch.extend(((-.172,-.037), (.172,-.037)))
    shoe = _shell("Arched foot", [(d, [(s*x, s*z) for x, z in arch]) for d,s in
                                  ((.294,1), (.019,1), (.006,.97), (0,.91),
                                   (0,.82), (.009,.77))], clay)
    for side, sign in (("L", -1), ("R", 1)):
        mount(side+" sole", plinth, sign*.48, 1.122, .0225)
        mount(side+" arch", shoe, sign*.48, 1.132, .075)
        for j in range(5):
            mount(f"{side} waist light {j+1}", lens, sign*.416, 1.12, 1.21+.063*(j-2))
        for sign_z, row in ((1, "upper"), (-1, "lower")):
            for i, (dz, size) in enumerate(((.27,.35),(.40,.56),(.56,.78),(.735,.98),(.920,1))):
                label = f"{side} {row} {i+1}"
                x = sign*(.379+.108*sin(pi*dz/2.28)**2)
                z = 1.21 + sign_z*dz
                mount(label+" socket", socket, x, 1.192, z, size)
                mount(label+" star", star, x, 1.192-.022*size, z, size)

    # A bank of prize doors uses the same five-spoke handle sculpt as the dial.
    mount("Backplate", plate("Backplate", .66, 1.86, .053, .095, .012), 0, 1.336, 1.133)
    door = plate("Safe door", .184, .237, .023, .054, .012)
    lock = bonuses.build("The Vault", clay)
    lock.name = "Vault | Combination lock"
    for row in range(7):
        for column in range(3):
            label = f"Box {row*3+column+1:02d}"
            x, z = .194*(column-1), 1.133+.248*(3-row)
            mount(label, door, x, 1.286, z)
            handle = mount(label+" lock", lock, x, 1.287, z, .0013)
            handle.rotation_euler.x = pi/2

    mount("Nameplate", plate("Plaque", .799, .194, .06, .044, .014), 0, 1.154, 2.168)
    letters = bpy.data.curves.new("Vault | Raised title", 'FONT')
    letters.body = "THE VAULT"
    letters.align_x, letters.align_y = 'CENTER', 'CENTER'
    letters.size, letters.extrude, letters.bevel_depth = .134, .009, .0018
    letters.resolution_u, letters.bevel_resolution = 5, 2
    letters.materials.append(clay)
    mount("THE VAULT", letters, 0, 1.151, 2.168).rotation_euler.x = pi/2
