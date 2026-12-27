# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/orbital_unwrap.py
#  Description: Weld the orbital study, unwrap its surfaces, bake the paint guide and export game meshes.
# ======================================================================================================================

"""Run in Blender after orbital_model.py. Use --skin for the finished repaint."""
from pathlib import Path
from math import radians
import sys
import runpy
import bpy
import bmesh
import numpy as np
from mathutils import Vector

ART = Path(__file__).resolve().parent
WORK = ART.parents[4] / 'Build/CrazyWheelStudioPreview/Orbit'
ASSETS = ART.parent / 'Assets'
CLAY = ART / 'BlastOff-Clay.blend'
UV = ART / 'BlastOff-UV.blend'
SKIN = ART / 'BlastOff-Skin.blend'
# Reserve the top half for the long station arcs and the largest panels.
TILES = {'Station':(0,.5,1,.5), 'Gangway':(0,.25,.625,.25), 'Crystal':(.625,.25,.375,.25),
         'Podium':(0,0,.375,.25),'Comet':(.375,0,.25,.25),'Relay':(.625,0,.2,.25),
         'Basalt':(.825,0,.175,.25)}


def material(name):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    m.node_tree.nodes.clear()
    return m


def emission(m,output):
    tree=m.node_tree
    emit=tree.nodes.new('ShaderNodeEmission')
    out=tree.nodes.new('ShaderNodeOutputMaterial')
    emit.location=(360,0)
    out.location=(600,0)
    tree.links.new(output,emit.inputs[0])
    tree.links.new(emit.outputs[0],out.inputs['Surface'])


def studio_button(sc,clay):
    # Include the real plunger in the Blender study. Its pivot, mesh ID and
    # animation belong to the studio, so it stays out of the station export.
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.gltf(filepath=str(ASSETS/'Models/Studio.glb'))
    button=sc.objects['BlastButton']
    for obj in list(bpy.context.selected_objects):
        if obj!=button:
            bpy.data.objects.remove(obj,do_unlink=True)
    button.data.materials.clear()
    button.data.materials.append(clay)
    button.location=(6,0,0)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.data.orphans_purge(do_recursive=True)


def casting():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.name='01   Orbit   |   Arrival'
    sc.render.resolution_x=1536
    sc.render.resolution_y=864
    sc.render.resolution_percentage=100
    sc.view_settings.view_transform='Standard'
    bpy.ops.import_scene.gltf(filepath=str(WORK/'Foundry.glb'))
    cast=list(sc.objects)
    clay=bpy.data.materials.new('Porcelain maquette')
    clay.diffuse_color=(.89,.89,.89,1)
    for o in cast:
        data=o.data
        # Store the material guide per face corner before welding the
        # split normals, adjacent colour bands and two-sided fins.
        source=data.color_attributes[0]
        paint=data.color_attributes.new(name='Enamel',type='FLOAT_COLOR',domain='CORNER')
        for loop in data.loops:
            paint.data[loop.index].color=source.data[loop.vertex_index if source.domain=='POINT' else loop.index].color
        data.color_attributes.remove(source)
        data.color_attributes.active_color=data.color_attributes['Enamel']
        bm=bmesh.new()
        bm.from_mesh(data)
        bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.000001)
        bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=.0000001)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bm.to_mesh(data)
        bm.free()
        data.materials.clear()
        data.materials.append(clay)
        data.update()
        if data.has_custom_normals:
            bpy.context.view_layer.objects.active=o
            bpy.ops.mesh.customdata_custom_splitnormals_clear()
        o.location={'Comet':(8,13,16),'Relay':(9,-15,24),'Basalt':(8,15,8),
                    'Streak':(14,16,27),'Station':(6,0,0)}.get(o.name,(0,0,0))
    bpy.ops.import_scene.gltf(filepath=str(ASSETS/'Models/BlastStage.glb'))
    for o in list(bpy.context.selected_objects):
        o.data.materials.clear()
        o.data.materials.append(clay)
        o.location=(14.8,-1.56,15.2)
        o.scale=(11,11,11)
        if o.name=='BlastSky':
            o.location=(18.30,-1.56,14.95)
            o.scale=(1,1,1)
        if o.name.startswith(('BlastSky','BlastBurn','BlastChase')):
            o.hide_render=True
            o.hide_set(True)
    bpy.ops.object.select_all(action='DESELECT')
    studio_button(sc,clay)
    def framing(name,eye,target,angle):
        c=bpy.data.cameras.new(name)
        cam=bpy.data.objects.new(name,c)
        sc.collection.objects.link(cam)
        cam.location=eye
        cam.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
        c.sensor_fit='VERTICAL'
        c.angle_y=angle
        return cam
    sc.camera=framing('01   Glass walk',(1.43,-1.67,1.42),(10.6,-1.42,1.22),1.021)
    framing('02   Station',(-19,-1.56,14.42),(14.8,-1.56,14.42),.93)
    framing('03   Causeway',(1.5,-7,3.38),(7.4,-1.46,.35),.92)
    framing('04   Rocket',(2.3,11.3,17.2),(8,13,16),.54)
    sc.render.engine='BLENDER_WORKBENCH'
    sh=sc.display.shading
    sh.color_type='SINGLE'
    sh.single_color=(.90,.90,.90)
    sh.show_cavity=True
    sh.cavity_type='BOTH'
    sh.show_shadows=True
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.overlay.show_overlays=False
            a.spaces.active.region_3d.view_perspective='CAMERA'
            a.spaces.active.shading.color_type='MATERIAL'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(CLAY))
    return sc,cast


def chart(sc,cast):
    active=[]
    for obj in cast:
        if obj.name not in TILES:
            continue
        bpy.ops.object.select_all(action='DESELECT')
        bpy.context.view_layer.objects.active=obj
        obj.select_set(True)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=radians(63),island_margin=.0025,correct_aspect=False,
                                 area_weight=.38,scale_to_bounds=True)
        bpy.ops.object.mode_set(mode='OBJECT')
        uv=obj.data.uv_layers.active
        uv.name='Orbital paint'
        x,y,w,h=TILES[obj.name]
        for loop in uv.data:
            u,v=loop.uv
            loop.uv=(x+.002+(w-.004)*u,y+.002+(h-.004)*v)
        active.append(obj)
        print(obj.name,len(obj.data.polygons),len(uv.data),flush=True)
    bpy.ops.object.select_all(action='DESELECT')
    sc.render.engine='CYCLES'
    sc.cycles.samples=1
    sc.cycles.use_denoising=False
    image=bpy.data.images.new('Station UV paint guide',width=2048,height=2048,alpha=False)
    image.generated_color=(.022,.025,.062,1)
    mat=material('Flight hardware   |   Colour key')
    nodes=mat.node_tree.nodes
    attr=nodes.new('ShaderNodeVertexColor')
    attr.layer_name='Enamel'
    emission(mat,attr.outputs[0])
    tex=nodes.new('ShaderNodeTexImage')
    tex.image=image
    nodes.active=tex
    for obj in active:
        obj.data.materials[0]=mat
        obj.select_set(True)
    bpy.context.view_layer.objects.active=active[0]
    bpy.ops.object.bake(type='EMIT',margin=3,margin_type='EXTEND',use_clear=False)
    image.filepath_raw=str(ART/'OrbitGuide.png')
    image.file_format='PNG'
    image.save()
    image.pack()
    bpy.ops.wm.save_as_mainfile(filepath=str(UV))


def finish():
    bpy.ops.wm.open_mainfile(filepath=str(UV))
    sc=bpy.context.scene
    bpy.context.preferences.filepaths.save_version=0
    pack=runpy.run_path(str(ART.parents[1]/'HighStreet/Art/packed.py'))['pack']
    cast=[o for o in sc.objects if o.type=='MESH' and not o.name.startswith('Blast')]
    bpy.ops.object.select_all(action='DESELECT')
    atlas=bpy.data.images.new('Orbital finish',width=3072,height=3072,alpha=False)
    guide=material('Registered enamel')
    tree=guide.node_tree
    source=tree.nodes.new('ShaderNodeVertexColor')
    source.layer_name='Enamel'
    paint=tree.nodes.new('ShaderNodeTexImage')
    paint.image=bpy.data.images.load(str(ART/'OrbitPaint.png'))
    paint.image.pack()
    # Sub-pixel strips are narrower than the generated brush. Fall back
    # toward the baked material colour where a highlight spills onto a seam.
    compare=tree.nodes.new('ShaderNodeVectorMath')
    compare.operation='DISTANCE'
    weight=tree.nodes.new('ShaderNodeMapRange')
    weight.inputs[1].default_value=.10
    weight.inputs[2].default_value=.82
    weight.inputs[3].default_value=.90
    weight.inputs[4].default_value=.14
    mix=tree.nodes.new('ShaderNodeMixRGB')
    tree.links.new(source.outputs[0],compare.inputs[0])
    tree.links.new(paint.outputs[0],compare.inputs[1])
    tree.links.new(compare.outputs[1],weight.inputs[0])
    tree.links.new(weight.outputs[0],mix.inputs[0])
    tree.links.new(source.outputs[0],mix.inputs[1])
    tree.links.new(paint.outputs[0],mix.inputs[2])
    emission(guide,mix.outputs[0])
    target=tree.nodes.new('ShaderNodeTexImage')
    target.image=atlas
    tree.nodes.active=target
    for obj in cast:
        if obj.name in TILES:
            obj.select_set(True)
            obj.data.materials[0]=guide
            bpy.context.view_layer.objects.active=obj
    bpy.ops.object.bake(type='EMIT',margin=4,margin_type='EXTEND',use_clear=False)
    out=WORK/'Orbital.png'
    atlas.filepath_raw=str(out)
    atlas.file_format='PNG'
    atlas.save()
    atlas.pack()
    cells={}
    for obj in cast:
        key=obj.name
        geometry=obj.data
        painted=key in TILES
        uv=geometry.uv_layers.active.data
        col=geometry.color_attributes['Enamel'].data
        verts,idx={},[]
        geometry.calc_loop_triangles()
        for face in geometry.loop_triangles:
            for i in face.loops:
                loop=geometry.loops[i]
                x,z,y=geometry.vertices[loop.vertex_index].co
                nx,nz,ny=face.normal
                u,v=uv[i].uv
                tint=(1,1,1) if painted else col[i].color[:3]
                vertex=(x,y,-z,nx,ny,-nz,*tint,u,1-v)
                idx.append(verts.setdefault(vertex,len(verts)))
        cells[key]=(verts,idx)
    pack(WORK/'Orbital.glb',cells)
    def surface(name,image=None,tinted=False,glass=False):
        m=material(name)
        tree=m.node_tree
        if image:
            base=tree.nodes.new('ShaderNodeTexImage')
            base.image=image
            tree.nodes.active=base
            base.location=(-400,140)
        if tinted or not image:
            colors=tree.nodes.new('ShaderNodeVertexColor')
            colors.location=(-410,-160)
            if image:
                mul=tree.nodes.new('ShaderNodeMixRGB')
                mul.blend_type='MULTIPLY'
                mul.inputs[0].default_value=1
                tree.links.new(base.outputs[0],mul.inputs[1])
                tree.links.new(colors.outputs[0],mul.inputs[2])
                base=mul
            else: base=colors
        emission(m,base.outputs[0])
        if glass:
            out=next(n for n in tree.nodes if n.type=='OUTPUT_MATERIAL')
            mixer=tree.nodes.new('ShaderNodeMixShader')
            mixer.inputs[0].default_value=.36
            trans=tree.nodes.new('ShaderNodeBsdfTransparent')
            tree.links.new(trans.outputs[0],mixer.inputs[1])
            tree.links.new(out.inputs[0].links[0].from_socket,mixer.inputs[2])
            tree.links.new(mixer.outputs[0],out.inputs[0])
            m.surface_render_method='BLENDED'
        return m
    solid=surface('Station   |   Cloisonne',atlas)
    window=surface('Skywalk   |   Etched glass',atlas,glass=True)
    light=surface('Pilot lights')
    for obj in cast:
        obj.data.materials[0]=window if obj.name=='Crystal' else solid if obj.name in TILES else light
    for obj in sc.objects:
        if not obj.name.startswith('Blast'): continue
        path=ASSETS/'Textures'/(obj.name+'.png')
        if path.is_file():
            img=bpy.data.images.load(str(path))
            img.pack()
            obj.data.materials[0]=surface(obj.name,img,obj.name in ('BlastDial','BlastHub'))
        else:
            obj.data.materials[0]=light
        if obj.name=='BlastSky':
            obj.hide_render=False
            obj.hide_set(False)
    sc.camera=sc.objects['02   Station']
    sc.name='02   Orbit   |   Painted glass'
    sc.cycles.samples=3
    sc.cycles.max_bounces=1
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.shading.type='MATERIAL'
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(SKIN))
    print('Exported:', {k:len(v[1])//3 for k,v in cells.items()})


if __name__=='__main__':
    if '--skin' in sys.argv:
        finish()
    else:
        chart(*casting())
