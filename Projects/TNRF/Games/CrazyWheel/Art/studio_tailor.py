# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_tailor.py
#  Description: Unwrap the complete broadcast set and bake its surface samples onto one colour atlas.
# ======================================================================================================================

from math import radians, ceil, sqrt
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

ART = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ART))
import studio_airlock
import studio_payday_wing
import studio_vaulting

DESTINATION = ART / "CrazyWheel-Studio-Finish.blend"
TEXTURE = ART.parent / "Assets/Textures/StudioFinish.png"


def cut():
    bpy.ops.wm.open_mainfile(filepath=str(ART / "CrazyWheel-Studio-Colour.blend"), use_scripts=False)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.data.scenes["01   Wheel"]
    bpy.context.window.scene = scene
    for workroom in (studio_payday_wing, studio_airlock, studio_vaulting):
        print(workroom.__name__, flush=True)
        workroom.build(scene)
    bpy.context.view_layer.update()
    return scene


def patterns(scene):
    # Identical instances share a pattern unless the artist overrode the slot.
    pieces, variants = {}, {}
    for group in scene.collection.children:
        if group.name.split()[0] in ("09", "10"):
            continue
        for ob in group.all_objects:
            if ob.type != 'MESH' or not ob.data.polygons:
                continue
            mesh = ob.data
            palette = tuple(slot.material for slot in ob.material_slots)
            key = (mesh, palette, ob.get("tailor"))
            if key not in variants:
                variants[key] = mesh if mesh not in pieces else mesh.copy()
                pieces[variants[key]] = (ob, palette)
            if variants[key] != mesh:
                ob.data = variants[key]
                for slot, mat in zip(ob.material_slots, palette):
                    if slot.material != mat:
                        slot.material = mat
    return pieces


# Coordinates are bottom-left in Blender. Keep borders around the four
# plates so filtering never picks up the next sample, even on the brass lips.
SAMPLES = {
    "metal": (.505, .755, .24, .24),
    "nickel": (.755, .755, .24, .24),
    "shell": (.505, .505, .24, .24),
    "pearl": (.755, .505, .24, .24),
    "cobalt": (.505, .255, .24, .24),
    "ink": (.755, .255, .24, .24),
    "ruby": (.505, .005, .24, .24),
    "jade": (.755, .005, .24, .24),
    **{"cloth"+str(i): (.005, .882-.125*i, .49, .111) for i in range(4)}
}
RECIPES = {
    "metal": ("Brass", "Gold leaf", "Set | Polished champagne", "Marquee | Satin gold",
              "Cabinet | Florentine gold", "Launch | Gold", "Vault | Velvet gold"),
    "nickel": ("Nickel",),
    "ink": ("Flight | Midnight", "Mint | Ink", "Marquee | Midnight"),
    "cobalt": ("Mint | Lapis", "Flight | Cobalt", "Marquee | Cobalt"),
    "pearl": ("Ivory", "Flight | Porcelain", "Marquee | Pin stripe", "Launch | Ivory"),
    "shell": ("Marquee | Porcelain", "Set | Apron strip"),
    "ruby": ("Mint | Vermilion", "Ruby", "Launch | Button", "Marquee | Candy apple"),
    "jade": ("Vault | Forest lacquer",),
    "cloth0": ("House | Jade",), "cloth1": ("House | Pine",),
    "cloth2": ("House | Cassis",), "cloth3": ("House | Merlot",),
}
PRINTS = ("Broadcast | ", "Set | Porcelain", "Set | Malachite print", "Launch | Fireworks")


def rectangle(rect):
    x, y, w, h = rect
    return ((x,y), (x+w,y), (x+w,y+h), (x,y+h))


def inks(materials):
    direct = {name:SAMPLES[key] for key,names in RECIPES.items() for name in names}
    white = (1.,1.,1.,1.)
    full = (0,0,1,1)
    plates = [("Velvets",full,(0,.5,.5,.5),white),
              ("Metals",full,(.5,.5,.5,.5),white),
              ("Lacquer",full,(.5,0,.5,.5),white),
              ("Paper",full,(0,0,.05,.05),white)]
    coords = {None:(.006,.006,.038,.038)}
    # The quarter plate holds the original prize colours printed on genuine
    # opal and spun nickel. These colours are mixed once, during the bake.
    n = 1
    for mat in sorted(materials,key=lambda m:m.name):
        name = mat.name
        if name.startswith(PRINTS):
            continue
        if name in direct:
            coords[mat] = direct[name]
            continue
        inputs = mat.node_tree.nodes["Principled BSDF"].inputs
        rgb = inputs["Base Color"].default_value[:3]
        metal = inputs["Metallic"].default_value > .42
        sample = (.515,.515,.47,.47) if metal else (.515,.015,.47,.47)
        tint = tuple(c*(1.42 if metal else 1.12) for c in rgb)+(1.,)
        if n >= 100:
            raise ValueError("Studio ink plate is full")
        x,y = n%10*.05,n//10*.05
        plates.append(("Metals",sample,(x,y,.05,.05),tint))
        coords[mat] = (x+.002,y+.002,.046,.046)
        n += 1
    return plates,coords


def transfer(stock, target):
    mat = bpy.data.materials.new("Transfer "+stock)
    if not mat.node_tree:
        mat.use_nodes = True
    nodes,links = mat.node_tree.nodes,mat.node_tree.links
    output = nodes['Material Output']
    light = nodes.new("ShaderNodeEmission")
    links.new(light.outputs[0],output.inputs[0])
    if stock != "Paper":
        source = nodes.new("ShaderNodeTexImage")
        source.image = bpy.data.images.load(str(ART/("Studio"+stock+".png")),check_existing=True)
        source.extension = 'EXTEND'
        uv = nodes.new("ShaderNodeUVMap")
        uv.uv_map = "Dye"
        links.new(uv.outputs[0],source.inputs[0])
        multiply = nodes.new("ShaderNodeMixRGB")
        multiply.blend_type = 'MULTIPLY'
        multiply.inputs[0].default_value = 1
        colour = nodes.new("ShaderNodeVertexColor")
        colour.layer_name = "Pigment"
        links.new(source.outputs[0],multiply.inputs[1])
        links.new(colour.outputs[0],multiply.inputs[2])
        links.new(multiply.outputs[0],light.inputs[0])
    else:
        light.inputs[0].default_value = (1.,1.,1.,1.)
    bake = nodes.new("ShaderNodeTexImage")
    bake.image = target
    nodes.active = bake
    return mat


def press(scene, plates):
    temp = bpy.data.scenes.new("Press")
    bpy.context.window.scene = temp
    temp.render.engine = 'CYCLES'
    temp.cycles.samples = 1
    temp.cycles.use_denoising = False
    atlas = bpy.data.images.new("Studio | Velvet, opal, brass and enamel", width=3072, height=3072, alpha=False)
    stock = ["Velvets","Metals","Lacquer","Paper"]
    mesh = bpy.data.meshes.new("Swatches")
    mesh.from_pydata([(x+2*i,y,0) for i in range(len(plates)) for x,y in rectangle((0,0,1,1))],
                     [],[tuple(range(4*i,4*i+4)) for i in range(len(plates))])
    for key in stock:
        mesh.materials.append(transfer(key,atlas))
    mesh.uv_layers.new(name="Dye")
    mesh.uv_layers.new(name="Atlas")
    mesh.color_attributes.new(name="Pigment",type='FLOAT_COLOR',domain='CORNER')
    for f,(key,source,region,colour) in zip(mesh.polygons,plates):
        f.material_index = stock.index(key)
        for i,uv,st in zip(f.loop_indices,rectangle(source),rectangle(region)):
            mesh.uv_layers["Dye"].uv[i].vector = uv
            mesh.uv_layers["Atlas"].uv[i].vector = st
            mesh.color_attributes["Pigment"].data[i].color = colour
    mesh.uv_layers.active = mesh.uv_layers["Atlas"]
    mesh.uv_layers.active.active_render = True
    mesh.update()
    ob = bpy.data.objects.new("Swatches",mesh)
    temp.collection.objects.link(ob)
    bpy.context.view_layer.update()
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    print("Baking",len(plates),"finish samples",flush=True)
    bpy.ops.object.bake(type='EMIT',margin=0,use_clear=True,uv_layer="Atlas")
    scratch = TEXTURE.with_suffix(".baking.png")
    atlas.file_format = "PNG"
    atlas.filepath_raw = str(scratch)
    atlas.save()
    scratch.replace(TEXTURE)
    atlas.filepath_raw = str(TEXTURE)
    atlas.pack()
    bpy.context.window.scene = scene
    bpy.data.objects.remove(ob,do_unlink=True)
    bpy.data.scenes.remove(temp)
    mats = list(mesh.materials)
    bpy.data.meshes.remove(mesh)
    for mat in mats:
        bpy.data.materials.remove(mat)
    return atlas


def cabochons(mesh, size):
    # Unfold every lens around its own pole. Use a local rim for each one
    # because their normals turn with the sweep, including across the ceiling.
    index = np.empty(len(mesh.loops), np.int32)
    mesh.loops.foreach_get("vertex_index", index)
    cell, pt = np.divmod(index,size)
    grid = ceil(sqrt(len(mesh.vertices)//size))
    theta = pt * np.pi / 4
    radius = np.choose(pt//8, (.46,.35,.21)) if size==24 else np.where(pt==8,0.,.46)
    uv = np.stack((cell%grid+.5+radius*np.cos(theta),cell//grid+.5+radius*np.sin(theta)),axis=1)/grid
    mesh.uv_layers.new(name="StudioUV",do_init=False).uv.foreach_set("vector",uv.astype(np.float32).ravel())


def unwrap(scene, pieces):
    # Reuse the authored sheets, including the original texture coordinates
    # on the three video feeds, porcelain floor and split door prints.
    temp = bpy.data.scenes.new("Cutting table")
    bpy.context.window.scene = temp
    work = []
    for mesh,(ob,slots) in pieces.items():
        if "StudioUV" in mesh.uv_layers:
            continue
        if ob.name.startswith("House | Pearl lenses"):
            cabochons(mesh,9)
            continue
        if ob.name == "Mint | Cabochons":
            cabochons(mesh,24)
            continue
        mesh.uv_layers.new(name="StudioUV",do_init=False)
        mesh.uv_layers.active = mesh.uv_layers["StudioUV"]
        part = bpy.data.objects.new("Pattern",mesh)
        temp.collection.objects.link(part)
        work.append(part)

    # Project small batches by hard edges. Keep the large typographic
    # extrusions separate from the machined details to retain useful scale.
    layer = bpy.context.view_layer
    layer.update()
    print("Unwrapping",len(work),"new patterns",flush=True)
    work.sort(key=lambda o:len(o.data.loops))
    while work:
        batch = [work.pop()]
        count = len(batch[0].data.polygons)
        while work and count+len(work[-1].data.polygons)<8000:
            count += len(work[-1].data.polygons)
            batch.append(work.pop())
        layer.objects.active = batch[0]
        for part in batch:
            part.select_set(True)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=radians(55),island_margin=.0012,correct_aspect=False)
        bpy.ops.object.mode_set(mode='OBJECT')
        for part in batch:
            bpy.data.objects.remove(part,do_unlink=True)
    bpy.context.window.scene = scene
    bpy.data.scenes.remove(temp)
    bpy.context.view_layer.update()


def dress(mesh, ob, slots, rects):
    if not slots or all(mat and mat.name.startswith(PRINTS) for mat in slots):
        return
    layers = mesh.uv_layers
    channel = "Ribbon" if "Ribbon" in layers else "StudioUV"
    st = np.empty((len(mesh.loops),2),np.float32)
    layers[channel].uv.foreach_get("vector",st.ravel())
    if channel != "Ribbon":
        # Older StudioUV islands share pages across multiple objects. Trim
        # each pattern to its own extents before cutting it from the stock.
        st -= st.min(axis=0)
        st /= np.maximum(1e-8,st.max(axis=0))
    if ob.get("tailor"):
        x,y,w,h = SAMPLES[ob["tailor"]]
        uv = st*(w,h)+(x,y)
    else:
        rect = np.asarray([rects.get(m,rects[None]) for m in slots])
        if len(slots) == 1:
            uv = st*rect[0,2:]+rect[0,:2]
        else:
            indices = np.empty(len(mesh.polygons),np.int32)
            lengths = np.empty_like(indices)
            mesh.polygons.foreach_get("material_index",indices)
            mesh.polygons.foreach_get("loop_total",lengths)
            per_loop = rect[np.repeat(indices,lengths)]
            uv = st*per_loop[:,2:]+per_loop[:,:2]
    finish = layers.new(name="Finish",do_init=False)
    finish.uv.foreach_set("vector",uv.astype(np.float32).ravel())
    layers.active = finish
    finish.active_render = True
    mesh.update()


def bind(mat, atlas):
    tree = mat.node_tree
    bsdf = tree.nodes["Principled BSDF"]
    uv = tree.nodes.new("ShaderNodeUVMap")
    uv.uv_map = "Finish"
    uv.location = bsdf.location+Vector((-840,160))
    image = tree.nodes.new("ShaderNodeTexImage")
    image.image = atlas
    image.location = uv.location+Vector((195,0))
    tree.links.new(uv.outputs[0],image.inputs[0])
    tree.links.new(image.outputs[0],bsdf.inputs["Base Color"])
    if bsdf.inputs["Emission Strength"].default_value > 0:
        tree.links.new(image.outputs[0],bsdf.inputs["Emission Color"])
    cloth = mat.name.startswith("House |")
    if cloth:
        bsdf.inputs["Sheen Weight"].default_value = .24
        bsdf.inputs["Sheen Roughness"].default_value = .63
    if bsdf.inputs["Emission Strength"].default_value < .80:
        bump = tree.nodes.new("ShaderNodeBump")
        bump.location = image.location+Vector((355,-260))
        bump.inputs["Strength"].default_value = .28 if cloth else .12
        bump.inputs["Distance"].default_value = .0014 if cloth else .00036
        tree.links.new(image.outputs[0],bump.inputs["Height"])
        tree.links.new(bump.outputs[0],bsdf.inputs["Normal"])
    tree.nodes.active = image


def main():
    scene = cut()
    pieces = patterns(scene)
    plates,rects = inks({mat for _,mats in pieces.values() for mat in mats if mat})
    unwrap(scene,pieces)
    atlas = press(scene,plates)
    for mesh,(ob,slots) in pieces.items():
        dress(mesh,ob,slots,rects)
    for mat in rects:
        if mat:
            bind(mat,atlas)
    print("Fitted",len(pieces),"patterns",flush=True)
    bpy.context.window.scene = scene
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type != 'VIEW_3D':
                continue
            view = area.spaces.active
            view.shading.type = 'MATERIAL'
            view.shading.use_scene_lights = False
            view.shading.use_scene_world = False
            view.overlay.show_overlays = False
            view.camera = scene.camera
            view.region_3d.view_perspective = 'CAMERA'
            view.region_3d.view_camera_zoom = 11
            view.region_3d.view_camera_offset = (0,0)
    bpy.ops.wm.save_as_mainfile(filepath=str(DESTINATION),compress=True)


if __name__ == "__main__":
    main()
