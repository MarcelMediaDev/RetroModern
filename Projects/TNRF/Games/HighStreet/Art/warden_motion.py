# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/warden_motion.py
#  Description: Author the sword warder's firing cycle and staged collapse at 60 Hz.
# ======================================================================================================================

import bpy
from mathutils import Vector, Quaternion
from math import radians, sin, cos, pi, sqrt
from random import Random
from pathlib import Path
import sys

art=Path(__file__).resolve().parent
review=art.parents[4]/'Build/TowerReview'
scene=bpy.context.scene
assert Path(bpy.data.filepath).name=='Warden_Skin.blend'
assert len(scene.objects)==122
source=list(scene.objects)
scene.render.fps=60
scene.render.fps_base=1
scene.frame_start=1
scene.frame_end=132 if '--attack' in sys.argv else 330
scene.sync_mode='FRAME_DROP'
scene.name='Warder | The last watch'
rng=Random(71)
groups={}
pivot={}
zero=Vector((0,0,0))


def piece(o):
    k=o.name.split('.')[0]
    side='L' if o.location.x<0 else 'R'
    sign=-1 if side=='L' else 1
    if k in ('Foundation','Plinth') or k.startswith('Coping'): return 'Foot',zero
    if k.startswith(('Buttress','Course')): return k,o.location.copy()
    if k in ('Girdle','Waist'): return 'Drum',Vector((0,0,1.36))
    if k in ('Cuirass','Gorget','Breast flange','Back yoke','Rear vane'):
        return 'Body',Vector((0,0,3.33))
    if k in ('Inset','Escapement','Rear socket','Dog','Counterweight'):
        return 'Ratchet',Vector((0,1,3.42))
    if k.startswith('Pinion') or k=='Quill':
        return 'Wing '+side,Vector((sign*.95,.46,4.02))
    if k in ('Upper arm','Pauldron','Elbow') or k.startswith('Mantle'):
        return 'Shoulder '+side,Vector((sign*1.25,-.12,3.62))
    if k in ('Vambrace','Knuckle','Thumb','Gauntlet','Wrist trim'):
        return 'Fist '+side,Vector((sign*.83,-1.17,3.16))
    if k in ('Greatsword','Pommel','Grip','Heart','Fuller','Quillon','Guard ridge','Socket'):
        return 'Blade',Vector((0,-1.61,2.76))
    assert k in ('Great helm','Brow','Nasal','Cheek','Aventail','Brow point','Temple fin',
                 'Visor recess','Vent rib','Crest'),k
    return 'Helm',Vector((0,0,4.96))


for mesh in source:
    name,p=piece(mesh)
    if name not in groups:
        ctrl=bpy.data.objects.new(name+' pivot',None)
        scene.collection.objects.link(ctrl)
        ctrl.empty_display_size=.14
        ctrl.location=p
        ctrl.rotation_mode='QUATERNION'
        groups[name]=ctrl
        pivot[name]=p.copy()
    mesh.parent=groups[name]
    mesh.location-=p


def pose(k,f,offset=zero,angles=(0,0,0)):
    ob=groups[k]
    ob.location=pivot[k]+Vector(offset)
    q=Quaternion((0,0,1),radians(angles[2])) @ Quaternion((0,1,0),radians(angles[1])) @ Quaternion((1,0,0),radians(angles[0]))
    if q.dot(ob.rotation_quaternion)<0: q.negate()
    ob.rotation_quaternion=q
    ob.keyframe_insert('location',frame=f)
    ob.keyframe_insert('rotation_quaternion',frame=f)


def ready(f,lift,fan,nod,gear):
    pose('Helm',f,(0,.045*lift,.1*lift),(nod,0,0))
    pose('Body',f,(0,0,.075*lift))
    pose('Blade',f,(0,-.12*lift,.64*lift))
    pose('Ratchet',f,(0,0,.075*lift),(0,gear,0))
    for s,side in [(-1,'L'),(1,'R')]:
        pose('Shoulder '+side,f,(s*.055*lift,0,.17*lift),(-12*lift,0,0))
        pose('Fist '+side,f,(0,-.12*lift,.52*lift),(-9*lift,s*14*lift,0))
        pose('Wing '+side,f,(s*.08*fan,0,.09*lift),(-9*fan,s*31*fan,0))


for start in (1,67):
    scene.timeline_markers.new('Draw',frame=start)
    scene.timeline_markers.new('Release',frame=start+21)
    for key in [(0,0,0,0,0),(7,.18,.19,6,8),(16,.95,.75,-7,42),
                (19,1,.88,-9,48),(21,.12,1.07,8,78),(23,-.065,1.12,13,96),
                (28,.16,.72,-3,108),(36,.02,.48,3,86),(48,0,.09,0,91),(60,0,0,0,90)]:
        t,h,w,r,g=key
        ready(start+t,h,w,r,g+(90 if start==67 else 0))

for area in bpy.context.screen.areas:
    if area.type!='VIEW_3D': continue
    space=area.spaces.active
    space.overlay.show_overlays=False
    space.shading.color_type='TEXTURE'
    v=space.region_3d
    v.view_rotation=Vector((5,-10,5)).to_track_quat('Z','Y')
    v.view_distance=13.7
    v.view_location=(0,-.35,2.95)

# The waist buckles, the pauldrons tear away and the heavy helm lands last.
for f,name in [(138,'Breach'),(167,'Overload'),(178,'Rupture'),(220,'Impact'),(279,'Rubble')]:
    scene.timeline_markers.new(name,frame=f)
for f,h,w,r,g in [(137,0,0,0,180),(141,.25,.59,14,196),(150,.09,.19,5,182),
                  (162,.22,.38,4,204),(170,.34,.65,-4,212),(177,0,0,0,180)]:
    ready(f,h,w,r,g)
for f,z,r in [(137,0,0),(141,-.05,2),(149,0,0),(177,0,0),(187,-.24,-4),
              (202,-1.62,10),(208,-1.46,8),(216,-1.69,10)]:
    pose('Drum',f,(0,0,z),(0,r,0))


def tumble(k,launch,x,y,v,tilt,bed):
    # Ballistic travel followed by a short secondary bounce. Ground contact
    # uses the lowest transformed vertex, including off-centre pivots.
    base=pivot[k]
    if launch>178 and k!="Ratchet": pose(k,launch-1)
    points=[o.location+v.co for o in groups[k].children for v in o.data.vertices]
    def floor_z(a):
        q=Quaternion((0,0,1),radians(a[2])) @ Quaternion((0,1,0),radians(a[1])) @ Quaternion((1,0,0),radians(a[0]))
        return bed-min((q@pt).z for pt in points)
    height=floor_z(tilt)
    g=25
    duration=(v+sqrt(max(.01,v*v+2*g*(base.z-height))))/g
    frames=max(10,round(duration*60))
    for i in range(frames+1):
        t=i/frames
        angles=[a*t for a in tilt]
        if k=="Ratchet": angles[1]+=180*(1-t)
        rise=(height-base.z)*t+.5*g*duration**2*t*(1-t)
        pose(k,launch+i,(x*t,y*t,max(rise,floor_z(angles)-base.z if t>.5 else rise)),angles)
    for i in range(1,20):
        t=i/19
        a=[ang+sin(t*pi)*12 for ang in tilt]
        z=floor_z(a)-base.z+.21*abs(sin(t*pi*1.5))*(1-t)
        pose(k,launch+frames+i,(x*(1+.115*t),y*(1+.115*t),z),a)


for k in groups:
    if k.startswith(('Course','Buttress')):
        p=pivot[k]
        radial=Vector((p.x,p.y,0)).normalized()
        d=rng.uniform(.52,1.62)
        if k.startswith('Course'): d*=.72
        tilt=(-radial.y*87,radial.x*87,rng.uniform(-30,30))
        pose(k,177)
        tumble(k,178+rng.randrange(5),d*radial.x,d*radial.y,rng.uniform(1.9,4.3),tilt,.025)
for side,s in [('L',-1),('R',1)]:
    tumble('Wing '+side,178,s*2.25,1.1,3.1,(65,s*82,s*31),.03)
    tumble('Shoulder '+side,181,s*1.17,-.42,1.25,(75,s*57,19),.17)
    tumble('Fist '+side,179,s*1.12,-1.24,2.13,(99,-s*48,-s*35),.03)
tumble('Body',185,-.34,.42,-1.1,(-35,17,27),.71)
tumble('Blade',178,-.46,-1.17,2.8,(92,16,62),.1)
tumble('Helm',183,1.04,-1.25,2.37,(38,66,18),.57)
tumble('Ratchet',179,.49,1.73,2,(-101,198,13),.07)

fx=bpy.data.collections.new('Preview | charge, flare and debris')
scene.collection.children.link(fx)


def tint(label,rgb):
    mat=bpy.data.materials.new(label)
    mat.diffuse_color=(*rgb,1)
    return mat


cyan=tint('Arc',(.025,.76,1))
ice=tint('Hot centre',(.82,1,1))
amber=tint('Sparks',(1,.44,.047))
rubble=tint('Broken slate',(.19,.16,.12))
rock=tint('Fresh stone',(.46,.38,.26))


def shard(name,mat,direction=(0,0,1),ring=False):
    mesh=bpy.data.meshes.new(name)
    if ring:
        verts=[(r*cos(i*pi/16),r*sin(i*pi/16),0) for r in (.93,1) for i in range(32)]
        faces=[(i,i+32,32+(i+1)%32,(i+1)%32) for i in range(32)]
    else:
        verts=[(1,0,0),(0,1,0),(-1,0,0),(0,-1,0),(0,0,1),(0,0,-1)]
        faces=[tri for i in range(4) for tri in ((i,(i+1)%4,4),((i+1)%4,i,5))]
    mesh.from_pydata(verts,[],faces)
    mesh.materials.append(mat)
    ob=bpy.data.objects.new(name,mesh)
    fx.objects.link(ob)
    ob.rotation_euler=Vector(direction).to_track_quat('Z','Y').to_euler()
    return ob


def key(o,f,p,w,h=None):
    o.location=p
    o.scale=(w,w,w if h is None else h)
    for field in ('scale','location'): o.keyframe_insert(field,frame=f)


def burst(f,p,count,length):
    for i in range(count):
        a=i*2.4
        d=Vector((cos(a),sin(a),rng.uniform(-.65,1.42))).normalized()
        s=shard('Splinter',rng.choice([ice,cyan,amber]),d)
        size=rng.uniform(.024,.067)
        travel=length*rng.uniform(.44,1.2)
        key(s,f-1,p,0)
        key(s,f+2,p+d*.42,size,.29)
        key(s,f+6,p+d*(travel*.69),size*.49,.17)
        key(s,f+rng.randrange(10,22),p+d*travel,0)


for frame in (22,88):
    point=Vector((0,-2.12,2.87))
    for i in range(9):
        a=i*2*pi/9
        d=Vector((sin(a),-.23,cos(a)))
        mote=shard('Draw',cyan,d)
        high=point+Vector((0,0,.56))
        key(mote,frame-18,high+d*1.63,0)
        key(mote,frame-10,high+d*.85,.045,.17)
        key(mote,frame-3,high,0)
    for color,radius in [(cyan,.37),(ice,.27)]:
        core=shard('Bolt',color,(0,-1,0))
        key(core,frame-13,point,0)
        key(core,frame-3,high,radius*.8)
        key(core,frame,point,radius,.55)
        key(core,frame+4,(0,-4.25,2.32),radius*.86,1.04)
        key(core,frame+10,(0,-7.45,1.5),0)
    wave=shard('Muzzle ring',ice,(0,-1,0),True)
    key(wave,frame-1,point,0)
    key(wave,frame+4,point,.85)
    key(wave,frame+9,point,1.22)
    key(wave,frame+10,point,0)
    burst(frame,point,14,1.69)

burst(139,Vector((0,-1.21,3.92)),12,1.54)
burst(178,Vector((0,0,3.1)),50,4)
for i in range(12):
    a=i*2.4
    d=Vector((cos(a),sin(a),rng.uniform(-.35,1)))
    beam=shard('Fault light',cyan if i%3 else ice,d)
    for f,r,w,h in [(153,0,0,0),(169,.89,.064,1.5),(179,1.72,.17,2.55),(189,3,0,0)]:
        key(beam,f,Vector((0,0,3))+d*r,w,h)
for f in (182,205,222):
    ring=shard('Ground pulse',cyan if f==182 else rock,ring=True)
    key(ring,f,(0,0,.56),0)
    key(ring,f+6,(0,0,.25),2.12)
    key(ring,f+16,(0,0,.05),4.2)
    key(ring,f+17,(0,0,.04),0)
    for i in range(19):
        a=i*2.4+f
        d=Vector((cos(a),sin(a),0))
        stone=shard('Chip',rng.choice([rock,rubble]),d)
        h=rng.uniform(.04,.17)
        r=rng.uniform(2.3,4.4)
        key(stone,f-1,d*1.12,0)
        key(stone,f+3,d*1.43+Vector((0,0,.86)),h,h*1.55)
        key(stone,f+8,d*(r*.71)+Vector((0,0,rng.uniform(.54,1.75))),h,h*1.55)
        key(stone,f+19,d*r+Vector((0,0,h)),h,h*1.55)
        key(stone,f+26,d*(r+.17)+Vector((0,0,h)),0)

for ob in [*fx.objects,*groups.values()]:
    if not ob.animation_data: continue
    for layer in ob.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for pt in curve.keyframe_points:
                        if ob in fx.objects.values() or pt.co.x>=177: pt.interpolation='LINEAR'

scene.frame_set(1)
target=review/'Attack.blend' if '--attack' in sys.argv else art/'Warden_Motion.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(target))

