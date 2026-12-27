# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_uv.py
#  Description: Unwrap the studio at installed scale while retaining linked castings and the approved wheel.
# ======================================================================================================================

from math import radians
import bpy
import bmesh
import numpy as np
from mathutils import Matrix


def pages(scene):
    # A repeated socket, lock or peg shares its paint with all other casts.
    used = set()
    sheets = {}
    for group in list(scene.collection.children)[1:9]:
        for obj in sorted(group.objects,key=lambda o:o.name):
            if obj.type != 'MESH' or obj.data in used:
                continue
            used.add(obj.data)
            page = group.name.split(" |")[0].strip()
            if page.startswith("03"):
                if obj.name.startswith(("Emerald","Raspberry")):
                    page = "03 " + obj.name.split()[-1]
            sheets.setdefault(page,[]).append(obj)
    return sheets


def _overlaps(pieces):
    # Clear the face flags too. Blender keeps the previous overlap selection
    # on the faces when only the loop selection is cleared in background mode.
    for piece in pieces:
        bm = bmesh.from_edit_mesh(piece.data)
        for f in bm.faces:
            f.uv_select_set(False)
        bmesh.update_edit_mesh(piece.data)
    bpy.ops.uv.select_all(action='DESELECT')
    bpy.ops.uv.select_overlap(extend=False)
    return sum(f.uv_select for part in pieces for f in bmesh.from_edit_mesh(part.data).faces)


def _gold_bends(pieces):
    # Inside the tightest hairpins a projection can fold over itself. Give
    # each affected bevel face a chart on its own tangent plane before packing.
    if not _overlaps(pieces):
        return
    isolated = 0
    for piece in pieces:
        bm = bmesh.from_edit_mesh(piece.data)
        uv = bm.loops.layers.uv.active
        for f in bm.faces:
            if f.uv_select:
                isolated += 1
                axes = f.normal.to_track_quat('Z','Y').inverted()
                for loop in f.loops:
                    p = axes @ (loop.vert.co - f.verts[0].co)
                    loop[uv].uv = (p.x*.06, p.y*.06+2+isolated*.02)
        bmesh.update_edit_mesh(piece.data)
    print("Bend charts",isolated)


def unwrap(scene,verify_only=False):
    # Work on temporary, single-user pieces. This also includes the fly loft,
    # which is intentionally excluded from the active camera's view layer.
    temp = bpy.data.scenes.new("Unwrap")
    bpy.context.window.scene = temp
    layer = bpy.context.view_layer
    for page,objects in pages(scene).items():
        pieces = []
        for obj in objects:
            mesh = obj.data.copy()
            mesh.transform(Matrix.Diagonal((*obj.matrix_world.to_scale(),1)))
            if not verify_only:
                mesh.uv_layers.new(name="StudioUV",do_init=False)
            mesh.uv_layers.active = mesh.uv_layers["StudioUV"]
            mesh.uv_layers.active.active_render = True
            part = bpy.data.objects.new("Paint",mesh)
            temp.collection.objects.link(part)
            pieces.append(part)
        layer.update()
        for part in pieces:
            part.select_set(True)
        layer.objects.active = pieces[0]
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        if not verify_only:
            bpy.ops.uv.smart_project(angle_limit=radians(49),island_margin=.001,correct_aspect=False)
            if page == '03 lip':
                _gold_bends(pieces)
            if page in ('03 lip','03 panel'):
                bpy.ops.uv.select_all(action='SELECT')
                bpy.ops.uv.pack_islands(shape_method='CONCAVE',rotate=True,margin=.0008)
        count = _overlaps(pieces)
        assert not count,(page,count,"overlapping UV faces")
        bpy.ops.object.mode_set(mode='OBJECT')
        print(page,len(objects),flush=True)
        for obj,part in zip(objects,pieces):
            source = part.data
            dest = obj.data
            if not verify_only:
                coords = np.empty(len(source.loops)*2,dtype=np.float32)
                source.uv_layers["StudioUV"].uv.foreach_get("vector",coords)
                dest.uv_layers.new(name="StudioUV",do_init=False).uv.foreach_set("vector",coords)
                dest["Paint sheet"] = page
            bpy.data.objects.remove(part,do_unlink=True)
            bpy.data.meshes.remove(source)
    bpy.context.window.scene = scene
    bpy.data.scenes.remove(temp)
    bpy.context.view_layer.update()


def check(scene):
    issues = []
    for page,objects in pages(scene).items():
        area,failed = 0,0
        for obj in objects:
            m = obj.data
            assert m["Paint sheet"] == page
            uv = np.empty(len(m.loops)*2,dtype=np.float32)
            m.uv_layers["StudioUV"].uv.foreach_get("vector",uv)
            assert np.isfinite(uv).all() and uv.min() >= -.00001 and uv.max() <= 1.00001, (obj.name,uv.min(),uv.max())
            uv = uv.reshape((-1,2)).astype(np.float64)
            tri = np.empty(len(m.loop_triangles)*3,dtype=np.int32)
            m.loop_triangles.foreach_get("loops",tri)
            p,q,r = uv[tri.reshape((-1,3))].transpose((1,0,2))
            a,b = q-p,r-p
            sizes = np.abs(a[:,0]*b[:,1]-a[:,1]*b[:,0])*.5
            area += sizes.sum()
            bad = np.count_nonzero(sizes<1e-15)
            if bad:
                failed += bad
                issues.append((m.name,bad))
        print(page,"coverage",round(area,3),"collapsed",failed)
    print("UV issues",issues[:20])
    assert not issues
