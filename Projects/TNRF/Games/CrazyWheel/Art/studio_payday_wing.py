# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_payday_wing.py
#  Description: Wrap the Payday return in fluted enamel and frame the booth with two minted show coins.
# ======================================================================================================================

from math import cos, pi, sin, tau
import bpy
from study import enamel


def build(scene):
    groups = {group.name.split()[0]: group for group in scene.collection.children}
    wall = groups["03"]
    # Keep the backing and the opening onto the hall. The former vertical
    # battens would pierce the rounded return on either side of the bend.
    for obj in list(wall.objects):
        if obj.name.startswith("Booth | Fluted jamb"):
            bpy.data.objects.remove(obj, do_unlink=True)

    night = enamel("Mint | Ink", "091634", .2, .34, .17)
    blue = enamel("Mint | Lapis", "124995", .23, .28, .23)
    satin = enamel("Mint | Prussian blue", "0C3069", .26, .32, .2)
    scarlet = enamel("Mint | Vermilion", "E32629", .27, .22, .31)
    sky = enamel("Mint | Azure", "0586DA", .27, .22, .34)
    gold = bpy.data.materials["Set | Polished champagne"]
    bronze = bpy.data.materials["Set | Burnished bronze"]
    bright = bpy.data.materials["Marquee | Pin stripe"]
    pearl = bpy.data.materials["Set | Warm pearls"]
    foil = bpy.data.materials["Marquee | Burnished edges"]
    wall.objects["Return | Skirt"].hide_render = True
    wall.objects["Return | Skirt"].hide_viewport = True
    for label in ("Flat | Coin wing", "Flat | Coin return", "Flat | Low return"):
        wall.objects[label].material_slots[0].material = night
    # Tint only the centres of the existing ceramic squares. Their original
    # brass seams and the unmodified sign pier still frame the live display.
    for obj in groups["05"].objects:
        if obj.name.startswith("Payday | Tile "):
            row, col = map(int, obj.name.split()[-1].split("."))
            obj.material_slots[-1].material = satin if (row+col)%2 else blue

    def component(name, material, verts, faces, smooth=False):
        name = "Mint | "+name
        data = bpy.data.meshes.new(name)
        data.from_pydata(verts, [], faces)
        data.materials.append(material)
        if smooth:
            for poly in data.polygons:
                poly.use_smooth = True
        data.update()
        wall.objects.link(bpy.data.objects.new(name, data))
        return data

    def surface(name, material, rows, smooth=True):
        n = len(rows[0])
        faces = [(i, i+1, i+n+1, i+n) for k in range(0, n*(len(rows)-1), n)
                 for i in range(k, k+n-1)]
        data = component(name, material, [p for row in rows for p in row], faces, smooth)
        layer = data.uv_layers.new(name="StudioUV")
        # The straight runs and radiused return have different sample densities.
        for loop in data.loops:
            i,j = divmod(loop.vertex_index,n)
            s = samples[i]/length if len(rows)==len(samples) else i/(len(rows)-1)
            layer.uv[loop.index].vector = (1-s,j/(n-1))

    # Unroll the back and left flats into a single length. Every seam,
    # lamp and satin panel follows the same 560 mm radiused corner.
    corner = 3.703
    turn = .56*pi/2
    length = corner+turn+3.29

    def wrap(u, z, d):
        angle = max(0, min(pi/2, (u-corner)/.56))
        x = -6.68+max(0,corner-u)-(.56-d)*sin(angle)
        y = -.26-max(0,u-corner-turn)+(.56-d)*cos(angle)
        return x,y,z

    samples = [i*corner/28 for i in range(28)]
    samples.extend(corner+turn*i/14 for i in range(14))
    samples.extend(corner+turn+3.29*i/28 for i in range(29))

    # Sockets use the same spacing around the curve. The lens has a
    # broad foot and a small flat glint.
    lenses, facets = [], []

    def lamp(x, y, z, r, yaw=0):
        a = len(lenses)
        for h,w in ((0,1),(.5,.92),(.83,.52)):
            for i in range(8):
                step = w*r*cos(tau*i/8)
                lenses.append((x+step*cos(yaw)+r*h*sin(yaw),
                               y+step*sin(yaw)-r*h*cos(yaw),z+w*r*sin(tau*i/8)))
        for start in (a,a+8):
            for i in range(8):
                j = (i+1)%8
                facets.append((start+i,start+j,start+j+8,start+i+8))
        facets.append(tuple(range(a+16,a+24)))

    def seam(u,t):
        # The sweep eases up the left flat, then banks around the corner.
        return .145+4.18*t+sin(pi*t)*(.67*sin(1.18*u-.4+1.67*t)+.19*cos(.83*u))

    for j in range(12):
        rows = [[wrap(u,seam(u,(j+t)/12),d) for t,d in
                 ((0,0),(.16,.016),(.46,.030),(.75,.022),(1,0))] for u in samples]
        surface("Silk %02d"%j,(satin,night,blue,satin)[j%4],rows)

    for j in range(13):
        # A small return on the gold arris seats each string of pearls.
        rows = [[wrap(u,seam(u,j/12)+v,d) for v,d in
                 ((-.022,.000),(-.017,.017),(-.008,.025),(.012,.026),
                  (.020,.018),(.022,.000))] for u in samples]
        surface("String %02d"%j,gold,rows)
        for i in range(37):
            u = length*(i+.5)/37
            z = seam(u,j/12)
            if u<2.51 and z<3.63:
                continue
            lamp(*wrap(u,z,.024),.015,min(pi/2,max(0,(u-corner)/.56)))

    for label,z in (("Sill",0),("Cornice",4.325)):
        surface(label,night,[[wrap(u,z,0),wrap(u,min(4.45,z+.145),0)] for u in samples])
        surface(label+" rim",gold,[[wrap(u,z+.028,.006),wrap(u,z+.048,.045),
                                  wrap(u,z+.104,.045),wrap(u,z+.124,.006)] for u in samples])
        surface(label+" light",bright,[[wrap(u,z+.064,.046),wrap(u,z+.087,.046)]
                                       for u in samples])

    # Half-round backplate above the cabinet and straight rails to the
    # floor. Place the whole surround on the flat, behind the booth pivot.
    cx,cz = -4.26,2.45
    arc = [pi*i/48 for i in range(49)]

    def arch(name, material, profile):
        # Rise up the right leg, traverse the crown, descend the left leg.
        rows = [[(cx+r*cos(a),y,cz+r*sin(a)) for r,y in profile] for a in arc]
        for side,idx in ((1,0),(-1,len(rows)+1)):
            rows.insert(idx,[(cx+side*r,y,.002) for r,y in profile])
        surface(name,material,rows)

    points = [(cx-1.10,.222,0),(cx+1.10,.222,0)]
    points.extend((cx+1.10*cos(a),.222,cz+1.10*sin(a)) for a in arc)
    component("Hood",night,points,[tuple(range(len(points)))])
    arch("Outer bevel",gold,[(1.09,.222),(1.1,.193),(1.115,.189),
                            (1.18,.189),(1.2,.206),(1.2,.275)])
    arch("Porcelain",bright,[(1.176,.188),(1.186,.182),(1.194,.198)])
    arch("Chased bronze",bronze,[(1.097,.205),(1.112,.158),(1.162,.158),(1.17,.19)])
    arch("Bead",foil,[(1.052,.228),(1.055,.192),(1.080,.178),(1.104,.189)])
    arch("Lapis",blue,[(.945,.221),(.97,.215),(1.02,.208),(1.055,.22)])
    arch("Hairline",bright,[(.946,.219),(.953,.211),(.96,.22)])
    for i in range(31):
        a = i*pi/30
        lamp(cx+1.137*cos(a),.159,cz+1.137*sin(a),.026)
    for sign in (-1,1):
        for i in range(1,21):
            lamp(cx+sign*1.137,.159,cz-.118*i,.026)

    def coin(label, x, y, z, r, yaw, sun):
        # The die and the edge are separate rings so that the lower coin
        # can tuck under the other's rim without crossing the face.
        def local(u,v,d):
            return (x+r*(u*cos(yaw)+d*sin(yaw)), y+r*(u*sin(yaw)-d*cos(yaw)), z+r*v)

        def rim(name, material, profile):
            # The profile runs from the outer edge inwards on the face.
            rows = [[local(radius*cos(a),radius*sin(a),d) for radius,d in profile]
                    for a in (i*tau/48 for i in range(49))]
            surface(label+" "+name,material,rows[::-1])

        rim("edge",bronze,[(1,0),(1,.102),(.985,.123),(.963,.126)])
        rim("lip",gold,[(.988,.117),(.957,.160),(.938,.166),(.90,.138),(.78,.14),(.758,.16)])
        rim("glint",bright,[(.772,.158),(.75,.164),(.736,.161)])
        rim("bezel",bronze,[(.739,.16),(.714,.128),(.69,.114)])

        def die(name,material,path,d):
            vertices = [local(u,v,d) for u,v in path]
            component(label+" "+name,material,vertices,[tuple(range(len(path)))])

        def glint(u,v,size):
            die("star",bright,[(u+w*size*cos(i*pi/4),v+w*size*sin(i*pi/4))
                               for i,w in enumerate((1,.29)*4)],.132)

        die("enamel",scarlet if sun else sky,
            [(.715*cos(tau*i/48),.715*sin(tau*i/48)) for i in range(48)],.12)
        if sun:
            glint(0,0,.55)
            for i in (1,3,5,7):
                a = tau*i/8
                glint(.31*cos(a),.31*sin(a),.078)
        else:
            crescent = [(.483*cos(a)-.064,.483*sin(a))
                        for a in (1.07+(tau-2.14)*i/30 for i in range(31))]
            crescent.extend((.168-.329*cos(a),.424*sin(a))
                            for a in (-pi/2+pi*i/24 for i in range(1,24)))
            die("crescent",bright,crescent,.13)
            glint(.307,.073,.22)
        for i in range(24):
            a = i*tau/24
            lamp(*local(.853*cos(a),.853*sin(a),.14),r*.032,yaw)

    coin("Day",cx-.272,.205,3.033,.355,0,True)
    coin("Night",cx+.272,.128,2.978,.355,0,False)

    # Reprise the dies on the broad return. One oblique flight of coins
    # leads back towards the centre of the arch from the side of the stage.
    for i,(u,z,r,sun) in enumerate(((1.02,2.80,.32,True),
                                   (1.75,2.14,.57,False),(2.52,1.43,.25,True))):
        coin("Flight %d"%i,-7.17,-.26-u,z,r,pi/2,sun)
    component("Cabochons",pearl,lenses,facets)
