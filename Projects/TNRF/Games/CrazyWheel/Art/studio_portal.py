# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_portal.py
#  Description: Shape the open Blast Off doorway, retracted doors and separate launch room on the east wall.
# ======================================================================================================================

from math import cos, hypot, pi, sin, tau

import bpy

import bonuses


CENTRE = 3.05


def _arch():
    # Stations along the two jambs and the lintel, including the outward normal of the reveal.
    radius = .48
    for side in (1, -1):
        if side == 1:
            yield 1.85, 0, 1, 0
        for i in range(13):
            a = (i if side == 1 else 12+i)*pi/24
            yield side*1.37 + radius*cos(a), 2.97 + radius*sin(a), cos(a), sin(a)
        if side == -1:
            yield -1.85, 0, -1, 0


def _lamps():
    # Keep socket spacing constant through both bends. Join all the low-poly lenses into one mesh.
    path = [(y+.08*ny, z+.08*nz) for y,z,ny,nz in _arch()]
    vertices, faces = [], []
    step, distance = .159, .11
    for (y,z), (yy,zz) in zip(path, path[1:]):
        length = hypot(yy-y, zz-z)
        while distance < length:
            cy = CENTRE+y+(yy-y)*distance/length
            cz = z+(zz-z)*distance/length
            k = len(vertices)
            for x, r in ((5.904,.034), (5.884,.032), (5.870,.024), (5.865,.011)):
                vertices.extend((x, cy+r*cos(tau*i/10), cz+r*sin(tau*i/10)) for i in range(10))
            faces.append(tuple(range(k,k+10)))
            for i in range(30):
                j = i+1 if i%10 != 9 else i-9
                faces.append((k+i,k+i+10,k+j+10,k+j))
            faces.append(tuple(reversed(range(k+30,k+40))))
            distance += step
        distance -= length
    return vertices, faces


def build(collection, clay, *, trim_only=False):
    def mount(label, data):
        item = bpy.data.objects.new("Blast Off | " + label, data)
        collection.objects.link(item)
        return item

    def piece(label, vertices, faces, bevel=0):
        data = bpy.data.meshes.new("Blast Off | " + label)
        data.from_pydata(vertices, [], faces)
        data.materials.append(clay)
        data.update()
        item = mount(label, data)
        if bevel:
            roll = item.modifiers.new("Edge roll", 'BEVEL')
            roll.width, roll.segments, roll.harden_normals = bevel, 3, True
            item.modifiers.new("Broad faces", 'WEIGHTED_NORMAL')
        return item

    def box(label, x0, x1, y0, y1, z0, z1, bevel=0):
        v = [(x,y,z) for z in (z0,z1) for x,y in ((x0,y0),(x1,y0),(x1,y1),(x0,y1))]
        piece(label, v, [(3,2,1,0), (4,5,6,7), (0,1,5,4), (1,2,6,5), (2,3,7,6), (3,0,4,7)], bevel)

    def surround(label, profile):
        # X measures depth into the room. The second coordinate offsets the section from the wall cut.
        v = [(x, CENTRE+y+ny*d, z+nz*d) for y,z,ny,nz in _arch() for x,d in profile]
        n = len(profile)
        faces = [tuple(range(n)), tuple(reversed(range(len(v)-n,len(v))))]
        for start in range(0,len(v)-n,n):
            for i in range(n):
                a, b = start+i, start+(i+1)%n
                faces.append((a,a+n,b+n,b))
        piece(label,v,faces)

    # The back of the casting wraps over the wall cut. Two rolled lips enclose the marquee lamps.
    surround("Deep reveal", [(6.30,-.146),(5.946,-.146),(5.903,-.124),(5.882,-.087),
                            (5.882,-.045),(5.896,-.028),(5.896,.171),(5.924,.211),
                            (5.961,.230),(6.054,.230),(6.054,-.014),(6.30,-.014)])
    for name, d in (("Inside piping",-.039),("Outside piping",.164)):
        surround(name, [(5.909,d-.026),(5.879,d-.026),(5.862,d-.018),(5.854,d),
                        (5.862,d+.018),(5.879,d+.026),(5.909,d+.026)])
    piece("Portal lamps", *_lamps())
    box("Raised sill",5.87,6.51,1.35,4.75,-.012,.012,.009)
    for i,x in enumerate((5.94,6.32,6.46)):
        box("Sill track "+str(i+1),x,x+.023,1.365,4.735,.008,.016,.003)

    if not trim_only:
        # The sliding leaves park behind the wall. Only their rounded stiles remain visible in the opening.
        for side, sign in (("Near",-1),("Far",1)):
            def leaf(label, x0, x1, a, b, z0, z1, roll):
                y0,y1 = sorted((CENTRE+sign*a,CENTRE+sign*b))
                box(side+" "+label,x0,x1,y0,y1,z0,z1,roll)

            leaf("retracted door",6.33,6.47,1.445,2.64,.022,3.33,.045)
            leaf("leading stile",6.306,6.49,1.405,1.501,.026,3.29,.029)
            leaf("inlay",6.313,6.339,1.552,1.608,.09,3.20,.010)
            leaf("shoe",6.265,6.50,1.416,1.698,.018,.245,.032)

    # Match the emblem on the wheel. Local +Z on the relief and text faces west into the main room.
    box("Header",5.736,5.878,1.842,4.258,3.194,3.814,.065)
    box("Header inset",5.720,5.747,1.906,4.194,3.251,3.757,.013)
    emblem = bonuses.build("Blast Off",clay)
    emblem.name = "Blast Off | Rocket badge"
    badge = mount("Rocket badge",emblem)
    badge.location = (5.718,3.944,3.491)
    badge.scale = (.0046,)*3
    badge.rotation_euler = (pi/2,0,-pi/2)
    typeface = bpy.data.curves.new("Blast Off | Raised letters",'FONT')
    typeface.body = "BLAST OFF"
    typeface.align_x, typeface.align_y = 'CENTER','CENTER'
    typeface.size, typeface.extrude, typeface.bevel_depth = .326,.018,.004
    typeface.resolution_u, typeface.bevel_resolution = 5,2
    typeface.materials.append(clay)
    title = mount("Raised letters",typeface)
    title.location = (5.719,2.855,3.504)
    title.rotation_euler = (pi/2,0,-pi/2)

    if trim_only:
        return
    box("Room floor",6.10,10.45,.25,5.85,-.10,0)
    box("Back wall",10.33,10.45,.25,5.85,0,5.0)
    for name, y0, y1 in (("Near",.25,.37),("Far",5.73,5.85)):
        box(name+" return",6.25,10.33,y0,y1,0,5.0)

    # One lathed deck with a pair of concentric rebates around a clear launch surface.
    profile = [(1.49,.001),(1.51,.020),(1.51,.084),(1.495,.099),(1.458,.099),
               (1.458,.115),(1.44,.132),(1.396,.132),(1.391,.124),(1.381,.124),
               (1.376,.132),(1.235,.132),(1.230,.124),(1.220,.124),(1.215,.132)]
    n = 96
    deck = [(8.41+r*cos(tau*i/n),CENTRE+r*sin(tau*i/n),z) for r,z in profile for i in range(n)]
    faces = [tuple(reversed(range(n))),tuple(range(len(deck)-n,len(deck)))]
    for k in range(0,len(deck)-n,n):
        for i in range(n):
            j = (i+1)%n
            faces.append((k+i,k+j,k+n+j,k+n+i))
    piece("Launch dais",deck,faces)
