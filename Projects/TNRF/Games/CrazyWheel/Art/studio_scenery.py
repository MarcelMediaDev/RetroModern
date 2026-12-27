# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_scenery.py
#  Description: Make the three-wing clay soundstage and the closed launch-room set.
# ======================================================================================================================

from math import sin, cos, pi, tau

import bpy

import studio_floor
import studio_portal
import studio_walls


# One metric grid for all the lenses. The drawing locates the wheel at (1067,820).
WEST, EAST, REAR, RETURN, FRONT = -2.92, 2.78, 6.01, .34, -3.55
LEFT, RIGHT = -7.28, 7.52
GATE = -1.67
HEIGHT = 4.45


def mount(group, name, mesh, point, parent=None):
    ob = bpy.data.objects.new(name,mesh)
    group.objects.link(ob)
    ob.parent = parent
    ob.location = point
    return ob


def box(group, material, name, x0,x1,y0,y1,z0,z1, roll=0, parent=None):
    verts = [(x,y,z) for z in (z0,z1) for x,y in ((x0,y0),(x1,y0),(x1,y1),(x0,y1))]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
    mesh.materials.append(material)
    mesh.update()
    obj = mount(group,name,mesh,(0,0,0),parent)
    if roll:
        bevel = obj.modifiers.new("Edge catch",'BEVEL')
        bevel.width,bevel.segments,bevel.harden_normals = roll,3,True
        obj.modifiers.new("Panel normals",'WEIGHTED_NORMAL')
    return obj


def lathe(group,material,name,point,profile,parent=None,n=48):
    verts = [(r*cos(tau*i/n),r*sin(tau*i/n),z) for r,z in profile for i in range(n)]
    faces = [tuple(reversed(range(n))),tuple(range(len(verts)-n,len(verts)))]
    for k in range(0,len(verts)-n,n):
        for i in range(n):
            j=(i+1)%n
            faces.append((k+i,k+j,k+j+n,k+i+n))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.materials.append(material)
    mesh.update()
    return mount(group,name,mesh,point,parent)


def room(stage,wall,porcelain,plaster):
    studio_floor.build(stage,porcelain,(WEST,EAST,FRONT,REAR),span=.84)
    box(stage,porcelain,"Apron | Payday",LEFT,WEST,FRONT,RETURN,-.075,0)
    box(stage,porcelain,"Apron | Cyclorama",EAST,RIGHT,-3.38,RETURN,-.075,0)
    # Reuse the two unrolled patterns up to the ends of the side walls. The
    # forward returns are open into the wings instead of continuing the box.
    studio_walls.build(wall,plaster,alcove=True)
    root = mount(wall,"Scallops | Three-sided return",None,(-.1175,RETURN-.945*1.8,0))
    root.scale = (.475,.945,HEIGHT/5)
    for o in wall.objects:
        if o!=root:
            o.parent = root

    def flat(name,x0,x1,y0,y1,z0=0,z1=HEIGHT):
        return box(wall,plaster,"Flat | "+name,x0,x1,y0,y1,z0,z1)
    flat("Back",WEST-.12,EAST+.12,REAR,REAR+.12)
    flat("Left",WEST-.12,WEST,RETURN,REAR)
    flat("Right",EAST,EAST+.12,RETURN,REAR)
    flat("Coin return",LEFT-.12,WEST-.12,RETURN,RETURN+.12)
    flat("Coin wing",LEFT-.12,LEFT,FRONT,RETURN)
    flat("Screen return",EAST+.12,RIGHT+.12,RETURN,RETURN+.12)
    flat("Screen wing",RIGHT,RIGHT+.12,-3.38,RETURN)
    flat("Screen rear",EAST+.12,RIGHT+.12,-3.50,-3.38)
    flat("Jamb A",EAST,EAST+.12,FRONT,GATE-.962)
    flat("Jamb B",EAST,EAST+.12,GATE+.962,RETURN)
    flat("Lintel",EAST,EAST+.12,GATE-.962,GATE+.962,2.69)
    # The near edge at centre is a camera opening as in the plan. The lens on
    # the left has its own low return below the bottom of the picture.
    flat("Low return",LEFT-.12,WEST,FRONT-.12,FRONT,0,.28)
    flat("Door return",1.37,EAST+.12,FRONT-.12,FRONT)
    box(stage,plaster,"Lens | Dolly plate",-3.68,-2.46,-4.34,FRONT,-.075,-.003)
    for x in (-3.55,-2.54):
        box(stage,porcelain,"Lens | Dolly rail",x,x+.028,-4.33,FRONT,-.01,.015,.004)
    for x0,x1 in ((LEFT,WEST),(EAST+.12,RIGHT)):
        box(wall,porcelain,"Return | Skirt",x0,x1,RETURN-.058,RETURN,0,.10,.012)
    for x in (WEST+.02,EAST-.02):
        box(wall,porcelain,"Lip | End cap",x-.083,x+.083,RETURN-.096,RETURN+.065,0,HEIGHT,.037)
    for j in range(7):
        x = LEFT+.3+.595*j
        box(wall,porcelain,"Booth | Fluted jamb",x-.03,x+.03,RETURN-.075,RETURN,.10,HEIGHT,.015)


def launch(group,clay,plaster):
    studio_portal.build(group,clay,trim_only=True)
    frame = mount(group,"Airlock | Arch",None,(EAST-6.1*.61,GATE-3.05*.52,0))
    frame.scale = (.61,.52,.78)
    for obj in group.objects:
        if obj != frame:
            obj.parent = frame
    # Separate sliding leaves park in pockets on the studio side of the cove.
    # Leave them closed at rest. A single parent per leaf keeps the centre
    # detail and its framing attached when checking the presenter route.
    for label,sign in (("Front",-1),("Back",1)):
        pivot = mount(group,"Airlock | "+label,None,(EAST+.214,GATE,0))
        pivot["open_offset_y"] = .83*sign
        def panel(name,a,b,z0,z1,x0,x1,finish=clay):
            y0,y1=sorted((a*sign,b*sign))
            box(group,finish,"Airlock | "+label+" "+name,x0,x1,y0,y1,z0,z1,.014,pivot)
        panel("leaf",.001,.992,.017,2.745,-.065,.058,plaster)
        panel("binding",.004,.056,.025,2.68,-.089,-.058)
        panel("long bead",.675,.705,.058,2.64,-.085,-.058)
        for j in range(8):
            z=.091+j*.302
            panel("flute",.105,.612,z,z+.262,-.095,-.061)
        panel("strike plate",.048,.212,1.005,1.566,-.115,-.08)
        panel("handle",.094,.144,1.096,1.475,-.168,-.106)
    # Seamless rolled screen, to receive the chroma material in the colour pass.
    profile=[(6.32,.002)]
    for i in range(21):
        a=pi*i/40
        profile.append((6.52+.55*sin(a),.552-.55*cos(a)))
    profile.append((7.07,3.04))
    verts=[(x,y,z) for x,z in profile for y in (-3.08,-.13)]
    faces=[(i,i+2,i+3,i+1) for i in range(0,len(verts)-2,2)]
    data=bpy.data.meshes.new("Cove | Sweep")
    data.from_pydata(verts,[],faces)
    data.materials.append(clay)
    data.update()
    for f in data.polygons:
        f.use_smooth=True
    screen = mount(group,data.name,data,(0,0,0))
    screen.modifiers.new("Panel thickness",'SOLIDIFY').thickness=.027
    for y in (-3.105,-.105):
        box(group,plaster,"Cove | Leg",7.03,7.24,y-.025,y+.025,0,3.12,.011)
    box(group,plaster,"Cove | Transom",7.03,7.24,-3.13,-.08,3.04,3.12,.016)
    x,y=5.62,-1.56
    lathe(group,plaster,"Launch | Plinth",(x,y,0),
          [(.31,0),(.33,.026),(.33,.062),(.295,.09),(.19,.145),(.153,.74),
           (.22,.803),(.253,.82),(.25,.868),(.227,.896)])
    lathe(group,clay,"Launch | Bezel",(x,y,.886),
          [(.213,0),(.219,.015),(.202,.034),(.182,.034),(.175,.022)])
    lathe(group,clay,"Launch | Push button",(x,y,.905),
          [(.152,0),(.152,.047),(.139,.068),(.108,.079),(.041,.083)])


def canopy(group,clay,plaster):
    # Mask the gap above the rear rake in the two low shots. Carry the seams
    # forward across the overhead soffit like the fluting over the board.
    box(group,plaster,"Ceiling | Coved return",WEST,EAST,1.33,REAR,HEIGHT,HEIGHT+.09)
    for i in range(-9,10):
        x=i*.30
        rib = box(group,clay,"Ceiling | Rib",-.018,.018,-2.23,2.23,-.024,.017,.011)
        rib.location=(x,3.715,HEIGHT)
        rib.rotation_euler.z=-.06*x
    box(group,clay,"Ceiling | Lintel",WEST,EAST,1.28,1.40,HEIGHT-.048,HEIGHT+.06,.020)


def gantry(group,clay,plaster):
    # The fly system sits behind the pointer. Two boxed arms carry the light
    # case out over the dial, leaving the drums free to turn on their own axes.
    box(group,plaster,"Fly bar | Bridge",WEST,EAST,.79,.96,4.37,4.45,.013)
    for x in (-.48,.48):
        box(group,plaster,"Fly bar | Return arm",x-.045,x+.045,.275,.96,4.048,4.126,.012)
        lathe(group,clay,"Fly bar | Stanchion",(x,.865,4.1),
              [(.072,0),(.072,.041),(.042,.075),(.042,.225),(.063,.241),(.063,.28)])
        box(group,plaster,"Fly bar | Brace",x-.04,x+.04,.28,.366,3.85,4.11,.01)
        box(group,clay,"Fly bar | Clamp",x-.074,x+.074,.722,1.018,4.356,4.485,.017)
    box(group,plaster,"Fly bar | Service case",-.83,.83,.452,1.29,3.20,3.914,.045)
    for i in range(13):
        x=(i-6)*.117
        box(group,clay,"Fly bar | Vent",x-.016,x+.016,1.284,1.302,3.28,3.69,.007)
