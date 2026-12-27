# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/review.py
#  Description: Frame the current arena and save the editable scene.
# ======================================================================================================================

begin("token")
for z,r,s,h,c in [(.07,.84,.84,.14,'#092644'),(.17,.85,.85,.07,'#30ffdf'),(.31,.7,.6,.23,'#155076'),(.79,.56,.41,.84,'#15b7a2'),(1.25,.57,.5,.15,'#ffb032'),(1.55,.39,.35,.49,'#dae4ec'),(1.84,.43,.19,.16,'#daa542'),(2.04,.12,.21,.35,'#0dffdb')]:
    cyl('runner',(0,0,z),r,s,h,c,16)
box('visor',(0,.34,1.59),(.47,.12,.1),'#131c32')
beam('staff',(.54,.13,.25),(.54,.13,2.2),.052,'#66351b')
cyl('finial',(.54,.13,2.23),.14,0,.32,'#ffc346')
finish()
import runpy
runpy.run_path(str(root/'framing.py'))['review_camera']()
for surface in ('land#557e46',):
    floor=bpy.data.objects[surface]
    uv=floor.data.uv_layers.active or floor.data.uv_layers.new()
    for loop in floor.data.loops:
        pt=floor.data.vertices[loop.vertex_index].co
        uv.data[loop.index].uv=(.5+pt.x/256,.5+pt.y/256)
    mat=floor.data.materials[0]
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    tex=nodes.get('Forest trails') or nodes.new('ShaderNodeTexImage')
    tex.name='Forest trails'
    tex.image=bpy.data.images.load(str(root.parent/'Assets'/'Vale.png'),check_existing=True)
    tex.image.reload()
    mat.node_tree.links.new(tex.outputs[0],nodes.get('Principled BSDF').inputs['Base Color'])
    nodes.active=tex
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.shading.type='SOLID'
            space.overlay.show_overlays=False
            space.shading.color_type='TEXTURE'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'HighStreet.blend'))
def snap():
    bpy.ops.screen.screenshot(filepath=str(root/'view.png'))
bpy.app.timers.register(snap,first_interval=1)
exec((root/'export.py').read_text(),globals())

# Capture the overview without changing the saved camera or the play scene.
def overview():
    original=scene.camera
    data=bpy.data.cameras.new('Map proof')
    obj=bpy.data.objects.new('Map proof',data)
    scene.collection.objects.link(obj)
    render=scene.render
    previous=(render.engine,render.filepath,render.resolution_x,render.resolution_y)
    try:
        obj.location=(-105,-105,294)
        obj.rotation_euler=(-obj.location).to_track_quat('-Z','Y').to_euler()
        data.type='ORTHO'
        data.ortho_scale=167
        data.clip_end=550
        scene.camera=obj
        render.engine='BLENDER_WORKBENCH'
        render.resolution_x=1600
        render.resolution_y=1480
        scene.display.shading.color_type='TEXTURE'
        scene.display.shading.show_cavity=True
        scene.display.shading.show_shadows=True
        render.filepath=str(root/'Overview.png')
        bpy.ops.render.render(write_still=True)
        render.resolution_x,render.resolution_y=1280,720
        for name,x,y,span in [('Pit',3.5,39.5,36),('Approach',-75,0,74),('Camp',32,-19,19),('Ember',-27,-30,18),('Fungi',-14,23,18),('Gate',-56,15,21),('Warder',-63,1,24),('Core',-82,2,24),('Brush',0,-9.94,16),('River',0,0,40)]:
            obj.location=(x-105,y-105,220)
            obj.rotation_euler=Vector((105,105,-220)).to_track_quat('-Z','Y').to_euler()
            data.ortho_scale=span
            render.filepath=str(root/(name+'.png'))
            bpy.ops.render.render(write_still=True)
        obj.rotation_euler=(0,0,-1.57079632679)
        obj.location=(-77,0,120)
        render.resolution_y=1080
        data.ortho_scale=75
        render.filepath=str(root/'Defences.png')
        bpy.ops.render.render(write_still=True)
        obj.rotation_euler=(0,0,0)
        obj.location=(0,0,120)
        render.resolution_y=480
        data.ortho_scale=146
        render.filepath=str(root/'Mid.png')
        bpy.ops.render.render(write_still=True)
        render.resolution_x=render.resolution_y=1250
        data.ortho_scale=268
        render.filepath=str(root/'Diamond.png')
        bpy.ops.render.render(write_still=True)
    finally:
        scene.camera=original
        bpy.data.objects.remove(obj,do_unlink=True)
        bpy.data.cameras.remove(data)
        render.engine,render.filepath,render.resolution_x,render.resolution_y=previous

bpy.app.timers.register(overview,first_interval=2)
