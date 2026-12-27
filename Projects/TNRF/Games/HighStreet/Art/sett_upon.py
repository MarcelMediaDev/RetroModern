# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/sett_upon.py
#  Description: Stage Brockley's bite in Blender and bake its UV strip for the arena effect pool.
# ======================================================================================================================

import bpy
import json
from math import sin, cos, pi
from pathlib import Path
from mathutils import Vector

art=Path(__file__).resolve().parent
scene=bpy.context.scene
scene.frame_start,scene.frame_end=665,707
scene.frame_set(665)
scene.render.fps=30
layer=bpy.data.collections.new("Sett Upon | claw study")
scene.collection.children.link(layer)
for area in bpy.context.screen.areas:
    if area.type=="VIEW_3D":
        space=area.spaces.active
        space.overlay.show_overlays=False
        space.shading.type="SOLID"
        space.shading.color_type="TEXTURE"
        space.shading.light="FLAT"
        view=space.region_3d
        view.view_perspective="ORTHO"
        view.view_location=Vector((0,-1.32,1.34))
        view.view_rotation=Vector((4,4,-6)).to_track_quat("-Z","Y")
        view.view_distance=3.95

image=bpy.data.images.load(str(art.parent/"Assets/SettUpon.png"))
image.pack()
mat=bpy.data.materials.new("Sett Upon | hand-painted rake")
mat.use_nodes=True
nodes=mat.node_tree.nodes
tex=nodes.new('ShaderNodeTexImage')
tex.image=image
tex.location=(-520,250)
bsdf=nodes.get('Principled BSDF')
for channel,slot in [('Color','Base Color'),('Alpha','Alpha')]:
    mat.node_tree.links.new(tex.outputs[channel],bsdf.inputs[slot])
nodes.active=tex
mat.surface_render_method='BLENDED'

# The preview uses Blender -Y as the stroke's long axis. Serialize in game +Z.
# Local origin is the middle of the knuckle plate. The retracting axis
# points out of the fist, so flattening the steel never moves the sockets.
def gauntlet():
    rig=next(o for o in scene.objects if o.type=='ARMATURE')
    metal=[]
    for name,colour in [('Umber',(.13,.035,.009)),('Bronze',(.59,.25,.055)),
                        ('Bone',(.92,.69,.36)),('Edge',(1,.93,.72))]:
        m=bpy.data.materials.new(name)
        m.diffuse_color=(*colour,1)
        metal.append(m)
    points,faces,tones=[],[],[]
    for finger in (-1,0,1):
        start=len(points)
        for t,radius in [(0,.062),(.13,.075),(.21,.063),(.57,.056),(.85,.037),(1,.001)]:
            z=t*(.82-.16*abs(finger))
            for side in range(6):
                angle=side*pi/3
                points.append((radius*sin(angle)+.035*sin(pi*t),
                               -z,finger*(.113+t*.092)+radius*cos(angle)-.13*t*t))
            if t:
                end=len(points)-6
                for side in range(6):
                    a,b=end+side,end+(side+1)%6
                    faces.append((a-6,b-6,b,a))
                    tones.append((1 if side%2 else 0) if t<.22 else (3,2,1,1,2,3)[side])
    for hand,beats in [('HandL',[674,685]),('HandR',[680])]:
        mesh=bpy.data.meshes.new(hand+' | three hooked claws')
        mesh.from_pydata(points,[],faces)
        for m in metal: mesh.materials.append(m)
        for face,tone in zip(mesh.polygons,tones): face.material_index=tone
        mesh.update()
        obj=bpy.data.objects.new(hand+' | retractable talons',mesh)
        layer.objects.link(obj)
        bone=rig.data.bones[hand]
        obj.parent=rig
        obj.parent_type='BONE'
        obj.parent_bone=hand
        from mathutils import Matrix
        obj.matrix_parent_inverse=(bone.matrix_local@Matrix.Translation((0,bone.length,0))).inverted()
        obj.location=bone.head_local+Vector((-.05 if hand=='HandL' else .05,-.344,.028))
        for beat in beats:
            for delta,factor in [(-4,0),(-1,.91),(0,1),(1,.98),(4,0)]:
                obj.scale=(1 if factor else 0,max(.001,factor*(1 if beat==685 else .78)),1 if factor else 0)
                obj.keyframe_insert(data_path="scale",frame=beat+delta)
    mesh.calc_loop_triangles()
    return [[[*points[i],*metal[tones[tri.polygon_index]].diffuse_color[:3]] for i in tri.vertices]
            for tri in mesh.loop_triangles]

def ribbon(i):
    verts,uvs,faces=[],[],[]
    for j in range(21):
        f=j/20
        for sign in (-1,1):
            # Shape the silhouette in geometry and follow the dense pigment
            # through the tip, so the arena can use an opaque material.
            span=(.035+.24*sin(pi*f)**.72)*(1.12-.38*f)
            edge=sign*span*.5+.014*sin(23*f)*(1-f)
            verts.append((-.11*sin(pi*f)+edge,-f,.63*sin(pi*f)-.89*f+.34*edge))
            uvs.append((.29+.58*f,.466+sign*.061*(1-f**3)))
        n=j*2
        if n: faces.append((n-2,n,n+1,n-1))
    mesh=bpy.data.meshes.new("Sickle | UV sweep")
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    uv=mesh.uv_layers.new(name="Stroke")
    for loop in mesh.loops: uv.data[loop.index].uv=uvs[loop.vertex_index]
    mesh.materials.append(mat)
    obj=bpy.data.objects.new(["Outer","Fang","Inner"][i+1],mesh)
    layer.objects.link(obj)
    for frame,advance,trail,width in [(0,0,0,0),(2,.4,0,.7),(4,.88,0,1),(6,1,.04,.87),(9,1,.38,.51),(13,1,.99,0)]:
        reach=2.22-.32*abs(i)+.12*i
        obj.location=(-.68+i*.095-.36*advance-trail*.24,-1.25-trail*reach,1.88+i*.132-.62*trail)
        obj.scale=(.74*width,max(.001,(advance-trail)*reach),width)
        obj.rotation_euler.z=.083*i-.56+.21*advance
        for attr in ("location","rotation_euler","scale"):
            obj.keyframe_insert(data_path=attr,frame=682+frame+i)
    for beat,side in [(674,-1),(680,1)]:
        small=obj.copy()
        small.animation_data_clear()
        layer.objects.link(small)
        for dt,t in [(-2,0),(0,1),(2,.6),(3,0)]:
            small.location=(side*.64+i*.12,-1.35-.12*dt,1.98+i*.125)
            small.rotation_euler.z=side*.32+i*.1
            small.scale=(.37*t,.98*t,.44*t)
            for attr in ("location","scale"):
                small.keyframe_insert(data_path=attr,frame=beat+dt)
    if i==0:
        mesh.calc_loop_triangles()
        data=dict(talons=gauntlet(),points=[(x,z,-y,u,1-v) for (x,y,z),(u,v) in zip(verts,uvs)],
                  indices=[j for tri in mesh.loop_triangles for j in tri.vertices])
        tmp=art/"SettUpon.json.tmp"
        tmp.write_text(json.dumps(data,indent=2)+"\n")
        tmp.replace(art/"SettUpon.json")

def build():
    i=build.step
    build.step+=1
    if i<=1:
        ribbon(i)
        scene.frame_set(686)
        return .8
    scene.frame_set(686)
    bpy.ops.wm.save_as_mainfile(filepath=str(art/"SettUpon.blend"),copy=True)
    if not bpy.app.background and not bpy.context.screen.is_animation_playing:
        bpy.ops.screen.animation_play()
    return None

build.step=-1
if bpy.app.background:
    while build(): pass
else:
    bpy.app.timers.register(build,first_interval=1)
