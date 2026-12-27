# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_screens.py
#  Description: Fit the three RmlUi display surfaces and preview actual standalone engine frames in Blender.
# ======================================================================================================================

import bpy

import studio_vault
import studio_access
from study import enamel


DISPLAYS = {"Vault":"Vault | Display","Payday":"Payday | Display","PinkSlip":"Pink Slip | Display"}


def _glass(group,name,w,h,y,z):
    mesh = bpy.data.meshes.new(DISPLAYS[name])
    mesh.from_pydata([(-w/2,0,-h/2),(w/2,0,-h/2),(w/2,0,h/2),(-w/2,0,h/2)],[],[(0,1,2,3)])
    mesh.update()
    uv = mesh.uv_layers.new(name="Screen")
    for i,p in enumerate(((0,0),(1,0),(1,1),(0,1))):
        uv.uv[i].vector = p
    obj = bpy.data.objects.new(mesh.name,mesh)
    obj.parent = next(o for o in group.objects if o.type=='EMPTY')
    obj.location = (0,y,z)
    group.objects.link(obj)


def install(scene):
    studio_vault.replace(scene)
    studio_access.replace(scene)
    booth = scene.collection.children["05   Payday   |   booth"]
    # Keep the physical coin well, buttons and strips. Both coin faces, their
    # numerals and rims now move together in the cabinet document.
    for o in list(booth.objects):
        if o.name.startswith(("Payday | Top ","Payday | Bottom ")):
            bpy.data.objects.remove(o,do_unlink=True)
    _glass(booth,"Payday",.785,1.1775,.116,1.505)
    drop = scene.collection.children[studio_access.GROUP]
    # The image sits 1.5 mm in front of the enamel. The pins extend through
    # its face and the collector's real fins still separate the fifteen bins.
    # Reserve a clear LED strip above and below the staggered board. The old
    # outer rows projected directly over the directed chute and bin labels.
    for peg in drop.objects:
        if peg.name.startswith("Pink Slip | Peg "):
            row = int(peg.name.split()[-1].split('.')[0])-1
            peg.location.z = .493 + row*.084
    _glass(drop,"PinkSlip",1.696,2.084,-.1775,1.244)
    bpy.context.view_layer.update()


def frames(scene,folder):
    for name,label in DISPLAYS.items():
        obj = scene.objects[label]
        path = folder/(name+".png")
        if not path.is_file():
            raise FileNotFoundError("Run Tests/ScreenReview.py before assembling the studio: "+str(path))
        image = bpy.data.images.load(str(path))
        image.name = "Devolution | "+name
        image.pack()
        image.filepath_raw = "//"+name+".png"
        obj["Board"] = name
        obj["Screen size"] = image.size[:]
        mat = enamel("Broadcast | "+name,"121529",0,.32,1.43)
        tree = mat.node_tree
        bsdf = tree.nodes.get('Principled BSDF')
        bsdf.inputs["Specular IOR Level"].default_value = .065
        uv = tree.nodes.new("ShaderNodeUVMap")
        uv.uv_map = "Screen"
        uv.location = (-900,250)
        video = tree.nodes.new("ShaderNodeTexImage")
        video.image = image
        video.extension = 'EXTEND'
        video.location = (-610,250)
        tree.links.new(uv.outputs[0],video.inputs[0])
        tree.links.new(video.outputs[0],bsdf.inputs["Emission Color"])
        obj.data.materials.clear()
        obj.data.materials.append(mat)


def verify(scene):
    studio_access.verify(scene)
    for name,label in DISPLAYS.items():
        o = scene.objects[label]
        assert o["Board"]==name and len(o.data.vertices)==4
        assert abs(o.dimensions.x/o.dimensions.z-o["Screen size"][0]/o["Screen size"][1]) < .003
        assert [tuple(l.vector) for l in o.data.uv_layers["Screen"].uv] == [(0,0),(1,0),(1,1),(0,1)]
    glass = scene.objects[DISPLAYS["PinkSlip"]]
    for o in scene.objects:
        if o.name.startswith("Pink Slip | Peg "):
            assert .492 < o.location.z < 2.006
            assert o.parent == glass.parent
            assert min(v.co.y for v in o.data.vertices)+o.location.y < glass.location.y-.09
            assert max(v.co.y for v in o.data.vertices)+o.location.y > glass.location.y
