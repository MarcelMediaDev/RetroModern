# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/wheel.py
#  Description: Build the clay and finished Crazy Wheel models and render their review shots in background Blender.
# ======================================================================================================================

"""Run with blender --background --factory-startup --threads 2 --python-exit-code 1 --python wheel.py."""

import math
from math import sin, cos, pi, tau, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector

ART = Path(__file__).resolve().parent
sys.path.insert(0, str(ART))
sys.dont_write_bytecode = True
import bonuses
import clicker
import figures
import hub
import study

assert bpy.app.background, "Only run this builder in a clean background session."
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.render.fps = 60
Z = 1.385
PEG = 1.158
# Clockwise from twelve. A spacing study only, independent of the eventual game economy.
stops = (
    "Blast Off",1,5,2,10,1,2,1,5,"Pink Slip",1,2,
    1,10,2,1,5,1,"Payday",2,1,5,1,2,
    1,2,5,1,2,1,"The Vault",10,1,2,1,5,
    2,1,10,"Payday",1,2,1,5,1,2,1,2,
)
pitch = tau / len(stops)


def group(name):
    c = bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c


def paint(name, rgb):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    if not m.node_tree:
        m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = m.diffuse_color
    bsdf.inputs['Roughness'].default_value = .67
    if name.startswith("01"):
        occlusion = m.node_tree.nodes.new("ShaderNodeAmbientOcclusion")
        occlusion.location=(-460,200)
        occlusion.samples=4
        occlusion.inputs["Distance"].default_value=.077
        occlusion.inputs["Color"].default_value=m.diffuse_color
        m.node_tree.links.new(occlusion.outputs["Color"],bsdf.inputs["Base Color"])
    return m


clay = paint("01  /  Porcelain maquette", (.74, .745, .76))
paper = paint("02  /  Slate seamless", (.065, .075, .095))
frame = group("01    Fixed   |   stand & light housing")
dial = group("02    Rotor   |   panels & pegs")
faces = group("03    Tickets   |   replaceable reliefs")
captions = group("03b   Tickets   |   bonus lettering")
badge = group("04    Fixed   |   centre monogram")
bridge = group("05    Fixed   |   clicker & spring")
studio = group("06    Proof   |   non-exporting")


def node(name, data, collection, pos=(0,0,0), parent=None):
    o = bpy.data.objects.new(name, data)
    collection.objects.link(o)
    o.parent = parent
    o.location = pos
    if data is None:
        o.empty_display_size = .045
        o.empty_display_type = 'PLAIN_AXES'
    return o


def mesh(name, verts, polys, material=clay):
    m = bpy.data.meshes.new(name)
    m.from_pydata(verts, [], polys)
    m.materials.append(material)
    m.update()
    return m


def soften(o, width, segments=3):
    mod = o.modifiers.new("Machined edges",'BEVEL')
    mod.segments, mod.width, mod.harden_normals = segments, width, True
    o.modifiers.new("Broad faces",'WEIGHTED_NORMAL')
    return o


def plate(name, outline, front, back):
    # CCW in XZ, facing the viewer on -Y.
    n = len(outline)
    v = [(x,y,z) for y in (front,back) for x,z in outline]
    f = [tuple(range(n)), tuple(reversed(range(n,2*n)))]
    f.extend((i, i+n, (i+1)%n+n, (i+1)%n) for i in range(n))
    return mesh(name,v,f)


def block(name, x, y, z, w, d, h, bevel):
    a,b = w/2,h/2
    data = plate(name,[(-a,-b),(a,-b),(a,b),(-a,b)],-d/2,d/2)
    return soften(node(name,data,frame,(x,y,z)),bevel,4)


def turned(name, profile, count=192):
    # Profile runs out along the front, then back towards the axis.
    v, f = [], []
    for radius,y in profile:
        v.extend((radius*sin(i*tau/count),y,radius*cos(i*tau/count)) for i in range(count))
    for j in range(len(profile)):
        a,b = j*count, (j+1)%len(profile)*count
        for i in range(count):
            k = (i+1)%count
            f.append((a+i,a+k,b+k,b+i))
    m = mesh(name,v,f)
    for face in m.polygons:
        face.use_smooth = True
    return m


def disc(name, profile, count):
    # Closed lathed solid, flat ends.
    v, f = [], []
    for r,y in profile:
        v.extend((r*sin(i*tau/count),y,r*cos(i*tau/count)) for i in range(count))
    for a in range(0,len(v)-count,count):
        for i in range(count):
            k=(i+1)%count
            f.append((a+i,a+k,a+k+count,a+i+count))
    f.extend((tuple(reversed(range(count))),tuple(range(len(v)-count,len(v)))))
    m = mesh(name,v,f)
    for face in m.polygons:
        face.use_smooth = face.loop_total==4
    return m


# A low stepped floor shoe and a rear gantry carry the bearing and the overhead spring.
block("Rubber foot",0,.095,.015,.85,.70,.030,.011)
block("Plinth",0,.095,.058,.88,.72,.064,.020)
block("Recess",0,.095,.096,.79,.62,.016,.007)
block("Base cap",0,.095,.117,.81,.63,.026,.009)
block("Front shoe",0,.005,.143,.374,.277,.070,.012)
block("Mounting tongue",0,-.136,.150,.255,.018,.043,.006)
block("Spine",0,.254,1.376,.146,.144,2.534,.022)
for side in (-1,1):
    profile=[(.22,.126),(.392,.126),(.083,1.27),(.059,1.27)]
    if side < 0:
        profile=[(-x,z) for x,z in reversed(profile)]
    soften(node("Gantry strut",plate("Strut",profile,.204,.304),frame),.013)
    block("Upright piping",side*.059,.328,1.38,.012,.009,2.453,.004)
block("Header",0,.17,2.61,.132,.25,.07,.015)
centre = (0,0,Z)
node("Axle",disc("Axle",[(.19,-.015),(.19,.177),(.23,.185),(.23,.212),(.209,.223)],96),frame,centre)
node("Counterbore",disc("Counterbore",[(.18,.32),(.18,.342),(.171,.35),(.137,.35),(.13,.351),(.12,.365)],80),frame,centre)
node("Fixed rim",turned("Housing",[(1.205,-.028),(1.205,-.038),(1.209,-.041),(1.215,-.041),
    (1.217,-.038),(1.251,-.038),(1.253,-.040),(1.257,-.04),(1.26,-.035),
    (1.26,.131),(1.254,.149),(1.244,.155),(1.216,.155),(1.205,.15),(1.205,.14)]),frame,centre)
node("Diffuser",turned("Diffuser",[(1.217,-.037),(1.218,-.041),(1.221,-.044),(1.246,-.044),
    (1.25,-.041),(1.25,-.037)]),frame,centre)
rotor = node("SPIN   /   clockwise Y",None,dial,centre)
rotor["layout"] = "Clay spacing test only"
rotor["sector_count"] = len(stops)
rotor["peg_radius_m"] = PEG
node("Drum",turned("Annulus",[(.28,.023),(1.196,.023),(1.198,.026),(1.198,.11),
    (1.194,.12),(1.19,.123),(.29,.123),(.28,.118)]),dial,parent=rotor)
node("Bearing sleeve",turned("Bearing sleeve",[(.19,.026),(.28,.026),(.286,.03),(.286,.116),(.19,.116)],96),dial,parent=rotor)
node("Peg band",turned("Band",[(1.121,.002),(1.121,-.005),(1.125,-.009),(1.13,-.009),(1.133,-.005),
    (1.189,-.005),(1.191,-.011),(1.196,-.011),(1.199,-.006),(1.199,.024),(1.121,.024)]),dial,parent=rotor)
node("Inner race",turned("Race",[(.431,.001),(.465,.001),(.47,-.002),(.476,-.002),(.479,.001),
    (.479,.024),(.431,.024)]),dial,parent=rotor)
# Every hardware instance references the same mesh.
peg = disc("Mushroom pin",[(.005,-.102),(.011,-.10),(.015,-.096),(.016,-.092),(.016,-.088),
    (.014,-.085),(.014,-.023),(.018,-.021),(.018,-.016),(.019,-.014),(.022,-.013),
    (.023,-.011),(.023,-.006),(.021,-.004)],20)


def fan(name, inner, outer, half, front, back):
    outline=[]
    for radius,sign in ((outer,-1),(inner,1)):
        for i in range(7):
            a=sign*half*(i/3-1)
            outline.append((radius*sin(a),radius*cos(a)))
    return plate(name,outline,front,back)


slice_mesh = fan("Wedge",.477,1.12,pitch/2-.0018,0,.024)
shoe_mesh = fan("Pin backing",1.132,1.190,pitch/2-.002,-.0075,-.004)
piping = plate("Fine divider",[(-.0018,.478),(.0018,.478),(.003,1.12),(-.003,1.12)],-.002,.021)
# Mirror the two scalloped ends of the enamel plaques around the centre of the type.
def ticket(name,w,h,front,back):
    shoulder=[(w, h-.015), (w-.002, h-.008), (w-.007, h-.003),
              (w-.014, h-.001), (.025, h+.001), (.015, h+.004), (0, h+.012)]
    crown=shoulder+[(-x,z) for x,z in reversed(shoulder[:-1])]
    shape=crown+[(-x,-z) for x,z in crown]
    return plate(name,shape,front,back)


outer = ticket("Ticket edge",.054,.062,-.007,.001)
inner = ticket("Ticket face",.050,.057,-.010,-.006)
ticket_position = (0, 0, 1.037)


def fit_label(data):
    # All eight reliefs use a 74 mm cap height and sit 9 mm above the ticket face.
    xs, ys, zs = zip(*(v.co for v in data.vertices))
    x_mid, y_mid = (max(xs)+min(xs))/2, (max(ys)+min(ys))/2
    sy = .074/(max(ys)-min(ys))
    sx = min(.090/(max(xs)-min(xs)), sy)
    back, depth = min(zs), max(zs)-min(zs)
    for v in data.vertices:
        x,y,z = v.co
        v.co = ((x-x_mid)*sx, -.009-(z-back)*.010/depth, (y-y_mid)*sy)
    data.update()


def bonus_caption(kind):
    # The name narrows towards the axle. The separate keyline keeps it legible over the paint.
    title, family = {
        "Payday": ("PAYDAY", "georgiab.ttf"),
        "The Vault": ("THE VAULT", "impact.ttf"),
        "Pink Slip": ("Pink Slip", "georgiaz.ttf"),
        "Blast Off": ("BLAST OFF", "georgiab.ttf"),
    }[kind]
    font = bpy.data.fonts.load('C:/Windows/Fonts/'+family)
    layers = []
    for layer, roll in (("Keyline",.019), ("Ink",.003)):
        curve=bpy.data.curves.new("Lettering",'FONT')
        curve.font,curve.body,curve.extrude,curve.bevel_depth = font,title,.026,roll
        curve.space_character=1.07
        curve.resolution_u,curve.bevel_resolution=6,2
        temp=node("Type",curve,captions)
        graph=bpy.context.evaluated_depsgraph_get()
        data=bpy.data.meshes.new_from_object(temp.evaluated_get(graph))
        bpy.data.objects.remove(temp,do_unlink=True)
        bpy.data.curves.remove(curve)
        data.name=layer+" | "+kind
        data.materials.append(clay)
        layers.append(data)
    bpy.data.fonts.remove(font)
    xs,ys,_=zip(*(v.co for v in layers[0].vertices))
    left,width=min(xs),max(xs)-min(xs)
    mid,height=(max(ys)+min(ys))/2,max(ys)-min(ys)
    for mesh_data,top in zip(layers,(.004,.0075)):
        for v in mesh_data.vertices:
            x,y,z=v.co
            radius=.938-.414*(x-left)/width
            v.co=((y-mid)*radius*pitch*.80/height, -top-z*.113, radius)
        mesh_data.update()
    return layers


labels={}
names={}
for kind in dict.fromkeys(stops):
    if isinstance(kind, str):
        labels[kind] = bonuses.build(kind, clay)
        names[kind] = bonus_caption(kind)
    else:
        labels[kind] = figures.build(kind,clay)
    fit_label(labels[kind])
for i,kind in enumerate(stops):
    pivot=node(f"{i+1:02d}  /  {kind}",None,dial,parent=rotor)
    pivot.rotation_euler.y=i*pitch
    soften(node("Face",slice_mesh,dial,parent=pivot),.0016,2)
    soften(node("Backing",shoe_mesh,dial,parent=pivot),.001,2)
    split=node("Bead",piping,dial,parent=pivot)
    split.rotation_euler.y=pitch/2
    soften(split,.0009,2)
    node("Pin",peg,dial,(PEG*sin(pitch/2),0,PEG*cos(pitch/2)),pivot)
    for data in (outer,inner):
        soften(node(data.name,data,faces,ticket_position,pivot),.0018,2)
    label = node(labels[kind].name,labels[kind],faces,ticket_position,pivot)
    if isinstance(kind, str):
        soften(label,.00075,2)
        for layer in names[kind]:
            node(layer.name,layer,captions,parent=pivot)
    else:
        soften(label,.0008,2)

hub.build(clay,badge)
pointer=clicker.build(clay,bridge)

# A turntable demonstration, not a playable draw. Animate in radians without wrapping.
pull, finish, count = .6, 7.0, 64
speed = 2 * count * pitch / finish


def travel(t):
    if t <= 0:
        return 0
    if t < pull:
        return speed*t*t/(2*pull)
    q = min(1, (t-pull)/(finish-pull))
    return speed*(pull*.5 + (finish-pull)*(q-.5*q*q))


def contact(angle):
    # Treat the pin as a circle rolling along the blade flank then around its nose.
    tip = clicker.TIP_DISTANCE
    r = clicker.TIP_RADIUS+.014
    span = tip+clicker.SHOULDER_Z
    side = math.atan2(clicker.SHOULDER_X,span)+math.asin(
        (clicker.SHOULDER_RADIUS-clicker.TIP_RADIUS)/math.hypot(clicker.SHOULDER_X,span))
    phase=(angle+pitch/2)%pitch
    limit=0
    for a in (phase-pitch,phase):
        x=PEG*sin(a)
        down=clicker.PIVOT[2]-Z-PEG*cos(a)
        dist=math.hypot(x,down)
        if dist>=tip+r:
            continue
        delta=math.asin((tip*sin(side)+r)/dist)-side
        if dist*cos(delta)>tip+r*sin(side):
            delta=math.acos(min(1,(dist*dist+tip*tip-r*r)/(2*dist*tip)))
        limit=max(limit,math.atan2(x,down)+delta)
    return limit


def demo():
    scene.frame_start, scene.frame_end = 1, 475
    first=25
    steps=8
    deflection,velocity,angle=0,0,0
    hits=0
    dt=1/(scene.render.fps*steps)
    peak=0
    for sample in range((scene.frame_end-first)*steps+1):
        t=sample*dt
        previous=angle
        angle=travel(t)
        hits+=int(angle/pitch+.5)-int(previous/pitch+.5)
        velocity+=(-7300*deflection-133*velocity)*dt
        minimum=contact(angle)
        deflection=max(minimum,deflection+velocity*dt)
        if deflection==minimum:
            velocity=0
        peak=max(peak,deflection)
        frame=first+sample/steps
        if sample%steps==0:
            rotor.rotation_euler.y=angle
            rotor.keyframe_insert(data_path="rotation_euler",index=1,frame=frame)
        pointer.rotation_euler.y=-deflection
        pointer.keyframe_insert(data_path="rotation_euler",index=1,frame=frame)
    assert hits==count and deflection<.0001 and abs(angle-count*pitch)<1e-7
    print(f"Crossings {hits}, max lift {math.degrees(peak):.1f} degrees, stop {stops[-count%len(stops)]}")
    for index,label in [(1,"Hold"),(first,"Pull"),(61,"Release"),(445,"Settle")]:
        scene.timeline_markers.new(label,frame=index)
    scene.frame_set(1)


demo()
# A dark curved paper sweep makes the silhouette and contact shadows easy to judge.
path=[(-12,0),(2.6,0)]
for i in range(1,25):
    a=pi*i/48
    path.append((2.6+2*sin(a),2-2*cos(a)))
path.append((4.6,14))
paper_mesh=mesh("Sweep",[(x,y,z) for y,z in path for x in (-14,14)],
                [(i,i+1,i+3,i+2) for i in range(0,2*len(path)-2,2)],paper)
for f in paper_mesh.polygons:
    f.use_smooth=True
node("Seamless",paper_mesh,studio)
world=bpy.data.worlds.new("Grey stage")
scene.world=world
world.color=(.155,.17,.205)


def aim(o,target):
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()


for name,xyz,size,watts,colour in [
    ("Softbox",(-3.6,-1.95,4.2),1.65,480,(1,.94,.86)),
    ("Bounce",(3,-2.5,2.2),2.7,76,(.77,.87,1)),
    ("Rim",(1,1.6,4.6),1.6,550,(.835,.91,1))]:
    lamp=bpy.data.lights.new(name,'AREA')
    lamp.shape,lamp.size,lamp.energy,lamp.color='DISK',size,watts,colour
    aim(node(name,lamp,studio,xyz),(0,0,1.3))


def camera(name,src,at,lens):
    c=bpy.data.cameras.new(name)
    c.lens=lens
    c.clip_start=.01
    cam=node(name,c,studio,src)
    aim(cam,at)
    return cam


hero=camera("01   Broadcast",(0,-6.8,1.39),(0,0,1.373),79)
angle_cam=camera("02   Quarter",(3.85,-6.2,2.62),(0,.05,1.32),80)
detail=camera("03   Clicker",(.29,-1.57,2.76),(0,-.05,2.512),59)
scene.camera=hero
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=7
scene.cycles.max_bounces=3
scene.cycles.use_denoising=True
scene.cycles.use_adaptive_sampling=True
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.render.image_settings.file_format='PNG'
scene.render.filepath="//Review/"
scene.render.resolution_percentage=100
scene.render.resolution_x,scene.render.resolution_y=1280,1280
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
studio.hide_select=True
studio.hide_viewport=True
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type!='VIEW_3D':
            continue
        view=area.spaces.active
        view.overlay.show_overlays=False
        view.region_3d.view_rotation=hero.rotation_euler.to_quaternion()
        view.region_3d.view_perspective='ORTHO'
        view.region_3d.view_location=centre
        view.region_3d.view_distance=4.25
        view.shading.light='STUDIO'
        view.shading.color_type='MATERIAL'
        view.shading.show_cavity=True
        view.shading.cavity_type='BOTH'
        view.shading.show_shadows=True
        view.shading.show_object_outline=False

def render(view,name,x,y,frame):
    scene.frame_set(frame)
    scene.camera=view
    scene.render.resolution_x=x
    scene.render.resolution_y=y
    scene.render.filepath=str(ART/'Review'/name)
    bpy.ops.render.render(write_still=True)


if '--study' in sys.argv:
    study.apply(scene,rotor)
    scene.cycles.samples=4
    render(hero,"ColourDraft.png",960,960,1)
elif '--check' in sys.argv:
    scene.cycles.samples=4
    render(detail,"DetailDraft.png",860,500,44)
    render(angle_cam,"SideDraft.png",760,760,1)
elif '--draft' in sys.argv:
    scene.cycles.samples=3
    render(hero,"Draft.png",700,700,1)
elif '--model-only' in sys.argv:
    study.save_copy(ART/'CrazyWheel-Clay.blend')
else:
    study.save_copy(ART/'CrazyWheel-Clay.blend')
    render(hero,"Front.png",1280,1280,1)
    render(detail,"Contact.png",1400,810,44)
    render(angle_cam,"Quarter.png",1200,1200,1)
    study.save_colour(scene,rotor,ART)
    render(hero,"Colour.png",1440,1440,1)
    render(detail,"Numbers.png",1400,810,44)
