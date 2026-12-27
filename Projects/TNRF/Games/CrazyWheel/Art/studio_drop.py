# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_drop.py
#  Description: Build the tall Pink Slip drop board, spiral pillars, feed steps and suspended postmark for Crazy Wheel.
# ======================================================================================================================

from math import cos, pi, sin, tau

import bpy

import bonuses
from studio_cashier import _frame, _shell


def _round(radius, sides):
    return [(radius*cos(tau*i/sides), radius*sin(tau*i/sides)) for i in range(sides)]


def _ribbon(clay):
    # The broad stripe winds around the drum with both edges rolled over.
    section = [(-.048,.101), (-.046,.109), (-.04,.114), (.04,.114), (.046,.109), (.048,.101)]
    vertices, faces = [], []
    n = len(section)
    for k in range(109):
        a = tau*k/18
        for dz, r in section:
            vertices.append((r*cos(a),r*sin(a),.495+1.625*k/108+dz))
        if k:
            for i in range(n):
                a0, b0 = (k-1)*n+i, (k-1)*n+(i+1)%n
                faces.append((a0,a0+n,b0+n,b0))
    faces.extend((tuple(range(n)), tuple(reversed(range(len(vertices)-n,len(vertices))))))
    mesh = bpy.data.meshes.new("Pink Slip | Spiral piping")
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(clay)
    for face in mesh.polygons:
        face.use_smooth = face.loop_total == 4
    mesh.update()
    return mesh


def _title_shape():
    # One half of a die-cut paper ticket with a side tab and rounded shoulders.
    edge = [(0,-.192)]
    for a,b,c in (
        ((.224,-.192),(.49,-.165),(.686,-.179)),
        ((.78,-.214),(.851,-.152),(.854,-.081)),
        ((.938,-.062),(.938,.063),(.856,.086)),
        ((.84,.198),(.766,.234),(.667,.202)),
        ((.46,.17),(.245,.213),(0,.213)),
    ):
        start = edge[-1]
        for j in range(1,7):
            t = j/6
            u = 1-t
            edge.append(tuple(u**3*h+3*u*u*t*p+3*u*t*t*q+t**3*r for h,p,q,r in zip(start,a,b,c)))
    return edge + [(-x,z) for x,z in edge[-2:0:-1]]


def build(collection, clay):
    def mount(name, mesh, x, y, z):
        obj = bpy.data.objects.new("Pink Slip | "+name,mesh)
        obj.location = (x,y,z)
        collection.objects.link(obj)
        return obj

    def shape(name, sections):
        data = _shell(name,sections,clay)
        data.name = "Pink Slip | "+name
        return data

    def plate(name,w,h,d,r):
        sections = []
        for y, trim in ((d,0), (.5*r,0), (0,.5*r)):
            contour = _frame(w-2*trim,h-2*trim,r-trim)
            sections.append((y,[p for i,p in enumerate(contour) if i%9 in (0,4,8)]))
        return shape(name,sections)

    def lathe(name, profile, sides):
        data = shape(name,[(-z,_round(r,sides)) for z,r in profile])
        for face in data.polygons:
            face.use_smooth = face.loop_total == 4
        return data

    def upright(label, data, x, y, z):
        mount(label,data,x,y,z).rotation_euler.x = -pi/2

    mount("Foot rail",plate("Plinth",1.96,.129,.808,.045),0,-.448,.0645)
    mount("Back box",plate("Back box",1.88,2.238,.388,.046),0,-.105,1.222)
    panel = plate("Enamel panel",.562,2.084,.079,.009)
    for i in range(3):
        mount(f"Panel {i+1}",panel,(i-1)*.567,-.176,1.244)
    mount("Top rail",plate("Cap",1.929,.057,.361,.019),0,-.268,2.319)
    mouth = plate("Feed mouth",.128,.149,.126,.025)
    for i in range(13):
        mount(f"Feed {i+1:02d}",mouth,(i-6)*.13,-.302 if i==6 else -.243,2.219)

    # Bottom pegs line up with the fourteen internal dividers.
    pitch = .11
    peg = shape("Pin", [(y,_round(r,8)) for y,r in
                        ((.005,.015),(-.098,.015),(-.102,.018),(-.108,.013))])
    for row in range(19):
        count = 14+row%2
        for i in range(count):
            mount(f"Peg {row+1:02d}.{i+1:02d}",peg,(i-(count-1)/2)*pitch,-.176,.386+row*.094)

    # A sloping return feeds fifteen recessed bins. Each front carries a letter
    # seal, with the divider tips visible above the lip.
    tray = [(-.499,.101),(-.162,.101),(-.162,.242),(-.351,.169),
            (-.437,.169),(-.459,.287),(-.499,.287)]
    scoop = shape("Collector",[(.053,tray),(-.053,tray)])
    triangle = [(-.465,.145),(-.165,.145),(-.165,.346),(-.353,.346),(-.465,.292)]
    fin = shape("Divider",[(.006,triangle),(-.006,triangle)])
    seal = shape("Seal",[(.002,_round(.033,12)),(-.009,_round(.028,12))])
    for i in range(15):
        x = (i-7)*pitch
        mount(f"Tray {i+1:02d}",scoop,x,0,0).rotation_euler.z = pi/2
        mount(f"Seal {i+1:02d}",seal,x,-.499,.211)
    for i in range(16):
        mount(f"Fin {i+1:02d}",fin,(i-7.5)*pitch,0,0).rotation_euler.z = pi/2

    # The chrome collars break the spiral into four windows. Use one linked
    # light lens for both bulb rings and for the small lamps on the marquee.
    shaft = lathe("Drum",[(.39,.105),(2.2,.105)],32)
    stripe = _ribbon(clay)
    foot = lathe("Shoe",[(0,.159),(.017,.164),(.061,.164),(.075,.143),
                         (.093,.138),(.338,.138),(.362,.15),(.38,.15)],32)
    collar = lathe("Collar",[(-.022,.115),(-.015,.136),(.008,.136),(.02,.116)],32)
    crown = lathe("Lantern",[(0,.118),(.009,.15),(.028,.151),(.034,.137),
                             (.106,.137),(.112,.151),(.132,.151),(.145,.118)],32)
    cap = lathe("Dome",[(0,.065),(.038,.062),(.06,.047),(.068,.02)],20)
    bulb = shape("Pearl",[(d,_round(r,10)) for d,r in
                          ((.004,.025),(-.009,.032),(-.026,.026),(-.036,.012))])
    for side, x in (("Left",-.958),("Right",.958)):
        y = -.187
        upright(side+" base",foot,x,y,0)
        upright(side+" cylinder",shaft,x,y,0)
        mount(side+" stripe",stripe,x,y,0)
        for i in range(3):
            upright(f"{side} collar {i+1}",collar,x,y,.895+.426*i)
        for ring, z in (("base",.342),("top",2.182)):
            upright(f"{side} {ring} crown",crown,x,y,z)
            for i in range(12):
                a = tau*i/12
                lamp = mount(f"{side} {ring} bulb {i+1:02d}",bulb,
                             x+.136*sin(a),y-.136*cos(a),z+.07)
                lamp.rotation_euler.z = a
        upright(side+" beacon",cap,x,y,2.326)

    # Four risers ascend from the left of the machine towards the feed channel.
    for i in range(4):
        h = (i+1)*.173
        front = -.34+i*.205
        mount(f"Riser {i+1}",plate("Riser",.413,h,.207,.012),-1.347,front,h/2)
        mount(f"Tread {i+1}",plate("Nosing",.436,.027,.212,.012),-1.347,front-.01,h)
    mount("Landing",plate("Landing",1.67,.066,.211,.016),-.495,.296,.672)

    # The floating nameplate rises to the right. Its seal reuses the raised
    # envelope on the approved wheel, with two rear pins carrying the sign.
    tilt, height = .162, 2.796
    post = plate("Post",.034,.659,.042,.01)
    for x in (-.46,.46):
        mount("Left post" if x<0 else "Right post",post,x,.023,2.565)
    edge = _title_shape()
    panel = shape("Ticket",[(d,[(x*s,z*t) for x,z in edge]) for d,s,t in
                            ((.036,.98,.94),(.008,1,1),(-.054,1,1),(-.078,.991,.95),
                             (-.081,.975,.89),(-.067,.957,.80))])
    mount("Die-cut ticket",panel,0,0,height).rotation_euler.y = -tilt
    typeface = bpy.data.curves.new("Pink Slip | Lettering",'FONT')
    typeface.body = "PINK SLIP"
    typeface.align_x, typeface.align_y = 'CENTER','CENTER'
    typeface.size, typeface.shear, typeface.space_character = .304,.23,1.09
    typeface.extrude, typeface.bevel_depth = .016,.004
    typeface.resolution_u, typeface.bevel_resolution = 5,2
    typeface.materials.append(clay)
    mount("PINK SLIP",typeface,0,-.079,height).rotation_euler = (pi/2,-tilt,0)
    for k in range(19):
        x = (k-9)*.08
        z = -.147+.017*(x/.72)**2
        lamp = mount(f"Marquee bulb {k+1:02d}",bulb,x*cos(tilt)-z*sin(tilt),-.068,
                     height+x*sin(tilt)+z*cos(tilt))
        lamp.scale = (.315,)*3
    medallion = shape("Postmark",[(y,_round(r,36)) for y,r in
                                 ((.083,.164),(.052,.173),(-.071,.173),(-.09,.161),
                                  (-.09,.142),(-.08,.132))])
    mount("Postmark",medallion,.165,0,3.14)
    emblem = bonuses.build("Pink Slip",clay)
    emblem.name = "Pink Slip | Envelope"
    item = mount("Envelope",emblem,.165,-.078,3.14)
    item.scale = (.00201,)*3
    item.rotation_euler = (pi/2,-tilt,0)
