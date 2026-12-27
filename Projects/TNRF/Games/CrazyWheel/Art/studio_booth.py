# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_booth.py
#  Description: Model the twin Payday multiplier cabinet, recessed coin table and illuminated alcove for the studio.
# ======================================================================================================================

from math import atan2, cos, pi, radians, sin, tau

import bpy


def _round(w, h, r):
    loop = []
    for i,(sx,sz) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for j in range(6):
            a = pi/2*(i+j/5)
            loop.append((sx*(w-r)+r*cos(a),sz*(h-r)+r*sin(a)))
    return loop


def _shell(label, sections, clay):
    # Follow the cross sections towards the camera and back into any recessed face.
    n = len(sections[0][1])
    vertices = [(x,y,z) for y,loop in sections for x,z in loop]
    faces = [tuple(reversed(range(n))),tuple(range(len(vertices)-n,len(vertices)))]
    for a in range(0,len(vertices)-n,n):
        for i in range(n):
            j = (i+1)%n
            faces.append((a+i,a+j,a+n+j,a+n+i))
    mesh = bpy.data.meshes.new("Payday | "+label)
    mesh.from_pydata(vertices,[],faces)
    mesh.materials.append(clay)
    mesh.update()
    return mesh


def cradle(collection, clay):
    # The handset is aligned to the studio, while the booth faces 16.3 degrees
    # inwards. Keep the saddle square to the grip. Offsets are in millimetres
    # from the centre of the fitting on the 919 mm apron.
    yaw = -radians(16.3)
    def fit(name, sections, x=0, y=0, z=0, tilt=-pi/2):
        label = "Cradle " + name
        data = _shell(label,[(v*.001,[(a*.001,b*.001) for a,b in loop])
                             for v,loop in sections],clay)
        obj = bpy.data.objects.new("Payday | "+label,data)
        x,y = .390+x*.001, -.274+y*.001
        obj.location = (x*cos(yaw)-y*sin(yaw),x*sin(yaw)+y*cos(yaw),.919+z*.001)
        obj.rotation_euler = (tilt,0,yaw)
        collection.objects.link(obj)

    # A shallow shoe follows the rounded brass rim. The broad end carries
    # the cable ferrule. The narrower end leaves room for her wrist.
    edge = [(68,21),(65,32),(57,38),(38,43),(-48,48),(-61,44),(-68,34),
            (-68,-35),(-63,-48),(-48,-56),(-15,-71),(0,-72),(14,-67),
            (58,-38),(65,-31),(68,-23)]
    fit("foot",[(-h,[(x*s,y*s) for x,y in edge]) for h,s in
                ((-3,.97),(2,1),(8,1),(12,.94),(13,.86),(13,.80),(14,.77))])

    # The handle end rests on the flat rubber pad. On the plug end, a lined
    # U-shaped fork carries the horizontal barrel and leaves its cable free.
    fit("heel",[(-h,_round(w,d,r)) for h,w,d,r in
                ((12,23,28,12),(16,23,28,12),(22,20,25,10),(28,20,25,10),
                 (29,18,23,9),(31,17,22,8))],x=44)
    fit("saddle",[(-h,_round(w,d,r)) for h,w,d,r in
                  ((12,18,35,8),(18,18,35,8),(32,14,32,6),(51,13,32,5),
                   (53,10,30,4),(54,10,30,4))],x=-49)
    # Lower the front lip so the jack swings clear on the way out.
    for side,name,lip in ((-1,"front",61),(1,"back",79)):
        fit(name,[(-h,_round(w,d,r)) for h,w,d,r in
                  ((11,14,8,4),(26,14,9,4),(lip-17,10,8,5),(lip-3,9,7,5),(lip,7,5,3))],
            x=-46,y=side*41)
    fit("neck",[(-h,_round(w,d,r)) for h,w,d,r in
                ((4,15,19,8),(9,15,19,8),(22,13,18,7),(28,10,15,6))],y=-54)
    fit("ferrule",[(v,[(r*cos(i*tau/16),r*sin(i*tau/16)) for i in range(16)])
                    for v,r in ((-64,10),(-72,11),(-75,11),(-77,8),(-82,8),(-89,6))],
        z=17,tilt=0)


def build(collection, clay):
    def mount(label, data, x, y, z, parent=None, tilt=0):
        obj = bpy.data.objects.new("Payday | "+label,data)
        obj.parent = parent
        obj.location = (x,y,z)
        obj.rotation_euler.x = tilt
        collection.objects.link(obj)
        return obj

    def plate(label,w,h,r,depth,bevel):
        return _shell(label, [(y,_round(w-d,h-d,r-d)) for y,d in (
            (depth,0),(bevel,0),(.25*bevel,.31*bevel),(0,bevel))],clay)

    def turned(label,profile,n=64):
        return _shell(label,[(y,[(r*cos(tau*i/n),r*sin(tau*i/n)) for i in range(n)])
                             for y,r in profile],clay)

    def text(label,body,size,depth,x,y,z,parent=None):
        data = bpy.data.curves.new("Payday | "+label,'FONT')
        data.body = body
        data.align_x, data.align_y = 'CENTER','CENTER'
        data.size, data.extrude, data.bevel_depth = size,depth,.13*depth
        data.bevel_resolution, data.resolution_u = 1,6
        data.materials.append(clay)
        mount(label,data,x,y,z,parent,pi/2)

    # The rear tiles stop at the narrow sign pier so the next game is visible.
    mount("Alcove",plate("Alcove",1.00,1.29,.065,.049,.012),-.18,.44,1.29)
    tile = plate("Tile",.152,.152,.046,.025,.009)
    for row in range(8):
        for col in range(6):
            mount(f"Tile {row+1}.{col+1}",tile,-.98+.32*col,.421,.17+.32*row)
    mount("Sign pier",plate("Pier",.16,1.294,.051,.133,.02),.682,.296,1.294)
    # The pointed ends, small shoulder scrolls and centre flare are cut into the plaque itself.
    edge = [(0,1),(.047,.952),(.104,.965),(.094,.893),(.094,.075),(.13,0)]
    edge += [(x,-z) for x,z in reversed(edge[:-1])]
    sign = [(x,z) for x,z in reversed(edge)]+[(-x,z) for x,z in edge[1:-1]]
    plaque = _shell("Scalloped frame",[(y,[(x*s,z*t) for x,z in sign]) for y,s,t in
                   ((.305,1,.796),(.232,1,.796),(.219,.955,.79),(.218,.858,.778),
                    (.231,.81,.765),(.237,.79,.759))],clay)
    mount("Scalloped frame",plaque,.682,0,1.494)
    for i,char in enumerate("PAYDAY"):
        text("Sign "+str(i),char,.174,.016,.682,.236,2.078-i*.234)

    # The panel sits behind a pair of light rails. Each disc has a rolled rim,
    # a recessed face, a ring of minted beads and independently editable type.
    mount("Cabinet",plate("Cabinet",.459,1.10,.075,.26,.025),0,.158,1.101)
    mount("Multiplier board",plate("Board",.406,.608,.039,.041,.015),0,.119,1.505)
    disc = turned("Medallion",[(.010,.225),(-.007,.247),(-.035,.247),(-.045,.239),
                  (-.047,.226),(-.042,.217),(-.043,.201),(-.036,.194),(-.030,.190)],80)
    stud = turned("Bead",[(.002,.007),(-.003,.007),(-.006,.004)],8)
    for label,amount,z in (("Top","9x",1.795),("Bottom","2x",1.234)):
        root = mount(label+" coin",disc,0,.113,z)
        text(label+" multiplier",amount,.218,.015,0,-.037,0,root)
        for i in range(56):
            a = i*tau/56
            mount(f"{label} bead {i:02d}",stud,.209*cos(a),-.043,.209*sin(a),root)

    lamp = turned("Bulb",[(.002,.022),(-.006,.022),(-.013,.019),(-.017,.012)],12)
    rail = plate("Upright",.036,.559,.026,.146,.008)
    ramp = plate("Ramp",.036,.189,.022,.078,.008)
    for side in (-1,1):
        x = side*.432
        mount("Upright",rail,x,.047,1.552)
        for i in range(10):
            mount("Rail lamp",lamp,x,.047,1.059+i*.108)
        # The light strip follows the incline from the ledge up to the display.
        tilt = -atan2(.348,.143)
        mount("Ramp",ramp,x,-.119,.991,tilt=tilt)
        for i in range(4):
            t = .102*i-.15
            mount("Ramp lamp",lamp,x,-.119-t*sin(tilt),.991+t*cos(tilt),tilt=tilt)

    hood = mount("Tilted canopy",plate("Canopy",.471,.14,.032,.23,.015),
                 0,.017,2.195,tilt=.41)
    mount("Title field",plate("Title field",.398,.09,.022,.016,.006),0,-.006,-.028,hood)
    text("Marquee left","FLIP",.123,.009,-.211,-.011,-.029,hood)
    text("Marquee right","SHIFT",.117,.009,.201,-.011,-.029,hood)
    seal = turned("Seal",[(.003,.053),(-.009,.053),(-.014,.044),(-.009,.038)],32)
    mount("Seal",seal,-.02,-.01,-.029,hood)
    for i in range(8):
        mount("Crown lamp",lamp,-.427+i*.122,0,.102,hood)
    for side in (-1,1):
        for z in (.006,-.09):
            mount("Side lamp",lamp,side*.433,0,z,hood)
    beacon = turned("Beacon",[(.071,.076),(0,.082),(-.012,.082),(-.016,.071),
                    (-.097,.069),(-.114,.060),(-.124,.041),(-.127,.018)],32)
    mount("Beacon",beacon,0,.137,2.306,tilt=-pi/2)

    # Rounded barrel, twin inset bands and a single continuous return into
    # the coin well, with no flat panel running underneath its opening.
    # After the X tilt, negative offsets project towards the apron lights
    # and the plunger, in front of the cabinet.
    def contour(w,d,offset=-.12,power=.61):
        def curve(x):
            return x*abs(x)**(power-1) if abs(x)>1e-8 else 0
        return [(w*curve(cos(i*tau/80)),offset+d*curve(sin(i*tau/80))) for i in range(80)]

    barrel = [(-z,contour(w,d)) for z,w,d in (
        (0,.394,.280),(.03,.428,.314),(.088,.428,.314),(.102,.411,.296),
        (.16,.411,.296),(.18,.423,.308),(.528,.444,.328),(.55,.432,.319),
        (.606,.432,.319),(.622,.451,.337),(.819,.468,.352),(.844,.476,.364),
        (.89,.476,.364),(.911,.469,.357),(.919,.460,.348))]
    barrel.extend((-z,contour(w,d,-.101,1)) for z,w,d in (
        (.919,.379,.224),(.914,.365,.213),(.901,.359,.205),
        (.869,.352,.198),(.853,.332,.178),(.847,.307,.161)))
    mount("Coin well",_shell("Coin well",barrel,clay),0,0,0,tilt=-pi/2)
    for i in range(13):
        a = .40+2.34*i/12
        x,y = .433*cos(a),-.114-.299*sin(a)
        if (x-.29)**2+(y+.37)**2 > .011:
            mount("Apron lamp",lamp,x,y,.919,tilt=-pi/2)
    cradle(collection,clay)
