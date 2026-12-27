# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/warden_skin.py
#  Description: Unwrap the approved warder and bake two team skins onto the shared layout.
# ======================================================================================================================

import bpy
import math
from pathlib import Path

art=Path(__file__).resolve().parent
out=art/'WardenSkin'
scene=bpy.context.scene
objects=sorted((o for o in scene.objects if o.type=='MESH'),key=lambda o:o.name)
if __name__=='__main__':
    assert len(objects)==122


def view():
    for a in bpy.context.screen.areas:
        if a.type!='VIEW_3D': continue
        sh=a.spaces.active.shading
        sh.color_type='TEXTURE'
        sh.light='STUDIO'
        sh.studio_light='paint.sl'
        sh.show_specular_highlight=False
        sh.show_shadows=False
        a.spaces.active.overlay.show_overlays=False
        a.tag_redraw()


def display(im,mat):
    mat.use_nodes=True
    tree=mat.node_tree
    tree.nodes.clear()
    tex=tree.nodes.new("ShaderNodeTexImage")
    tex.image=im
    shader=tree.nodes.new("ShaderNodeBsdfPrincipled")
    shader.location=(320,0)
    output=tree.nodes.new("ShaderNodeOutputMaterial")
    output.location=(650,0)
    tree.links.new(tex.outputs[0],shader.inputs[0])
    tree.links.new(shader.outputs[0],output.inputs[0])
    tree.nodes.active=tex


def unwrap(clay="Warden_Clay.blend",directory=out):
    assert Path(bpy.data.filepath).name==clay
    grid=bpy.data.images.new("Warder UV check",2048,2048)
    grid.generated_type='COLOR_GRID'
    mat=bpy.data.materials.new("Warder proof")
    display(grid,mat)
    for o in objects:
        bpy.context.view_layer.objects.active=o
        o.select_set(True)
        for mod in list(o.modifiers):
            bpy.ops.object.modifier_apply(modifier=mod.name)
        o.data.materials.clear()
        o.data.materials.append(mat)
        o.data.uv_layers.new(name="Skin")
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=math.radians(61),island_margin=.0018,margin_method='ADD')
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(shape_method='CONVEX',margin_method='FRACTION',margin=.0016,rotate=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.select_all(action='DESELECT')
    view()
    bpy.ops.wm.save_as_mainfile(filepath=str(directory/'Grid.blend'))

# The source sheet supplies painted surfaces. The exported skin uses only Skin UVs.
finishes={
    0:"Cuirass|Upper arm|Elbow|Gauntlet|Aventail|Cheek|Great helm|Grip|Inset|Mantle 1",
    1:"Quill|Brow|Nasal|Wrist trim|Socket|Rear socket|Guard ridge|Escapement|Dog|Gorget",
    2:"Greatsword|Knuckle|Thumb|Breast flange|Temple fin|Rear vane|Vent rib",
    3:"Coping|Buttress",
    4:"Foundation|Plinth|Waist|Course",
    5:"Girdle|Back yoke|Quillon|Brow point",
    6:"Crest|Pauldron|Mantle 0|Mantle 2|Pinion|Vambrace",
    8:"Heart|Counterweight|Fuller|Pommel|Visor recess"
}
zones={label:i for i,names in finishes.items() for label in names.split('|')}


def paint_uv(o,red):
    mesh=o.data
    layer=mesh.uv_layers.get("Paint") or mesh.uv_layers.new(name="Paint")
    mesh.uv_layers.active_index=0
    mesh.uv_layers[0].active_render=True
    label=o.name.split('.')[0]
    if label.startswith(('Coping ','Buttress ','Course ','Pinion ')): label=label.split()[0]
    verts=[v.co for v in mesh.vertices]
    low=[min(v[i] for v in verts) for i in range(3)]
    size=[max(v[i] for v in verts)-low[i] for i in range(3)]
    for p in mesh.polygons:
        n=p.normal
        idx=o['tile'] if 'tile' in o else zones[label]
        z=(p.center.z-low[2])/size[2]
        if label in ('Pauldron','Mantle 0','Mantle 2') and z<.24: idx=1
        if label=='Great helm' and z<.22: idx=5
        if label=='Waist' and .288<z<.354: idx=1
        if label=='Foundation' and .44<z<.75: idx=5
        if label=='Buttress' and z>.9: idx=1
        if label in ('Cheek','Vambrace','Pinion','Elbow') and .2<abs(n.y)<.95: idx=1
        if label=='Girdle' and z<.28: idx=1
        if idx==6 and red: idx=7
        axis=max(range(3),key=lambda i:abs(n[i]))
        a,b=((1,2),(0,2),(0,1))[axis]
        for li in p.loop_indices:
            co=verts[mesh.loops[li].vertex_index]
            u,v=((co[k]-low[k])/size[k] for k in (a,b))
            if idx in (3,4):
                u=u*.64+(.17*o.location.x)% .35
                v=v*.64+(.13*o.location.y)% .35
            if idx==8: u=.19+.62*u
            layer.data[li].uv=((idx%3+.04+.92*u)/3,(2-idx//3+.04+.92*v)/3)


def layout(directory=out):
    lines=['<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="2048" fill="none" stroke="#fff" stroke-width=".6">']
    for ob in objects:
        mesh=ob.data
        uv=mesh.uv_layers['Skin'].data
        lines.append(f'<g id="{ob.name.replace(" ","_")}">')
        for face in mesh.polygons:
            points=' '.join(f'{2048*uv[i].uv.x:.2f},{2048*(1-uv[i].uv.y):.2f}' for i in face.loop_indices)
            lines.append(f'<polygon points="{points}"/>')
        lines.append('</g>')
    (directory/'Skin.svg').write_text('\n'.join(lines+['</svg>']),encoding='utf8')


def bake(target=None,directory=out):
    assert Path(bpy.data.filepath).name=="Grid.blend"
    source=bpy.data.images.load(str(art/'WardenSkin/Enamels.png'))
    scene.render.engine='CYCLES'
    scene.cycles.samples=2
    scene.render.bake.margin=5
    scene.render.bake.margin_type='EXTEND'
    mat=objects[0].data.materials[0]
    tree=mat.node_tree
    tree.nodes.clear()
    def node(t): return tree.nodes.new('ShaderNode'+t)
    link=tree.links.new
    src=node('TexImage')
    src.image=source
    uv=node('UVMap')
    uv.uv_map='Paint'
    link(uv.outputs[0],src.inputs[0])
    ao=node('AmbientOcclusion')
    ao.samples=12
    ao.inputs['Distance'].default_value=.42
    mul=node('MixRGB')
    mul.blend_type='MULTIPLY'
    mul.inputs[0].default_value=.74
    link(src.outputs[0],mul.inputs[1])
    link(ao.outputs[0],mul.inputs[2])
    emit=node('Emission')
    link(mul.outputs[0],emit.inputs[0])
    link(emit.outputs[0],node('OutputMaterial').inputs[0])
    dest=node('TexImage')
    tree.nodes.active=dest
    skins=[]
    for red,name in enumerate(('Azure','Crimson')):
        if red:
            # Only the lower-right crystal swatch changes emission colour.
            xy=node('SeparateXYZ')
            link(uv.outputs[0],xy.inputs[0])
            mask=node('Math')
            mask.operation='MULTIPLY'
            for i,op in enumerate(('GREATER_THAN','LESS_THAN')):
                gate=node('Math')
                gate.operation=op
                link(xy.outputs[i],gate.inputs[0])
                gate.inputs[1].default_value=(2-i)/3
                link(gate.outputs[0],mask.inputs[i])
            rgb=node('SeparateColor')
            link(src.outputs[0],rgb.inputs[0])
            warm=node('CombineColor')
            link(rgb.outputs[2],warm.inputs[0])
            link(rgb.outputs[0],warm.inputs[1])
            link(rgb.outputs[0],warm.inputs[2])
            mix=node('MixRGB')
            link(mask.outputs[0],mix.inputs[0])
            link(src.outputs[0],mix.inputs[1])
            link(warm.outputs[0],mix.inputs[2])
            link(mix.outputs[0],mul.inputs[1])
        for o in objects: paint_uv(o,red)
        image=bpy.data.images.new(name,2048,2048,alpha=False)
        dest.image=image
        bpy.ops.object.select_all(action='DESELECT')
        copies=[]
        for o in objects:
            ob=o.copy()
            ob.hide_render=False
            ob.data=o.data.copy()
            scene.collection.objects.link(ob)
            ob.select_set(True)
            copies.append(ob)
            o.hide_render=True
        bpy.context.view_layer.objects.active=copies[0]
        bpy.ops.object.join()
        joined=bpy.context.object
        print('Baking',name,len(joined.data.polygons),flush=True)
        bpy.ops.object.bake(type='EMIT',use_clear=True)
        bpy.data.objects.remove(joined,do_unlink=True)
        image.filepath_raw=str(directory/(name+'.png'))
        image.file_format='PNG'
        image.save()
        image.pack()
        skin=bpy.data.materials.new("Warder | "+name)
        display(image,skin)
        skins.append(skin)
    for o in objects:
        o.hide_render=False
        o.data.uv_layers.remove(o.data.uv_layers['Paint'])
        o.data.materials[0]=skins[0]
    scene.render.engine='BLENDER_WORKBENCH'
    view()
    skins[1].use_fake_user=True
    layout(directory)
    bpy.ops.wm.save_as_mainfile(filepath=str(target or art/'Warden_Skin.blend'))


if __name__=='__main__':
    if Path(bpy.data.filepath).name=='Warden_Clay.blend':
        unwrap()
    else:
        bake()

