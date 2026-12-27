# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/warden_salvo.py
#  Description: Preview the warder projectile and independent sparks at reduced speed.
# ======================================================================================================================

import bpy, runpy, math
from pathlib import Path
root=Path(__file__).resolve().parent
from mathutils import Vector
s=bpy.context.scene
s.frame_start,s.frame_end=1,75
s.frame_set(22)
s.render.fps=24
win=bpy.context.window_manager.windows[0]
area=next(a for a in win.screen.areas if a.type=='VIEW_3D')
v=area.spaces.active
v.overlay.show_overlays=False
v.shading.type='SOLID'
v.shading.color_type='TEXTURE'
v.shading.light='FLAT'
v.region_3d.view_rotation=Vector((12,-4,6)).to_track_quat('Z','Y')
v.region_3d.view_location=(0,-4,2.4)
v.region_3d.view_distance=13
v.region_3d.view_perspective='ORTHO'

from math import sin,pi,atan2
from mathutils import Quaternion
data=runpy.run_path(str(root/'impact.py'))
cells=data['geometry']()
for o in list(s.objects):
    if o.name.startswith('Salvo '): bpy.data.objects.remove(o,do_unlink=True)
def obj(k,n=0):
    verts,idx=cells["Teal"+k]
    pts=list(verts)
    mesh=bpy.data.meshes.new(k)
    mesh.from_pydata([(q[0],-q[2],q[1]) for q in pts],[],[idx[j:j+3] for j in range(0,len(idx),3)])
    o=bpy.data.objects.new('Salvo '+k+str(n),mesh)
    s.collection.objects.link(o)
    mats={}
    for poly in mesh.polygons:
        c=tuple(round(sum(pts[j][i] for j in poly.vertices)/3,3) for i in (6,7,8))
        if c not in mats:
            name='Enamel '+str(c)
            mat=bpy.data.materials.get(name) or bpy.data.materials.new(name)
            mat.diffuse_color=(*c,1)
            mats[c]=len(mesh.materials)
            mesh.materials.append(mat)
        poly.material_index=mats[c]
    o.rotation_mode='QUATERNION'
    return o
def key(o,f,location,size,tilt=0,spin=0):
    o.location=location
    o.scale=(size,)*3 if isinstance(size,(int,float)) else size
    o.rotation_quaternion=Quaternion((1,0,0),tilt)@Quaternion((0,0,1) if o.name.startswith('Salvo Seal') else (0,1,0),spin)
    for path in ['location','scale','rotation_quaternion']: o.keyframe_insert(path,frame=f)
seal,lance=[obj(k) for k in ['Seal','Lance']]
tails=[obj('Wake',i) for i in range(5)]
def point(t):
    return (0,-2-9*t,2.86-1.86*t+3.44*t*(1-t))
for f in range(1,67):
    t=(f-22)/21
    r=min(1,max(0,(f-2)/16))
    key(seal,f,point(0),(.3+1.2*r)*r if f<=22 else 1.5*max(0,1-(f-22)/9)**.65,pi/2,f*.09)
    key(lance,f,point(max(0,min(1,t))),1.15 if 0<=t<1 else .38*r**3 if t<0 else 0,atan2(1.86-3.44*(1-2*t),9),t*5)
    for j,o in enumerate(tails):
        q=t-.065*(j+1)
        r=max(0,1-j*.16)*max(0,min(1,1-(t-1)*5)) if 0<q<1 else 0
        key(o,f,point(max(0,min(1,q))),(r,1.3*r,r),atan2(1.86-3.44*(1-2*q),9))
# Simulate individual incandescent splinters at the time of contact.
for i in range(26):
    particle=obj('Ember',i+10)
    a=i*2.39996
    speed=3+14*(.5+.5*sin(11*i))
    vx,vy,vz=math.cos(a)*speed,sin(a)*speed-3,-.9+9.4*(.5+.5*sin(i*7))
    life=.2+.31*(.5+.5*sin(i*19))
    for f in range(42,76):
        t=(f-43)/60
        if t<0 or t>=life:
            key(particle,f,(0,-11,.82),0)
            continue
        d=(1-math.exp(-4*t))*.25
        h=.82+vz*t-16*t*t
        r=(1-t/life)**.75 if h>.05 else 0
        key(particle,f,(vx*d,-11+vy*d,max(.09,h)),(.64*r,(.14+1.28*r*r)*r,.64*r))
        particle.rotation_quaternion=Vector((vx*math.exp(-4*t),vy*math.exp(-4*t),vz-32*t)).to_track_quat('-Y','Z')
        particle.keyframe_insert('rotation_quaternion',frame=f)
    key(particle,1,(0,-11,.82),0)
s.view_settings.view_transform='Standard'
v.region_3d.view_distance=18.8
v.region_3d.view_location=(0,-5.9,2.1)
s.frame_set(33)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Warden_Salvo.blend'),copy=True)
