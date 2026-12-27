# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/warden_clay.py
#  Description: White review sculpt of the High Street sword warder in a fresh Blender scene.
# ======================================================================================================================

import bpy
from math import cos, sin, tau, pi
from mathutils import Vector
from pathlib import Path

scene=bpy.context.scene
if bpy.data.filepath and Path(bpy.data.filepath).name!='Warden_Clay.blend':
    raise RuntimeError("Open a fresh Blender file for the warder study")
for ob in list(scene.objects):
    bpy.data.objects.remove(ob,do_unlink=True)
for mesh in list(bpy.data.meshes):
    if not mesh.users: bpy.data.meshes.remove(mesh)
scene.name="High Street | The Gatekeeper"
clay=bpy.data.materials.get("White clay") or bpy.data.materials.new("White clay")
clay.diffuse_color=(.88,.88,.88,1)


def solid(name,rings,bevel=0):
    n=len(rings[0])
    verts=sum(rings,[])
    faces=[list(reversed(range(n))),list(range(len(verts)-n,len(verts)))]
    for i in range(0,len(verts)-n,n):
        for j in range(n):
            a,b=i+j,i+(j+1)%n
            faces.append((a,b,b+n,a+n))
    mesh=bpy.data.meshes.new(name)
    centre=sum(map(Vector,verts),Vector())/len(verts)
    mesh.from_pydata([Vector(p)-centre for p in verts],[],faces)
    mesh.update()
    ob=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(ob)
    ob.location=centre
    mesh.materials.append(clay)
    if bevel:
        mod=ob.modifiers.new("Chiselled edges","BEVEL")
        mod.width=bevel
        mod.segments=1
        mod.harden_normals=True
    return ob


def shape(name,rows,n=10,phase=0,edge=0):
    angles=[phase+tau*i/n for i in range(n)]
    return solid(name,[[(x+w*sin(t),y-d*cos(t),z) for t in angles] for z,w,d,x,y in rows],edge)


def lathe(name,rows,n=12):
    shape(name,[(z,r,r,0,0) for z,r in rows],n,pi/n)


def panel(name,outline,y,depth,edge=.025):
    if sum(x*z2-z*x2 for (x,z),(x2,z2) in zip(outline,outline[1:]+outline[:1]))>0:
        outline=outline[::-1]
    return solid(name,[[(x,v,z) for x,z in outline] for v in (y-depth/2,y+depth/2)],edge)


def brick(name,r,R,z,h,start,end):
    points=[(radius*cos(t),radius*sin(t)) for radius,t in [(r,start),(R,start),(R,end),(r,end)]]
    solid(name,[[(x,y,v) for x,y in points] for v in (z,z+h)],.018)


lathe("Foundation",[(0,1.94),(.11,2.04),(.19,2.04),(.25,1.97),(.27,1.88)],16)
lathe("Plinth",[(.22,1.57),(.48,1.57),(.56,1.5),(.62,1.5)],16)
for i in range(16):
    brick("Coping %02d"%i,1.49,1.94,.25,.17,i*pi/8+.006,(i+1)*pi/8-.006)
for i in range(8):
    a=pi*i/4
    brick("Course %02d"%i,.83,1.42,.6,.48,a-.38,a+.38)
lathe("Waist",[(.57,1.26),(1.05,1.26),(1.09,1.43),(1.2,1.43),(1.26,1.32),
               (1.33,1.31),(2.35,.94),(2.52,1),(2.61,1.11)],8)
for i in range(8):
    t=pi*i/4
    ob=panel("Buttress %02d"%i,[(-.19,.42),(.19,.42),(.16,1.45),(.075,2.36),(-.075,2.36),(-.16,1.45)],0,.28)
    for v in ob.data.vertices:
        v.co.y-=1.64-.285*(v.co.z+ob.location.z)
    ob.rotation_euler.z=t
lathe("Girdle",[(2.31,1),(2.36,1.07),(2.43,1.07),(2.48,1.02),(2.6,1.02),(2.68,1.13)],10)

shape("Cuirass",[(2.54,.98,.78,0,0),(2.91,1.13,.88,0,0),(3.62,1.39,.97,0,0),
                 (3.92,1.21,.88,0,.04),(4.14,.78,.66,0,.07)],12)
shape("Gorget",[(3.86,.75,.71,0,0),(4.04,.96,.81,0,0),(4.18,1,.85,0,0),
                (4.23,.91,.8,0,0)],12)
for s in (-1,1):
    def plate(label,points,y,depth,edge=.025):
        return panel(label,[(s*x,z) for x,z in points],y,depth,edge)
    for j in range(3):
        z=3.34+j*.28
        x=s*(1.21+j*.06)
        shape("Mantle %d"%j,[(z,.56,.62,x,0),(z+.08,.63,.69,x,0),
             (z+.15,.62,.68,x,0),(z+.44,.43,.55,x-s*.09,0)],8,pi/8)
    shape("Pauldron",[(4.03,.66,.74,s*1.31,0),(4.13,.68,.77,s*1.31,0),
        (4.42,.46,.54,s*1.22,0),(4.54,.16,.26,s*1.11,0)],8,pi/8)
    for j in range(3):
        x=1.94-.27*j
        z=4.97+.42*j
        plate("Pinion %d"%j,[(x-.53,3.85),(x-.04,4.21),(x+.26,z),(x-.19,z-.31),
            (x-.57,z-.41),(x-.69,4.09)],.39+.18*j,.26,.045)
        plate("Quill",[(x-.45,4.15),(x+.16,z-.15),(x-.22,z-.44)],.24+.18*j,.09,.012)
    plate("Breast flange",[(0,3.44),(1.13,3.94),(.9,4.12),(0,3.72)],-.86,.18)
    shape("Upper arm",[(2.76,.34,.34,s*1.16,-.53),(3.04,.44,.46,s*1.2,-.47),
        (3.66,.41,.41,s*1.25,-.14)],8)
    plate("Elbow",[(.95,2.64),(1.33,2.63),(1.6,2.95),(1.45,3.29),(1.13,3.34)],-.73,.51,.07)
    plate("Vambrace",[(1.32,2.82),(1.29,3.25),(.55,3.56),(.38,3.03),(.91,2.77)],-1,.61,.08)
    plate("Wrist trim",[(.39,2.95),(.6,2.89),(.78,3.55),(.55,3.64)],-1.14,.71,.04)
    plate("Gauntlet",[(.08,3.01),(.49,2.99),(.61,3.48),(.21,3.62),(.04,3.5)],-1.32,.49,.055)
    for k in range(3):
        h=3.04+.156*k
        plate("Knuckle",[(.05,h),(.35,h-.04),(.46,h+.07),(.33,h+.13),(.05,h+.15)],-1.57,.19,.031)
    plate("Thumb",[(.06,3.49),(.33,3.43),(.47,3.53),(.24,3.65),(.08,3.63)],-1.52,.22,.032)

shape("Visor recess",[(4.08,.62,.53,0,0),(4.9,.75,.61,0,0),(5.15,.67,.62,0,0)])
shape("Great helm",[(4.93,.88,.9,0,0),(5.06,.93,.95,0,0),(5.24,.85,.88,0,0),
    (5.55,.57,.63,0,.03),(5.72,.23,.37,0,.06)],12)
shape("Brow",[(4.94,.91,.97,0,0),(5.03,.98,1.01,0,0),(5.13,.92,.97,0,0)],12)
shape("Aventail",[(4.03,.65,.57,0,.06),(4.27,.86,.81,0,.06),(4.7,.88,.85,0,.05),
                  (4.78,.87,.88,0,.05)],12)
for s in (-1,1):
    plate("Cheek",[(.05,4.02),(.58,4.24),(.8,4.86),(.54,4.79),(.06,4.61)],-.71,.33,.04)
    plate("Brow point",[(.01,4.81),(.83,5.04),(.64,5.18),(.02,5.06)],-.89,.23)
    plate("Temple fin",[(.68,4.36),(.92,4.76),(1.15,5.47),(.72,5.09)],-.15,.48)
    for i in range(3):
        x=.17+i*.13
        plate("Vent rib",[(x,4.22+i*.049),(x+.065,4.58+i*.04),(x+.13,4.61+i*.04),
                         (x+.07,4.25+i*.049)],-.9,.1,.009)
shape("Nasal",[(3.99,.03,.06,0,-.84),(4.63,.14,.19,0,-.98),(5.13,.19,.16,0,-.97),
               (5.63,.1,.1,0,-.41)],4)
shape("Crest",[(5.14,.15,.43,0,-.5),(5.66,.18,.8,0,.05),
               (5.98,.11,.69,0,.24),(6.19,.045,.22,0,.65)],6)

shape("Greatsword",[(.48,.025,.015,0,-1.61),(1.02,.23,.1,0,-1.61),(2.39,.36,.16,0,-1.61),
                     (2.56,.29,.145,0,-1.61),(2.82,.3,.14,0,-1.61)],4)
panel("Fuller",[(0,.84),(-.074,2.3),(0,2.57),(.074,2.3)],-1.745,.07,.008)
shape("Grip",[(2.64,.13,.13,0,-1.49),(3.75,.13,.13,0,-1.42)],8)
for s in (-1,1):
    plate("Quillon",[(0,2.65),(.56,2.66),(.95,2.46),(.84,2.88),(.51,2.97),(0,2.87)],-1.57,.36,.04)
    plate("Guard ridge",[(.13,2.76),(.6,2.74),(.87,2.56),(.66,2.82)],-1.76,.09,.012)
panel("Socket",[(0,2.31),(-.35,2.76),(0,3.11),(.35,2.76)],-1.75,.22,.045)
shape("Heart",[(2.45,.01,.01,0,-1.87),(2.76,.234,.18,0,-1.87),(3,.01,.01,0,-1.87)],4)
shape("Pommel",[(3.56,.11,.11,0,-1.42),(3.66,.22,.22,0,-1.42),(3.74,.21,.21,0,-1.42),
                (3.94,.025,.025,0,-1.42)],8)

for s in (-1,1):
    plate("Back yoke",[(.05,3.44),(.97,4.1),(.85,3.66),(.17,3.13)],.85,.24)
    plate("Rear vane",[(.12,2.63),(.71,3.37),(.48,3.4),(.1,3.02)],.79,.17)


def hub(name,y,r,depth,n):
    ob=panel(name,[(r*sin(tau*i/n),3.42+r*cos(tau*i/n)) for i in range(n)],y,depth,.025)
    return ob


hub("Escapement",.98,.57,.25,12)
hub("Inset",1.11,.46,.09,12)
for i in range(8):
    t=pi*i/4
    x,z=.4*sin(t),3.42+.4*cos(t)
    panel("Dog",[(x-.052,z),(x,z+.076),(x+.052,z),(x,z-.076)],1.172,.065,.008)
panel("Rear socket",[(0,3.05),(.31,3.42),(0,3.79),(-.31,3.42)],1.17,.1)
shape("Counterweight",[(3.16,.01,.01,0,1.23),(3.42,.21,.14,0,1.23),(3.68,.01,.01,0,1.23)],4)

for area in bpy.context.screen.areas:
    if area.type!='VIEW_3D': continue
    space=area.spaces.active
    space.overlay.show_overlays=False
    sh=space.shading
    sh.type='SOLID'
    sh.color_type='MATERIAL'
    sh.studio_light='paint.sl'
    sh.show_cavity=True
    sh.cavity_type='BOTH'
    sh.show_shadows=True
    v=space.region_3d
    v.view_perspective='ORTHO'
    v.view_rotation=Vector((3,-10,3.5)).to_track_quat('Z','Y')
    v.view_location=(0,0,3.03)
    v.view_distance=11
    area.tag_redraw()

target=Path(__file__).resolve().with_name("Warden_Clay.blend")
if not target.exists():
    bpy.ops.wm.save_as_mainfile(filepath=str(target))

