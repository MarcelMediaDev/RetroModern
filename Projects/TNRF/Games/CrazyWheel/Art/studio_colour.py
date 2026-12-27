# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_colour.py
#  Description: Finish the approved Crazy Wheel studio in a separate, self-contained Blender study.
# ======================================================================================================================

from pathlib import Path
import sys

import bpy

ART = Path(__file__).resolve().parent
sys.path.insert(0,str(ART))
sys.dont_write_bytecode = True

import studio_stage as stage
import studio_uv
import studio_screens
import studio_surfaces
import studio_prizes
import studio_showcase
import studio_launch
import study

OUTPUT = ART/"CrazyWheel-Studio-Colour.blend"
WHEEL = ART/"CrazyWheel-Colour.blend"


def wheel_slots():
    # Read actual mounted material overrides, including the linked pockets.
    bpy.ops.wm.open_mainfile(filepath=str(WHEEL),load_ui=False,use_scripts=False)
    return {o.name:[slot.material.name for slot in o.material_slots]
            for o in bpy.context.scene.objects if o.type == 'MESH'}


def transfer(scene, slots):
    wanted = {mat for obj in scene.collection.children[0].all_objects if obj.type == 'MESH'
              for mat in slots[obj.name]}
    with bpy.data.libraries.load(str(WHEEL),link=False) as (_,dest):
        dest.materials = sorted(wanted)
    # Blender retains the source record after a local append even with no linked IDs.
    for library in list(bpy.data.libraries):
        assert not library.users_id
        bpy.data.libraries.remove(library)
    materials = dict(zip(sorted(wanted),dest.materials,strict=True))
    for obj in scene.collection.children[0].all_objects:
        if obj.type == 'MESH':
            study.finish(obj,*(materials[key] for key in slots[obj.name]))


def highlights(shot):
    tree = bpy.data.node_groups.new("Marquee | Optical diffusion","CompositorNodeTree")
    tree.interface.new_socket(name="Image",in_out='OUTPUT',socket_type='NodeSocketColor')
    render = tree.nodes.new('CompositorNodeRLayers')
    render.scene = shot
    render.location = (-460,140)
    glow = tree.nodes.new("CompositorNodeGlare")
    glow.location = (-120,140)
    for name,value in (("Type","Fog Glow"),("Quality","High"),("Threshold",2.4),
                       ("Smoothness",.55),("Strength",.32),("Size",.26)):
        glow.inputs[name].default_value = value
    result = tree.nodes.new("NodeGroupOutput")
    result.location = (215,140)
    tree.links.new(render.outputs["Image"],glow.inputs["Image"])
    tree.links.new(glow.outputs["Image"],result.inputs["Image"])
    return tree


def lighting(scene):
    rig = scene.collection.children["09   Cameras & lighting   |   non-exporting"]
    rig.hide_select = False
    for name,position,target,w,colour in [
            ("Malachite bounce",(-2.21,2.45,.53),(-2.9,2.62,1.49),15,(.32,1,.61)),
            ("Claret bounce",(2.04,2.52,.46),(2.7,2.82,1.70),21,(1,.13,.42)),
            ("Booth return",(-2.25,-1.57,2.24),(-4.08,-.6,1.42),28,(1,.81,.5)),
            ("Firework wash",(2,-1.7,3.28),(2.84,-1.67,1.17),29,(1,.50,.24))]:
        stage.light(rig,name,position,target,w,.68,.31)
        scene.objects[name].data.color = colour
    rig.hide_select = True
    scene.objects["Key"].data.color = (1,.932,.845)
    scene.objects["Fill"].data.color = (.76,.86,1)
    scene.objects["Crown"].data.color = (1,.86,.66)
    scene.objects["House"].data.energy = 290
    scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (.07,.065,.080,1)
    scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = .55
    for i,shot in enumerate(sorted(bpy.data.scenes,key=lambda s:s.name)):
        shot.view_settings.view_transform = 'AgX'
        shot.view_settings.look = 'AgX - Medium High Contrast'
        shot.view_settings.exposure = -.76
        shot.render.filepath = "//Review/Colour"+stage.LABELS[i]+".png"
        shot.cycles.samples = 10
        shot.cycles.preview_samples = 12
        shot.cycles.use_preview_denoising = True
        if i!=8:
            shot.compositing_node_group = highlights(shot)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                view = area.spaces.active
                view.shading.type = "MATERIAL"
                view.shading.use_scene_lights = False
                view.shading.use_scene_world = False
                view.camera = scene.camera


def assemble(slots):
    bpy.ops.wm.open_mainfile(filepath=str(stage.STUDIO),use_scripts=False)
    scene = bpy.context.scene
    transfer(scene,slots)
    studio_screens.install(scene)
    studio_uv.unwrap(scene)
    studio_surfaces.apply(scene)
    studio_prizes.apply(scene)
    studio_showcase.apply(scene)
    studio_launch.apply(scene)
    studio_screens.frames(scene,stage.PREVIEW)
    for objects in studio_uv.pages(scene).values():
        for obj in objects:
            layers = obj.data.uv_layers
            layers.active = layers["StudioUV"]
            layers.active.active_render = True
    lighting(scene)
    bpy.context.view_layer.update()


def verify(shots,slots):
    scene = shots[3]
    # Reuse the clay camera, placement, sweep and animation checks.
    stage.verify(shots, prefix="Colour")
    for shot in shots[:8]:
        source = next(n for n in shot.compositing_node_group.nodes if n.type == 'R_LAYERS')
        assert source.scene == shot
    studio_uv.check(scene)
    studio_screens.verify(scene)
    assert len(shots) == 9 and scene == bpy.context.scene
    for obj in scene.collection.children[0].all_objects:
        if obj.type == 'MESH':
            assert [slot.material.name for slot in obj.material_slots] == slots[obj.name],obj.name
    for group in list(scene.collection.children)[1:9]:
        for obj in group.objects:
            if obj.type not in ("MESH","FONT"):
                continue
            for slot in obj.material_slots:
                assert slot.material and not slot.material.name.startswith(("01  /","03  /","04  /")),obj.name
                for node in slot.material.node_tree.nodes:
                    if node.type == 'UVMAP':
                        assert node.uv_map in obj.data.uv_layers,(obj.name,node.uv_map)
    textures = [i for i in bpy.data.images if i.packed_file]
    print("Prints",[(i.name,i.size[:]) for i in textures])
    assert len(textures)==6 and not bpy.data.libraries
    print("Studio finish passed",flush=True)


def main():
    if not bpy.app.background:
        raise RuntimeError("Build this study in background Blender only")
    args = sys.argv
    slots = wheel_slots()
    if '--check' in args or '--render' in args:
        bpy.ops.wm.open_mainfile(filepath=str(OUTPUT),use_scripts=False)
        studio_uv.unwrap(bpy.context.scene,verify_only=True)
    else:
        assemble(slots)
    shots = sorted(bpy.data.scenes,key=lambda s:s.name)
    verify(shots,slots)
    if '--check' in args or '--validate' in args:
        return
    draft = '--draft' in args
    folder = stage.PREVIEW if draft else ART/'Review'
    folder.mkdir(exist_ok=True,parents=True)
    if not draft and '--render' not in args:
        study.save_copy(OUTPUT)
    for i in (4,1,2,0,3,5,6,7,8):
        shot = shots[i]
        if draft:
            shot.render.resolution_percentage = 60
            shot.cycles.samples = 4
        shot.render.filepath = str(folder/("Colour"+stage.LABELS[i]+".png"))
        bpy.ops.render.render(write_still=True,scene=shot.name)


if __name__ == '__main__':
    main()
