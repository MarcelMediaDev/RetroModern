# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/palette.py
#  Description: Batch painted geometry per material and district for the arena.
# ======================================================================================================================

import math
from math import sin, cos, tau
# The courier samples the same eased ramp in Arena.lua.
def plateau(x):
    t=max(0.,min(1.,(abs(x)-48.)/16.))
    return 2.4*t*t*(3.-2.*t)

def begin(name):
    global batch, district
    batch={}
    district=name
def mesh(name,verts,faces,color):
    v,f=batch.setdefault(color,([],[]))
    base=len(v)
    v.extend((x,y,z+plateau(x)) for x,y,z in verts)
    f.extend(tuple(i+base for i in face) for face in faces)
def box(name,p,d,c,yawRadians=0):
    x,y,z=p
    a,b,h=[k*.5 for k in d]
    u,w=cos(yawRadians),sin(yawRadians)
    mesh(name,[(x+i*u-j*w,y+i*w+j*u,z+k) for k in (-h,h) for i,j in ((-a,-b),(a,-b),(a,b),(-a,b))],
        [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],c)
def tube(name,a,b,r,s,c,n):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.orthogonal().normalized()
    v=axis.cross(u)
    ring=[u*cos(tau*i/n)+v*sin(tau*i/n) for i in range(n)]
    faces=[tuple(reversed(range(n)))]
    if s: faces.append(tuple(range(n,n*2)))
    for i in range(n):
        j=(i+1)%n
        faces.append((i,j,j+n,i+n) if s else (i,j,n))
    mesh(name,[a+t*r for t in ring]+([b+t*s for t in ring] if s else [b]),faces,c)
def cyl(name,p,r,s,h,c,sides=12):
    x,y,z=p
    tube(name,(x,y,z-h*.5),(x,y,z+h*.5),r,s,c,sides)
def beam(name,a,b,r,c,sides=8):
    tube(name,a,b,r,r,c,sides)
def finish():
    col=bpy.data.collections.get(district)
    if not col:
        col=bpy.data.collections.new(district)
        scene.collection.children.link(col)
    for obj in list(col.objects):
        data=obj.data
        bpy.data.objects.remove(obj,do_unlink=True)
        if data.users==0:bpy.data.meshes.remove(data)
    for color,(v,f) in batch.items():
        material=bpy.data.materials.get(color) or bpy.data.materials.new(color)
        rgb=bytes.fromhex(color.strip('#'))
        material.diffuse_color=tuple((k/255)**2.2 for k in rgb[:3])+(1,)
        data=bpy.data.meshes.new(district+color)
        data.from_pydata(v,[],f)
        data.validate()
        data.update()
        data.materials.append(material)
        col.objects.link(bpy.data.objects.new(district+color,data))
    bpy.context.view_layer.update()
