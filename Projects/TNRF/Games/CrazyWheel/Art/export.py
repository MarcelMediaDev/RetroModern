# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/export.py
#  Description: Export the wheel as rigid GLB parts with optional painted UVs and separate metal and lamp surfaces.
# ======================================================================================================================

"""Run in background Blender 5.2. Leave the approved .blend and the editable game scene untouched."""

import argparse
from hashlib import sha256
import json
from math import exp, hypot
from pathlib import Path
import re
import runpy
import sys
import uuid

import bmesh
import bpy
from mathutils import Vector


ART = Path(__file__).resolve().parent
MODEL = ART.parent / "Assets/Models/CrazyWheel.glb"
PREVIEW = ART.parents[4] / "Build/CrazyWheelStudioPreview"


def write_finish(model, parts):
    # The installer needs to know exactly which existing draw groups sample
    # the atlas. Tie the list to this export so a stale build cannot bind it.
    save = runpy.run_path(str(ART.parents[1] / "HighStreet/Art/packed.py"))["save"]
    PREVIEW.mkdir(exist_ok=True, parents=True)
    save(PREVIEW / (model.stem + "Finish.json"),
         dict(parts=sorted(parts), model=sha256(model.read_bytes()).hexdigest()))


def finish_uv(layer, loop, bound):
    # Old painted vertices in a mixed batch land on the neutral white
    # swatch. Leave every untouched group's original coordinates intact.
    if layer is None:
        return (.01, .99) if bound else (.5, .5)
    u, v = layer.uv[loop].vector
    return u, 1-v


def original(name):
    # Giving a shared wedge its own UV chart can create e.g. Wedge.017.
    return re.sub(r"\.\d{3,}$", "", name)


def y_up(v):
    return v.x, v.z, -v.y


def check_dial(rotor):
    # A shared mesh can have a different material on every instance. Reject an accidental clay export.
    sectors = [o for o in rotor.children if o.type == 'EMPTY']
    if len(sectors) != 48:
        raise ValueError("Expected 48 sector pivots")
    for sector in sectors:
        label = sector.name.split('/')[-1].strip()
        for mesh, paint in (("Wedge", label + " paint"), ("Ticket face", label + " inset"), ("Mushroom pin", "Nickel")):
            pieces = [o for o in sector.children if original(o.data.name) == mesh]
            if len(pieces) != 1 or original(pieces[0].material_slots[0].material.name) != paint:
                raise ValueError(f"{sector.name} requires one {mesh} finished in {paint}")


def finish(group, material, painted=False, tint=False):
    inputs = material.node_tree.nodes["Principled BSDF"].inputs
    base = inputs["Base Color"].default_value[:3]
    metallic = inputs["Metallic"].default_value
    emission = inputs["Emission Strength"].default_value
    if original(material.name) in ("Rim light", "Marquee glass"):
        # Lit/Display bypasses scene irradiance. Keep the warm edge of the diffuser.
        part = "RimLight" if group == "Housing" else "LogoLamps"
        return part, tuple(min(1, c * (1 + .48 * emission)) for c in base)

    # RetroModern's glTF importer does not carry metallic/roughness or emission.
    # Reserve headroom for the live Glazing highlights on the machined parts.
    if metallic > .5:
        group += "Metal"
    if painted:
        base = material.diffuse_color[:3] if tint else (1., 1., 1.)
    gain = 1 - .78 * metallic + .4 * emission
    return group, tuple(min(1, c * gain) for c in base)


def panel_mesh(source):
    # Add shading samples to the flat enamel, leaving the approved curved ends and bevels in place.
    panel = source.copy()
    bm = bmesh.new()
    bm.from_mesh(panel)
    for r in (.487, .518, .585, .78, .95, .97, 1.032, 1.095, 1.109):
        bmesh.ops.bisect_plane(bm, geom=[*bm.verts, *bm.edges, *bm.faces], dist=1e-6,
                               plane_co=(0, 0, r), plane_no=(0, 0, 1))
    bm.to_mesh(panel)
    bm.free()
    panel.update()
    return panel


def burnish(part, piece, point, normal, rgb):
    # Bake the occlusion from the hub and the brass lips into the enamel as it passes underneath.
    # The shadow of each moving peg is cast by the real spotlight in the scene.
    x, y, z = point
    if piece == "Wedge":
        r = hypot(x, y)
        gain = 1 - .56*exp(-max(0, r-.477)/.034) - .38*exp(-max(0, 1.12-r)/.014)
        gain -= .19*exp(-((r-1.033)/.06)**4)
    elif piece == "Hub | Spiral medallion" and part == "Logo":
        gain = 1.04 - .50*(hypot(x,y)/.40)**4
    elif part == "Blade":
        # Catch the light on the rolled lip, recess the centre of the ruby cap.
        gain = .74 + 1.14*max(0, min(1, (z-.009)/.003)) + .28*(y+.14)/.17
    elif part.endswith("Metal"):
        # Broad bands of reflected light from the rim on the turned nickel and brass.
        # Use the normal's axial component so the reflections stay stable during a spin.
        nz = max(0, normal[2])
        gain = .47 + .4*nz + 1.49*exp(-((nz-.74)/.14)**2)
        if piece == "Mushroom pin":
            gain *= .65 + .55*min(1, z/.092)
        elif piece == "Clicker | Saddle":
            gain *= .55 + .54*min(1, max(0, z/.052)) + .66*exp(-((x+.105)/.038)**2)
    else:
        return rgb
    return tuple(max(0, min(1, c*gain)) for c in rgb)


def append_mesh(obj, slots, origin, cells, painted, bound):
    # Use the evaluated mesh for the bevels and split normals, but read the object's slot overrides.
    piece = original(obj.original.data.name)
    mesh = panel_mesh(obj.data) if piece == "Wedge" else obj.data
    mesh.calc_loop_triangles()
    layer = mesh.uv_layers["Finish"] if painted else None
    transform = obj.matrix_world.copy()
    transform.translation -= origin
    normal_matrix = transform.to_3x3().inverted().transposed()
    points = [y_up(transform @ v.co) for v in mesh.vertices]
    normals = [y_up((normal_matrix @ n.vector).normalized()) for n in mesh.corner_normals]
    # The lettering is embossed into solid plates. Omit its buried backs, keeping the rolled edges.
    lettering = mesh.name.startswith(("Ink |", "Keyline |", "Numeral "))
    for tri in mesh.loop_triangles:
        if lettering and tri.normal.y > .5:
            continue
        # Some of the token bevels meet at the same point after the world transform.
        a, b, c = (points[i] for i in tri.vertices)
        if a == b or b == c or c == a:
            continue
        part, rgb = slots[tri.material_index]
        vertices, indices = cells[part]
        uv = layer if part in bound else None
        for point, loop in zip((a, b, c), tri.loops):
            normal = normals[loop]
            vertex = point + normal + burnish(part, piece, point, normal, rgb) + finish_uv(uv, loop, part in bound)
            indices.append(vertices.setdefault(vertex, len(vertices)))
    if piece == "Wedge":
        bpy.data.meshes.remove(mesh)


def write_model(cells, pivots):
    # Reuse the existing TNRF GLB writer, but keep the guest's identities independent of High Street.
    packed = runpy.run_path(str(ART.parents[1] / "HighStreet/Art/packed.py"))

    def guid(key):
        return uuid.uuid5(uuid.NAMESPACE_URL, "tnrf/crazy-wheel/" + key).hex

    MODEL.parent.mkdir(parents=True, exist_ok=True)
    meta = MODEL.with_suffix(".glb.meta")
    keys = ["mesh/" + part for part in sorted(cells)]
    if meta.exists():
        doc = json.loads(meta.read_text(encoding="utf-8-sig"))
        if (doc["format"] != "rm.meta" or doc["version"] != 1 or doc["data"]["importer"] != "gltf"
                or set(doc["data"]["subAssets"]) != set(keys)):
            raise ValueError(f"Check existing sidecar before replacing {MODEL.name}")
    else:
        if MODEL.exists():
            raise FileNotFoundError(f"Restore the original {meta.name} before re-exporting")
        data = dict(id=guid(MODEL.name), importer="gltf", importerVersion=1,
                    settings={"scale": 1}, subAssets={key: guid(key) for key in keys})
        packed["save"](meta, dict(format="rm.meta", version=1, data=data))
    packed["pack"](MODEL, cells, pivots)


def export():
    if not bpy.app.background:
        raise RuntimeError("Use background Blender for this export")
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, default=ART / "CrazyWheel-Colour.blend")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    bpy.ops.wm.open_mainfile(filepath=str(args.source.resolve()), load_ui=False, use_scripts=False)
    scene = bpy.data.scenes.get("01   Wheel", bpy.context.scene)
    bpy.context.window.scene = scene
    scene.frame_set(1)
    graph = bpy.context.evaluated_depsgraph_get()
    rotor = scene.objects["SPIN   /   clockwise Y"]
    blade = scene.objects["Clicker | Blade"]
    check_dial(rotor)
    if abs(rotor.rotation_euler.y) + abs(blade.rotation_euler.y) > 1e-6:
        raise ValueError("Expected the dial and blade at rest at frame 1")

    axle = rotor.matrix_world.translation
    origins = {"Housing": Vector(), "Logo": axle, "Rotor": axle, "Blade": blade.matrix_world.translation}
    pivots = {name: y_up(location) for name, location in origins.items()}
    for name in ("Housing", "Logo", "Rotor"):
        pivots[name + "Metal"] = pivots[name]
    pivots["RimLight"] = pivots["Housing"]
    pivots["LogoLamps"] = pivots["Logo"]
    cells = {name: ({}, []) for name in pivots}

    spinning = set(rotor.children_recursive)
    # The full studio encloses the original wheel in one collection. Never
    # fold scenery, screens or the static pre-spin drums into the housing.
    wheel = scene.collection.children.get("01   Crazy Wheel   |   approved clay")
    objects = wheel.all_objects if wheel else scene.objects
    proof = () if wheel else bpy.data.collections["06    Proof   |   non-exporting"].all_objects
    jobs, bound = [], set()
    for obj in sorted(objects, key=lambda o: o.name):
        if obj.type != 'MESH' or obj.name in proof:
            continue
        if obj in spinning:
            group = "Rotor"
        elif obj == blade:
            group = "Blade"
        elif obj.name.startswith("Hub |"):
            group = "Logo"
        else:
            group = "Housing"
        evaluated = obj.evaluated_get(graph)
        painted = "Finish" in evaluated.data.uv_layers and not obj.data.name.startswith(
            ("Ink |", "Keyline |", "Numeral ", "Hub | CRAZY", "Hub | WHEEL", "Hub | Bulbs"))
        slots = [finish(group, slot.material, painted, obj.get("finish_tint", False))
                 for slot in evaluated.material_slots]
        if painted:
            bound.update(part for part, _ in slots if part not in ("RimLight", "LogoLamps"))
        jobs.append((evaluated, slots, origins[group], painted))
    for obj, slots, origin, painted in jobs:
        append_mesh(obj, slots, origin, cells, painted, bound)

    for part, (vertices, indices) in cells.items():
        if not indices:
            raise ValueError(f"No geometry for {part}")
        print(f"{part}: {len(vertices)} vertices, {len(indices) // 3} triangles, pivot {pivots[part]}")
    write_model(cells, pivots)
    write_finish(MODEL, bound)


if __name__ == "__main__":
    export()
