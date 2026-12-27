# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Tools/make_desk_power.py
#  Description: Builds TNRF's desk power indicators from the lit parts of The Draw.glb. Dark shells hide the tower
#               lights while it is off and an amber shell covers the monitor LED in standby.
# ======================================================================================================================

"""Run with Blender 5.2: blender -b --factory-startup --python Tools/make_desk_power.py

Every output vertex keeps the Desk gear origin, so the meshes use the Desk gear transform in the scene.
"""

import colorsys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parent.parent
MODELS = ROOT / "Projects" / "TNRF" / "Assets" / "Models"
SOURCE = MODELS / "The Draw.glb"
TARGET = MODELS / "Desk power.glb"

# Blender axes of the Desk gear mesh. The tower stands at the right-hand end of the desk.
TOWER = (Vector((-0.31, -0.87, 0.0)), Vector((0.12, -0.67, 0.5)))
MONITOR_LED = (Vector((0.06, -0.33, 0.87)), Vector((0.08, -0.30, 0.90)))
CASE = (0.012, 0.013, 0.016, 1.0)
AMBER = (1.0, 0.36, 0.02, 1.0)
MARGIN = 0.0006


def inside(point, box):
    return all(box[0][i] <= point[i] <= box[1][i] for i in range(3))


def lit(colour):
    _, saturation, value = colorsys.rgb_to_hsv(*colour[:3])
    return value > 0.35 and saturation > 0.4


def face_colours(mesh):
    attribute = mesh.color_attributes.active_color
    colours = []
    for polygon in mesh.polygons:
        total = [0.0, 0.0, 0.0]
        for loop in polygon.loop_indices:
            c = attribute.data[loop].color
            total = [total[i] + c[i] for i in range(3)]
        colours.append([v / polygon.loop_total for v in total])
    return colours


def clusters(mesh, faces):
    """Groups faces whose bounds touch, so each LED or fan becomes one shell."""
    bounds = []
    for index in faces:
        points = [mesh.vertices[v].co for v in mesh.polygons[index].vertices]
        bounds.append(([min(p[i] for p in points) for i in range(3)], [max(p[i] for p in points) for i in range(3)]))
    parent = list(range(len(faces)))

    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for a in range(len(faces)):
        for b in range(a + 1, len(faces)):
            if all(bounds[a][0][i] <= bounds[b][1][i] + 1e-4 and bounds[b][0][i] <= bounds[a][1][i] + 1e-4
                   for i in range(3)):
                parent[root(a)] = root(b)
    groups = {}
    for i, index in enumerate(faces):
        groups.setdefault(root(i), []).append(index)
    return list(groups.values())


def shell(mesh, group, margin, out, colour):
    """Copies a cluster, grown by the margin on every axis around its own centre."""
    points = [mesh.vertices[v].co for f in group for v in mesh.polygons[f].vertices]
    low = Vector([min(p[i] for p in points) for i in range(3)])
    high = Vector([max(p[i] for p in points) for i in range(3)])
    centre = (low + high) * 0.5
    extent = high - low
    flat = [i for i in range(3) if extent[i] < 1e-5]
    for f in group:
        polygon = mesh.polygons[f]
        push = polygon.normal * margin if flat else Vector()
        verts = []
        for v in polygon.vertices:
            p = mesh.vertices[v].co
            q = Vector([centre[i] + (p[i] - centre[i]) * (extent[i] + 2 * margin) / extent[i]
                        if extent[i] >= 1e-5 else p[i] for i in range(3)]) + push
            verts.append(out.verts.new(q))
        face = out.faces.new(verts)
        for loop in face.loops:
            loop[out.loops.layers.color["Color"]] = colour


def build(name, mesh, faces, margin, colour):
    out = bmesh.new()
    out.loops.layers.color.new("Color")
    groups = clusters(mesh, faces)
    for group in groups:
        shell(mesh, group, margin, out, colour)
    data = bpy.data.meshes.new(name)
    out.to_mesh(data)
    out.free()
    obj = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(obj)
    print(f"{name}: {len(groups)} shells, {len(faces)} faces")
    return obj


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(SOURCE))
    gear = bpy.data.objects["Desk gear"]
    assert gear.matrix_world.translation.length < 1e-6
    mesh = gear.data
    colours = face_colours(mesh)
    tower, led = [], []
    for polygon, colour in zip(mesh.polygons, colours):
        if not lit(colour):
            continue
        if inside(polygon.center, TOWER):
            tower.append(polygon.index)
        elif inside(polygon.center, MONITOR_LED):
            led.append(polygon.index)
    assert tower and led
    outputs = [build("Tower lights off", mesh, tower, MARGIN, CASE),
               build("Monitor standby LED", mesh, led, 0.0004, AMBER)]
    for obj in list(bpy.data.objects):
        obj.select_set(obj in outputs)
    bpy.ops.export_scene.gltf(filepath=str(TARGET), export_format="GLB", use_selection=True,
                              export_materials="NONE", export_vertex_color="ACTIVE", export_normals=True,
                              export_texcoords=False, export_yup=True, export_apply=True)


main()
