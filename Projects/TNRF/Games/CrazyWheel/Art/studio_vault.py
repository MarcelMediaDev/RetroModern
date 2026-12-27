# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_vault.py
#  Description: Replace the clay safes with the flared Vault display and its illuminated marquee.
# ======================================================================================================================

from math import sin, cos, pi, tau

import bpy

from hub import _GLYPHS, _outline
from studio_cashier import _shell, _frame
from study import enamel


def _circle(r, n=32):
    return [(r*cos(tau*i/n),r*sin(tau*i/n)) for i in range(n)]


def _crest():
    # The top rail turns into the outer edge of each wing.
    points = [(0,2.397)]
    for a,b,c,n in [
            ((.37,2.397),(.85,2.551),(.988,2.551),22),
            ((1.109,2.551),(1.129,2.458),(1.129,2.343),10),
            ((1.129,2.053),(.959,1.54),(.959,1.19),26),
            ((.959,.726),(1.114,.45),(1.114,.116),26)]:
        origin = points[-1]
        for i in range(1,n+1):
            t = i/n
            s = 1-t
            points.append(tuple(s**3*p+3*s*s*t*q+3*s*t*t*r+t**3*u
                                for p,q,r,u in zip(origin,a,b,c)))
    return points


def _rail(label, path, mat):
    # Sweep a rounded luminous moulding along the complete uninterrupted return.
    rows = []
    profile = [(-.014,-.206),(-.020,-.284),(-.017,-.296),(-.011,-.303),
               (.011,-.303),(.017,-.296),(.020,-.284),(.014,-.206)]
    for i,(x,z) in enumerate(path):
        xa,za = path[max(0,i-1)]
        xb,zb = path[min(i+1,len(path)-1)]
        length = ((xb-xa)**2+(zb-za)**2)**.5
        rows.extend((x+(za-zb)*d/length,y,z+(xb-xa)*d/length) for d,y in profile)
    n = len(profile)
    faces = [(j+i,j+n+i,j+n+(i+1)%n,j+(i+1)%n)
             for j in range(0,len(rows)-n,n) for i in range(n)]
    faces += [tuple(range(n)),tuple(reversed(range(len(rows)-n,len(rows))))]
    mesh = bpy.data.meshes.new("Vault | "+label)
    mesh.from_pydata(rows,[],faces)
    mesh.materials.append(mat)
    mesh.update()
    return mesh


def replace(scene):
    group = scene.collection.children["04   The Vault   |   safe"]
    pivot = next(o for o in group.objects if o.type=='EMPTY')
    for o in list(group.objects):
        if o!=pivot:
            bpy.data.objects.remove(o,do_unlink=True)
    pivot.scale = (1,1,1)
    dark = enamel("Vault | Forest lacquer","041615",.23,.35,.06)
    rear = enamel("Vault | Dark malachite","055234",.26,.24,.15)
    green = enamel("Vault | Illuminated jade","38FF68",.10,.24,1.8)
    gilt = enamel("Vault | Velvet gold","BC7427",.57,.28,.22)
    edge = enamel("Vault | Cast border","FFCF65",.67,.21,.24)
    pearl = enamel("Vault | Light panel","FFF1BA",.08,.26,3.65)
    trim = enamel("Vault | Letter bevel","FFF2BD",.15,.27,1.88)
    brass = enamel("Vault | Bronze casing","6C3B12",.64,.24,.08)
    ruby = enamel("Vault | Ruby spindle","CD1725",.21,.21,.61)
    teal = enamel("Vault | Prussian blue","087DA0",.26,.22,.31)

    def mount(data,x=0,y=0,z=0):
        o = bpy.data.objects.new(data.name,data)
        o.parent = pivot
        o.location = (x,y,z)
        group.objects.link(o)
        return o

    def plate(name,mat,w,h,x,y,z,d=.035,r=.007):
        section = [(d,0),(.5*r,0),(0,.33*r)]
        return mount(_shell(name,[(a,_frame(w-2*b,h-2*b,r-b)) for a,b in section],mat),x,y,z)

    def coin(name,mat,x,y,z,r,d=.012):
        return mount(_shell(name,[(d,_circle(r)),(.003,_circle(r)),(0,_circle(.94*r))],mat),x,y,z)

    plate("Envelope",rear,1.882,2.298,0,-.22,1.262,.51,.039)
    plate("Grille",dark,1.809,2.264,0,-.252,1.254,.088,.02)
    plate("Felt",dark,1.782,2.12,0,-.268,1.192)
    plate("Plinth foot",brass,2.276,.03,0,-.389,.015,.73)
    plate("Polished plinth",gilt,2.264,.096,0,-.383,.072,.712,.017)
    for z in (.032,.113):
        plate("Plinth bead",edge,2.276,.011,0,-.391,z,.706,.004)
    for i in range(-6,7):
        x = .175*i
        plate("Plinth socket",brass,.035,.059,x,-.391,.071,.015,.009)
        plate("Plinth bulb",pearl,.012,.039,x,-.396,.071,.01,.005)
    for z in (.138,2.246):
        plate("Screen brow",trim,1.788,.028,0,-.295,z)
    for sign in (-1,1):
        plate("Screen return",trim,.026,2.082,sign*.880,-.295,1.192)
    screen = bpy.data.meshes.new("Vault | Display")
    screen.from_pydata([(-.865,0,-1.038),(.865,0,-1.038),(.865,0,1.038),(-.865,0,1.038)],[],[(0,1,2,3)])
    screen.materials.append(enamel("Vault | Screen off","021013",.02,.43))
    screen.update()
    uv = screen.uv_layers.new(name="Screen")
    for i,point in enumerate(((0,0),(1,0),(1,1),(0,1))):
        uv.data[i].uv = point
    mount(screen,0,-.275,1.192)

    path = _crest()
    contour = [(-x,z) for x,z in reversed(path[1:])] + path
    mount(_rail("Continuous light tube",contour,green))
    for sign in (-1,1):
        outside = [(x,z) for x,z in path if x>.88]
        # Separate the return from the dark front panel so the illuminated
        # edge reads from both the display camera and the adjacent station.
        contour = outside + [(.846,.116),(.846,outside[0][1])]
        if sign>0:
            contour.reverse()
        contour = [(sign*x,z) for x,z in contour]
        mount(_shell("Wing casing",[(.239,contour),(-.236,contour)],rear))
        mount(_shell("Star strip",[(-.235,contour),(-.272,contour)],dark))
        for i in range(5):
            z = 1.183+(i-2)*.07
            plate("Belt",edge,.101,.071,.979*sign,-.309,z,.56,.006)
            plate("Frosted band",pearl,.082,.052,.979*sign,-.32,z,.024,.008)
        for i,(z,r) in enumerate(((.207,.061),(.409,.055),(.598,.045),(.773,.034),(.924,.024),
                                 (1.418,.024),(1.588,.033),(1.756,.044),(1.946,.051),
                                 (2.141,.059),(2.339,.07))):
            x = sign*(.897+min(outside,key=lambda p: abs(z-p[1]))[0])*.5
            coin("Socket",gilt,x,-.282,z,r+.006)
            coin("Star lamp",pearl,x,-.294,z,r)
            star = [((.72 if k%2==0 else .33)*r*cos(pi/2+pi*k/5),
                     (.72 if k%2==0 else .33)*r*sin(pi/2+pi*k/5)) for k in range(10)]
            mount(_shell("Star",[(.009,star),(0,star)],brass),x,-.302,z)
        for k,w in enumerate((.812,.716,.557)):
            plate("Header ray",pearl,w,.014,sign*(.887-w/2),-.269,2.291+.036*k,.045,.005)
    x,z = -.208,2.46
    for i,(mat,r) in enumerate(((edge,.196),(dark,.179),(teal,.133),(brass,.09),(ruby,.064),(edge,.034))):
        coin("Dial",mat,x,-.298-i*.014,z,r,.02)
    for i in range(36):
        a = tau*i/36
        tick = plate("Graduation",trim if i%3==0 else edge,.008,.029 if i%3==0 else .013,
                     x+.155*sin(a),-.319,z+.155*cos(a),.011,.002)
        tick.rotation_euler.y = a
    for i in range(5):
        a = tau*i/5
        bar = plate("Spoke",edge,.015,.087,x+.076*sin(a),-.364,z+.076*cos(a),.019,.006)
        bar.rotation_euler.y = a
    type_gold = enamel("Vault | Antique foil","925113",.19,.47,.16)
    type_gold.node_tree.nodes["Principled BSDF"].inputs["Specular IOR Level"].default_value = .14
    _lettering(mount,type_gold,trim,brass)
    bpy.context.view_layer.update()
    return scene.objects["Vault | Display"]


def _lettering(mount,gilt,trim,brass):
    # Extend the approved dial alphabet with three wood-type capitals.
    letters = {**_GLYPHS,
        "T": [[(1,100),(99,100),(99,62),(82,62),(78,80),(64,80),(64,18),
               (76,15),(76,0),(24,0),(24,15),(36,18),(36,80),(22,80),(18,62),(1,62)]],
        "U": [[(1,100),(45,100),(45,85),(38,83),(38,31),(38,19,50,19),(62,19,62,31),
               (62,83),(55,85),(55,100),(99,100),(99,85),(91,83),(91,34),(91,-1,50,-1),
               (9,-1,9,34),(9,83),(1,85)]],
        "V": [[(1,100),(46,100),(46,85),(38,83),(52,33),(67,83),(59,85),(59,100),
               (99,100),(99,85),(92,83),(65,0),(35,0),(8,83),(1,85)]]}
    for name,mat,y,bevel,depth in (("Return",brass,-.385,.010,.021),
                                   ("Outline",trim,-.416,.007,.005),
                                   ("Face",gilt,-.429,.0018,.004)):
        text = bpy.data.curves.new("Vault | THE VAULT "+name,'CURVE')
        text.dimensions = '2D'
        text.fill_mode = 'BOTH'
        text.extrude = depth
        text.bevel_depth = bevel
        text.bevel_resolution = 2
        for i,ch in enumerate("THEVAULT"):
            centre = (i-3.5)*.208 + (-.055 if i<3 else .055)
            for contour in letters[ch]:
                outline = _outline(contour)
                stroke = text.splines.new('POLY')
                stroke.points.add(len(outline)-1)
                for point,(u,v) in zip(stroke.points,outline):
                    x = centre+(u-50)*.00172
                    point.co = (x, .0019*(v-50)+.097*x*x, 0, 1)
                stroke.use_cyclic_u = True
        text.materials.append(mat)
        mount(text,0,y,2.42).rotation_euler.x = pi/2

