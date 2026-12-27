# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_payday.py
#  Description: Cast the two-sided Payday token, its illuminated yoke and the pedestal for the studio model.
# ======================================================================================================================

from math import cos, pi, sin, tau

import bpy


def _circle(r, n=96):
    return [(r*cos(i*tau/n), r*sin(i*tau/n)) for i in range(n)]


def _oval(w, h, r):
    outline = []
    for i, (sx, sz) in enumerate(((1,1), (-1,1), (-1,-1), (1,-1))):
        for j in range(7):
            a = (i+j/6)*pi/2
            outline.append((sx*(w-r)+r*cos(a), sz*(h-r)+r*sin(a)))
    return outline


def _casting(label, clay, sections, hollow=False):
    # Sections run from the back of a casting to its face. A ring returns
    # through the bore so the opposite face stays visible on a flip.
    n = len(sections[0][1])
    vertices = [(x,y,z) for y, loop in sections for x,z in loop]
    faces = []
    for ring in range(len(sections) if hollow else len(sections)-1):
        a = ring*n
        b = (a+n) % len(vertices)
        for i in range(n):
            k = (i+1)%n
            faces.append((a+i, a+k, b+k, b+i))
    if not hollow:
        faces.extend((tuple(reversed(range(n))), tuple(range(len(vertices)-n, len(vertices)))))
    data = bpy.data.meshes.new("Payday | " + label)
    data.from_pydata(vertices, [], faces)
    data.materials.append(clay)
    data.update()
    return data


def build(collection, clay):
    height = 1.61

    def mount(label, data, x=0, y=0, z=0, parent=None):
        obj = bpy.data.objects.new("Payday | " + label, data)
        obj.parent = parent
        obj.location = (x,y,z)
        collection.objects.link(obj)
        return obj

    def turned(label, profile, n=96, hollow=False):
        return _casting(label, clay, [(y, _circle(r,n)) for y,r in profile], hollow)

    def plate(label, w, h, r, depth, roll):
        return _casting(label, clay, [(y, _oval(w-d,h-d,r-d)) for y,d in
                       ((depth,0), (roll,0), (.25*roll,.35*roll), (0,roll))])

    # Both dies ride on one horizontal spindle. Turn the far relief over
    # around X so the crescent reads upright after half a revolution.
    token = mount("Flip axle", None, z=height)
    front = [(-.052,.940), (-.069,.935), (-.082,.918), (-.083,.887),
             (-.074,.878), (-.070,.873), (-.070,.795), (-.078,.785),
             (-.078,.767), (-.063,.753), (-.061,.737)]
    blank = turned("Coin", [(-y,r) for y,r in reversed(front)] + front, 128)
    mount("Coin", blank, parent=token)
    bead = turned("Bead", [(.003,.019), (-.004,.019), (-.011,.015), (-.014,.008)], 8)
    for name, angle in (("Sun", 0), ("Moon", pi)):
        die = mount(name + " die", None, parent=token)
        die.rotation_euler.x = angle
        for i in range(56):
            a = i*tau/56
            mount(f"{name} bead {i:02d}", bead, .833*cos(a), -.070, .833*sin(a), die)

        def glint(label, x, z, size):
            outline = [(cos(i*pi/4)*r, sin(i*pi/4)*r) for i,r in enumerate((1,.34)*4)]
            shape = _casting(label, clay, [(y, [(u*s*size,v*s*size) for u,v in outline])
                                           for y,s in ((-.058,1),(-.087,1),(-.134,.19))])
            mount(label, shape, x, 0, z, die)

        if name == "Sun":
            # Echo the cut four-point glint on the wheel's Payday pocket.
            glint("Daystar", 0, 0, .62)
            ray = _casting("Sun ray", clay, [(y, [(-w,.45), (0,lo), (w,.45), (0,hi)])
                                           for y,w,lo,hi in ((-.057,.074,.30,.70), (-.092,.031,.38,.62))])
            for i in range(16):
                if i%4:
                    mount(f"Sun ray {i:02d}", ray, parent=die).rotation_euler.y = i*tau/16
        else:
            arc = [(.55*cos(a)-.06,.55*sin(a)) for a in
                   (1.05+(tau-2.1)*i/40 for i in range(41))]
            arc.extend((.206-.398*cos(t), -.477*sin(t)) for t in
                       (pi*(.5-i/32) for i in range(1,32)))
            moon = _casting("Crescent", clay, [(-.058,arc), (-.106,arc)])
            mount("Crescent", moon, parent=die)
            glint("Evening star", .32, .065, .24)
            glint("North star", .425, .402, .076)
            glint("South star", .155, -.284, .09)

    bezel = turned("Annular yoke", [(.11,1.093), (.081,1.128), (-.08,1.128), (-.104,1.118),
                   (-.115,1.102), (-.11,1.09), (-.098,1.082), (-.098,1.028), (-.109,1.02),
                   (-.109,1.004), (-.095,.991), (.087,.991), (.110,1.009)], 128, True)
    mount("Annular yoke", bezel, z=height)
    lens = turned("Lamp", [(.004,.030), (-.007,.03), (-.019,.025), (-.025,.014)], 12)
    for i in range(48):
        a = i*tau/48
        mount(f"Yoke lamp {i:02d}", lens, 1.055*cos(a), -.098, height+1.055*sin(a))

    # Curving cheeks leave a clear sweep for the coin. The shaft passes
    # through the yoke into the bearing at the head of each cheek.
    bearing = turned("Bearing", [(.045,.12), (.005,.152), (-.02,.152), (-.039,.133),
                     (-.04,.113), (-.022,.10), (-.022,.079), (-.07,.064)], 40)
    shaft = turned("Shaft", [(.015,.052), (-.374,.052)], 24)
    tower = []
    for y, inset in ((.175,.02),(.147,0),(-.139,0),(-.165,.011),(-.175,.033)):
        edge = []
        for i in range(29):
            t = i/28
            centre = 1.265-.125*(1-t)**2
            radius = .122+.171*(1-t)**3-inset
            edge.append((centre,radius,.144+1.466*t))
        shape = [(x+r,z) for x,r,z in edge]
        shape.extend((1.265+(.122-inset)*cos(i*pi/16), height+(.122-inset)*sin(i*pi/16))
                     for i in range(1,16))
        shape.extend((x-r,z) for x,r,z in reversed(edge))
        tower.append((y, shape))
    cheek = _casting("Cheek", clay, tower)
    for side, label in ((1, "Right"), (-1, "Left")):
        mount(label+" cheek", cheek).rotation_euler.z = 0 if side==1 else pi
        mount(label+" bearing", bearing, side*1.265, -.181, height)
        mount(label+" shaft", shaft, side*.929, 0, height).rotation_euler.z = side*pi/2
        for j in range(6):
            t = .145+.118*j
            mount(f"{label} stem lamp {j}", lens, side*(1.265-.125*(1-t)**2),
                  -.175, .144+1.466*t)

    foot = _casting("Foot", clay, [(-z, _oval(w,d,r)) for z,w,d,r in (
        (0,1.44,.324,.212), (.035,1.48,.35,.225), (.091,1.48,.35,.225),
        (.125,1.453,.325,.215), (.128,1.41,.29,.187), (.177,1.41,.29,.187),
        (.185,1.446,.32,.198), (.215,1.446,.32,.198), (.248,1.407,.295,.187))])
    mount("Foot", foot).rotation_euler.x = -pi/2
    mount("Nameplate", plate("Nameplate",.963,.212,.193,.57,.041), 0,-.379,.289)
    mount("Inset", plate("Inset",.888,.163,.150,.027,.012), 0,-.397,.289)
    title = bpy.data.curves.new("Payday | Raised type", 'FONT')
    title.body = "PAYDAY"
    title.align_x, title.align_y = 'CENTER','CENTER'
    title.size, title.space_character = .306, 1.21
    title.extrude, title.bevel_depth = .023, .004
    title.resolution_u, title.bevel_resolution = 5, 1
    title.materials.append(clay)
    mount("PAYDAY",title,0,-.396,.289).rotation_euler.x = pi/2
    for side in (-1,1):
        mount("Sign lamp", lens, side*.779, -.398, .289)
