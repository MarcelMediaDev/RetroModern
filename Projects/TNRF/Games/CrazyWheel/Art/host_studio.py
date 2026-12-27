# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/host_studio.py
#  Description: Build the editable presenter, fitted UV skin and studio performance in Blender.
# ======================================================================================================================

"""Run in background Blender with -- clay, skin, export or motion."""
import json
import math
from pathlib import Path
import sys
import bpy
from mathutils import Vector, Quaternion

sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
OUT=ART.parents[4]/'Build/CrazyWheelStudioPreview'
sys.path.insert(0,str(ART))
import host_tailor

zero=(0,0,0)
pivots={'Base':(None,zero),'Jacket':('Base',(0,.971,0)),'Head':('Jacket',(0,.569,0)),
        'Pony':('Head',zero),'Eyes':('Head',zero),'Mouth':('Head',zero),
        'Free':('LowerL',(0,-.253,0)),'Grip':('LowerL',(0,-.253,0)),
        'FreeR':('LowerR',(0,-.253,0)),'Remote':('LowerR',(0,-.253,0)),
        'Switch':('Remote',zero),'Thumb':('Remote',zero),'Signal':('Remote',zero),
        'Dock':(None,zero)}
for side,s in [('L',1),('R',-1)]:
    pivots['Upper'+side]=('Jacket',(.186*s,.429,0))
    pivots['Lower'+side]=('Upper'+side,(0,-.282,0))
    pivots['Mic'+side]=('Lower'+side,(0,-.253,0))
    pivots['Thigh'+side]=('Base',(.088*s,.898,0))
    pivots['Shin'+side]=('Thigh'+side,(0,-.405,0))
    pivots['Foot'+side]=('Shin'+side,(0,-.381,0))

def axis(v):
    return v[0],-v[2],v[1]


def build_mesh(name,cell,material):
    verts,indices=cell
    mesh=bpy.data.meshes.new(name)
    verts=list(verts)
    faces=list(zip(*([iter(indices)]*3)))
    mesh.from_pydata([axis(v) for v in verts],[],faces)
    mesh.update()
    for poly in mesh.polygons:poly.use_smooth=True
    mesh.normals_split_custom_set_from_vertices([axis(v[3:6]) for v in verts])
    uv=mesh.uv_layers.new(name='Studio skin')
    for loop in mesh.loops:
        v=verts[loop.vertex_index]
        uv.data[loop.index].uv=(v[9],1-v[10])
    mesh.materials.append(material)
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def viewport(scene,mode):
    clay=mode=='clay'
    def shade(sh):
        sh.light='STUDIO'
        sh.studio_light='paint.sl' if not clay else 'studio.sl'
        sh.color_type='SINGLE' if clay else 'TEXTURE'
        sh.single_color=(.78,.8,.83)
        sh.show_specular_highlight=clay
        sh.show_cavity=False
        sh.cavity_type='BOTH' if clay else 'WORLD'
        sh.curvature_ridge_factor=.45
        sh.curvature_valley_factor=.65
        sh.cavity_ridge_factor=.3
        sh.cavity_valley_factor=1.1
        sh.background_type='WORLD'
    scene.render.engine='BLENDER_WORKBENCH'
    scene.view_settings.view_transform='Standard'
    world=bpy.data.worlds.new('Slate')
    world.color=(.025,.04,.055)
    scene.world=world
    shade(scene.display.shading)
    d=bpy.data.cameras.new('Portrait')
    cam=bpy.data.objects.new('Portrait',d)
    scene.collection.objects.link(cam)
    d.type='ORTHO'
    cam.location=(0,-6,.939)
    cam.rotation_euler.x=math.pi/2
    d.ortho_scale=1.978
    scene.camera=cam
    scene.render.resolution_x=750
    scene.render.resolution_y=1152
    scene.render.resolution_percentage=100
    for area in bpy.context.screen.areas:
        if area.type!='VIEW_3D':continue
        s=area.spaces.active
        s.overlay.show_overlays=False
        s.show_region_toolbar=False
        s.shading.type='SOLID'
        shade(s.shading)
        v=s.region_3d
        v.view_location=(0,0,.934)
        v.view_rotation=Vector((.16,-1,.03)).to_track_quat('Z','Y')
        v.view_perspective='ORTHO'
        v.view_distance=3.0
    return cam


def export_parts(parts):
    import export
    # Moving contact crosses porcelain, coloured mats and brass. A few
    # concentric, alpha-blended ellipses darken whatever is beneath the
    # shoes. Keep the up normal for consistent opacity through turns.
    surface,tri={},[]
    for rx,rz in ((.257,.20),(.174,.137),(.107,.085)):
        base=len(surface)
        for i in range(32):
            a=i*math.tau/32
            pt=(rx*math.cos(a),0,rz*math.sin(a))
            surface[pt+(0,1,0,1,1,1,0,0)]=base+i
            if i>=2:tri.extend((base,base+i,base+i-1))
    parts['Shadow']=(surface,tri)
    # Register each stationary patch against the floor's Sweep channel.
    for name,ox,oz,yaw in [('FloorMark',-2.549,1.092,-23),
                           ('MasterMark',-2.9375,1.2005,-51)]:
        surface,tri={},[]
        cs,sn=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        for j in range(17):
            for i in range(25):
                x,z=(i-12)*.029,(j-8)*.034
                w=.92-.53*math.exp(-((x/.19)**2+(z/.134)**2))
                for s in (-1,1):
                    w*=1-.50*math.exp(-(((x-s*.093)/.064)**2+((z-.035)/.105)**2))
                w=.92-(.92-w)*min(1,min(i,j,24-i,16-j)/3)
                a,b=ox+cs*x+sn*z,oz+cs*z-sn*x
                index=len(surface)
                pt=(a,.003,b)
                surface[pt+(0,1,0,w,w,w,(7.5+a)/15.3,1-(3.7-b)/9.9)]=index
                if i and j:tri.extend((index-26,index-1,index,index-25,index-26,index))
        parts[name]=(surface,tri)
    export.MODEL=OUT/'Presenter'/'StudioHost.glb'
    export.write_model({'HostUV'+k:v for k,v in parts.items()},None)


def movement(scene,nodes,cam):
    # A local copy of the wheel serves as an exact hand-contact rig. Only the
    # presenter and her props export, the stage meshes remain untouched.
    frames=json.loads((OUT/'StudioPoses.json').read_bytes())
    scene.frame_start=1
    scene.frame_end=len(frames)
    scene.render.fps=30
    stage=set(scene.objects)
    bpy.ops.import_scene.gltf(filepath=str(ART.parent/'Assets/Models/CrazyWheel.glb'))
    wheel=set(scene.objects)-stage
    rotors=[o for o in wheel if o.name.startswith('Rotor')]
    assert len(rotors)==2
    # The actual booth shell is part of the production set. Crop only the
    # duplicate rehearsal context to keep the presenter's route unobstructed.
    import bmesh
    before=set(scene.objects)
    bpy.ops.import_scene.gltf(filepath=str(ART.parent/'Assets/Models/Studio.glb'))
    props=set(scene.objects)-before
    for o in props:
        if o.name not in ('Set','Payday'):
            bpy.data.objects.remove(o,do_unlink=True)
            continue
        bm=bmesh.new()
        bm.from_mesh(o.data)
        trim=[v for v in bm.verts if not (-4.89<v.co.x<-3.09 and -1.31<v.co.y<.35 and 0<v.co.z<3.16)]
        bmesh.ops.delete(bm,geom=trim,context='VERTS')
        bm.to_mesh(o.data)
        bm.free()
    for o in set(scene.objects)-stage:
        mat=bpy.data.materials.new('Studio prop • '+o.name)
        mat.diffuse_color=(.084,.106,.14,1) if o.name=='Payday' else (.32,.31,.26,1)
        o.data.materials.clear()
        o.data.materials.append(mat)
    for name,fr in [('Reach',31),('Catch',53),('Lift',61),('Pull down',70),('Release',82),('Stop',361),
                    ('Cross',388),('Mic pass',403),('Pick up',466),('Press',561),
                    ('Dock',632),('Return',646),('Home',725)]:
        scene.timeline_markers.new(name,frame=fr)
    for key,obj in nodes.items():
        obj.rotation_mode='QUATERNION'
        last=None
        for i,frame in enumerate(frames,1):
            row=frame[key]
            x,y,z,w=row['q']
            q=Quaternion((w,x,-z,y))
            if last is not None:q.make_compatible(last)
            last=q
            obj.location=axis(row['p'])
            obj.rotation_quaternion=q
            x,y,z=row['s']
            obj.scale=(x,z,y) if row['a'] else (0,0,0)
            for attr in ('location','rotation_quaternion','scale'):
                obj.keyframe_insert(data_path=attr,frame=i,group=key)
    for rotor in rotors:
        rotor.rotation_mode='XYZ'
        for i,frame in enumerate(frames,1):
            rotor.rotation_euler.y=-frame['wheel']
            rotor.keyframe_insert(data_path='rotation_euler',index=1,frame=i)
    for o in [*nodes.values(),*rotors]:
        act=o.animation_data.action
        for layer in act.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for key in curve.keyframe_points:
                            key.interpolation='CONSTANT' if curve.data_path=='scale' else 'LINEAR'
    scene.frame_set(31)
    scene.sync_mode='FRAME_DROP'
    cam.data.ortho_scale=4.8
    cam.location=(-2.52,-6,1.54)
    cam.rotation_euler=Vector((.54,6,-.55)).to_track_quat('-Z','Y').to_euler()
    scene.render.resolution_x=1280
    scene.render.resolution_y=720
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active.region_3d
            v.view_rotation=Vector((-.17,-1,.10)).to_track_quat('Z','Y')
            v.view_location=(-2.32,-.56,1.03)
            v.view_distance=3.44
    bpy.ops.object.select_all(action='DESELECT')


def main(mode):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    scene.name='Presenter   /   '+mode.title()
    material=bpy.data.materials.new('Wardrobe  •  Painted portrait and silk')
    material.use_nodes=True
    tree=material.node_tree
    paint=tree.nodes.new('ShaderNodeTexImage')
    paint.location=(-430,400)
    paint.image=bpy.data.images.load(str(ART/'PresenterPaint.png'))
    paint.image.pack()
    tree.nodes.active=paint
    tree.links.new(paint.outputs[0],tree.nodes.get('Principled BSDF').inputs[0])
    parts={}
    host_tailor.build(parts)
    import host_portrait, host_grips
    host_portrait.build(parts)
    host_grips.build(parts)
    if mode=='export':
        export_parts(parts)
        return
    skip={'Eyes','Grip','Remote','Thumb','Switch','Signal','Dock','MicL','Lead'}
    skip.add('MicR' if 'FreeR' in parts else 'FreeR')
    if mode=='motion':
        skip={'Lead'}
        for i in range(1,15):
            pivots['Lead'+str(i)]=(None,zero)
            parts['Lead'+str(i)]=parts['Lead']
    nodes={k:build_mesh(k,c,material) for k,c in parts.items() if k not in skip}
    for key,o in nodes.items():
        parent,p=pivots[key]
        if parent:o.parent=nodes[parent]
        o.location=axis(p)
    for sign,side in ((-1,'R'),(1,'L')):
        nodes['Upper'+side].rotation_euler.y=-sign*.335

    cam=viewport(scene,mode)
    if mode=='motion':movement(scene,nodes,cam)
    print('Triangles',sum(len(o.data.polygons) for o in nodes.values()))
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/('Presenter'+mode.title()+'.blend')))
    scene.render.filepath=str(OUT/('Host'+mode.title()+'.png'))
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    main(sys.argv[sys.argv.index('--')+1])
