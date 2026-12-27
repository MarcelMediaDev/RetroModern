# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_reels.py
#  Description: Build the suspended twin-drum marquee with raised wheel emblems, moulded wings and socket lights.
# ======================================================================================================================

from math import cos, pi, sin, tau

import bpy

import bonuses


def _rect(w, h, r):
    outline = []
    for i, (sx,sz) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for j in range(6):
            a = (i+j/5)*pi/2
            outline.append((sx*(w-r)+r*cos(a),sz*(h-r)+r*sin(a)))
    return outline


def _circle(radius):
    return [(radius*cos(i*tau/20),radius*sin(i*tau/20)) for i in range(20)]


def _wing(d):
    # The bottom curve rises to the outer tip. The two shorter shoulders echo it on top.
    curve = [(.581+(.379-d)*sin(i*pi/40), .247-(.563-d)*cos(i*pi/40)) for i in range(21)]
    return curve+[(.95-d,.285-d),(.922-d,.306-d),(.886,.313-d),(.581,.313-d)]


def _rail(profile):
    return [(d,_circle(r)) for d,r in profile]


def build(collection, clay):
    def mount(label, data, pos=(0,0,0), parent=None):
        item = bpy.data.objects.new("Reels | "+label,data)
        collection.objects.link(item)
        item.parent = parent
        item.location = pos
        return item

    def mesh(label, vertices, faces):
        data = bpy.data.meshes.new("Reels | "+label)
        data.from_pydata(vertices, [], faces)
        data.materials.append(clay)
        data.update()
        return data

    def casting(label, loops, hollow=False):
        # Section loops run from rear to front, looking along +Y at the sign.
        vertices = [(x,y,z) for y,outline in loops for x,z in outline]
        n = len(loops[0][1])
        faces = []
        end = len(vertices)
        if not hollow:
            faces.extend((tuple(reversed(range(n))),tuple(range(end-n,end))))
            end -= n
        for start in range(0,end,n):
            next_start = (start+n)%len(vertices)
            for i in range(n):
                j = (i+1)%n
                faces.append((start+i,start+j,next_start+j,next_start+i))
        return mesh(label,vertices,faces)

    def trim(label, profile):
        sections = [(y,_rect(w,h,r)) for y,w,h,r in profile]
        mount(label,casting(label,sections,True))

    # Nested front rings turn into the deep shadow return behind the two moving reels.
    trim("Rolled enclosure",[(.388,.568,.352,.042),(.367,.598,.373,.045),
                             (-.312,.598,.373,.045),(-.336,.589,.365,.038),
                             (-.336,.545,.354,.014),(.388,.545,.344,.014)])
    mount("Service back",casting("Service back",[(.398,_rect(.564,.348,.036)),
                                                 (.393,_rect(.57,.354,.038)),
                                                 (.365,_rect(.57,.354,.038))]))
    trim("Marquee cornice", [(-.307,.604,.369,.041),(-.319,.615,.378,.045),
                             (-.363,.615,.378,.045),(-.378,.61,.373,.039),
                             (-.388,.6,.363,.031),(-.39,.589,.352,.023),
                             (-.385,.58,.343,.02),(-.373,.575,.338,.019),
                             (-.373,.553,.316,.017),(-.316,.553,.316,.017)])
    trim("Inner bead", [(-.366,.575,.338,.019),(-.38,.575,.338,.019),
                        (-.391,.568,.331,.017),(-.393,.562,.325,.014),
                        (-.388,.555,.318,.011),(-.377,.55,.313,.010),
                        (-.359,.55,.313,.010)])
    trim("Window lip", [(-.342,.557,.319,.016),(-.364,.557,.319,.016),
                        (-.372,.55,.312,.013),(-.372,.521,.293,.009),
                        (-.366,.513,.286,.008),(-.263,.513,.286,.008),
                        (-.263,.531,.306,.009)])
    divider = casting("Divider",[(-.18,_rect(.013,.307,.004)),(-.368,_rect(.013,.307,.004)),
                                  (-.376,_rect(.010,.304,.004)),(-.378,_rect(.006,.30,.003))])
    mount("Divider",divider)

    wing = casting("Wing",[(.254,_wing(.025)),(.237,_wing(.006)),(.212,_wing(0)),
                           (-.256,_wing(0)),(-.275,_wing(.008)),(-.284,_wing(.022))])
    wing_rim = casting("Wing rim",[(-.273,_wing(.009)),(-.287,_wing(.009)),
                                   (-.295,_wing(.015)),(-.29,_wing(.023)),
                                   (-.28,_wing(.023))],True)
    socket = casting("Socket",_rail([(.006,.043),(-.009,.043),(-.014,.04),
                                    (-.015,.036),(-.022,.034)]))
    lamp = casting("Lamp",_rail([(-.018,.029),(-.026,.032),(-.039,.031),
                                (-.050,.025),(-.058,.015),(-.061,.006)]))
    pointer = casting("Pointer",[(d,[(.524,-.061*s),(.524,.061*s),(.524-.097*s,0)])
                                  for d,s in ((-.354,1),(-.382,1),(-.395,.88))])
    for side, sign in (("Left",-1),("Right",1)):
        for name, data in ((" wing",wing),(" wing rim",wing_rim),(" pointer",pointer)):
            if sign < 0:
                # Mirror the asymmetric flared wing while keeping its face normals outward.
                data = mesh(side+name,[(-v.co.x,v.co.y,v.co.z) for v in data.vertices],
                            [tuple(reversed(p.vertices)) for p in data.polygons])
            mount(side+name,data)
        for row,(x,z0,count) in enumerate(((.675,-.218,5),(.79,-.14,4),(.888,.064,2))):
            for i in range(count):
                pos = (sign*x,-.284,z0+i*.11)
                label = f"{side} {row+1}.{i+1}"
                mount(label+" socket",socket,pos)
                mount(label+" lamp",lamp,pos)

    # Each assembly turns about its local X axle. Space labels by whole tenths of a turn.
    n = 100
    profile = [(-.241,.302),(-.241,.317),(-.235,.324),(-.228,.326),
               (.228,.326),(.235,.324),(.241,.317),(.241,.302)]
    v = [(x,-r*cos(i*tau/n),r*sin(i*tau/n)) for x,r in profile for i in range(n)]
    f = [tuple(range(n)),tuple(reversed(range(len(v)-n,len(v))))]
    for k in range(0,len(v)-n,n):
        for i in range(n):
            j = (i+1)%n
            f.append((k+i,k+n+i,k+n+j,k+j))
    barrel = mesh("Porcelain drum",v,f)
    for poly in list(barrel.polygons)[2:]:
        poly.use_smooth = True
    ticket = casting("Shield",[(d,[(x*s,z*s) for x,z in (
        (0,-.085),(.04,-.072),(.103,-.061),(.116,-.045),(.116,.056),(.10,.071),
        (.028,.076),(0,.084),(-.028,.076),(-.10,.071),(-.116,.056),(-.116,-.045),
        (-.103,-.061),(-.04,-.072))]) for d,s in ((-.309,1),(-.33,1),(-.335,.965))])
    for label,x in (("Outcome",-.26),("Multiplier",.26)):
        axle = mount(label+" axle",None,(x,0,0))
        axle.empty_display_size = .06
        mount(label+" drum",barrel,parent=axle)
        for step in (-1,0,1):
            a = step*tau/10
            if x < 0 and step:
                plate = mount(label+" shield "+str(step),ticket,parent=axle)
                plate.rotation_euler.x = -a
            if x < 0 and not step:
                plaque = casting("Payday field",[(d,_rect(.196-s,.094-s,.027-s)) for d,s in
                                                  ((-.307,0),(-.325,0),(-.328,.004))])
                mount("Payday field",plaque,parent=axle)
                coins = bonuses.build("Payday",clay)
                coins.name = "Reels | Stacked coins"
                relief = mount("Stacked coins",coins,(0,-.326,.038),axle)
                relief.scale = (.00112,)*3
                relief.rotation_euler.x = pi/2
            text = (("1","PAYDAY","10") if x < 0 else ("10x","2x","3x"))[step+1]
            font = bpy.data.curves.new("Reels | "+text,'FONT')
            font.body = text
            font.align_x, font.align_y = 'CENTER','CENTER'
            font.size = .085 if text == "PAYDAY" else (.162 if x < 0 else .19)
            font.extrude = .010 if x < 0 else .016
            font.bevel_depth = .002 if text == "PAYDAY" else .004
            font.resolution_u, font.bevel_resolution = 5,2
            font.materials.append(clay)
            d = .342 if x < 0 and step else .33
            pos = (0,-d*cos(a),d*sin(a) - (.056 if text == "PAYDAY" else 0))
            type_obj = mount(text,font,pos,axle)
            type_obj.rotation_euler.x = pi/2-a
