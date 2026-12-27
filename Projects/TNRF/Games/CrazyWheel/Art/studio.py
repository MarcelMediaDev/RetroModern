# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio.py
#  Description: Assemble and photograph the white Crazy Wheel studio around a copy of the approved clay rig.
# ======================================================================================================================

"""Run with blender --background --factory-startup --threads 4 -noaudio --python-exit-code 1 --python studio.py."""

from math import radians, sin, cos, tau
from pathlib import Path
import sys

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

ART = Path(__file__).resolve().parent
STUDIO = ART/'CrazyWheel-Studio-Room.blend'
PREVIEW = ART.parents[4]/'Build/CrazyWheelStudioPreview'
sys.path.insert(0, str(ART))
sys.dont_write_bytecode = True
import studio_cashier
import studio_floor
import studio_pegs
import studio_payday
import studio_portal
import studio_walls
import study


def camera(rig, name, position, target, lens, shift=(0,0)):
    data = bpy.data.cameras.new(name)
    data.lens = lens
    data.sensor_fit = 'HORIZONTAL'
    data.clip_start = .015
    data.passepartout_alpha = 1
    data.shift_x, data.shift_y = shift
    cam = bpy.data.objects.new(name, data)
    cam.location = position
    cam.rotation_euler = (Vector(target)-Vector(position)).to_track_quat('-Z','Y').to_euler()
    rig.objects.link(cam)
    return cam


def light(rig, name, position, target, power, size, width):
    data = bpy.data.lights.new(name, 'AREA')
    data.energy = power
    data.shape = 'RECTANGLE'
    data.size, data.size_y = size, width
    lamp = bpy.data.objects.new(name, data)
    lamp.location = position
    lamp.rotation_euler = (Vector(target)-Vector(position)).to_track_quat('-Z','Y').to_euler()
    rig.objects.link(lamp)


def assemble():
    bpy.ops.wm.open_mainfile(filepath=str(ART/'CrazyWheel-Clay.blend'), load_ui=False, use_scripts=False)
    scene = bpy.context.scene
    scene.frame_set(1)
    proof = bpy.data.collections["06    Proof   |   non-exporting"]
    for obj in list(proof.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.collections.remove(proof)
    clay = bpy.data.materials["01  /  Porcelain maquette"]
    wheel = bpy.data.collections.new("01   Crazy Wheel   |   approved clay")
    for group in list(scene.collection.children):
        wheel.children.link(group)
        scene.collection.children.unlink(group)
    scene.collection.children.link(wheel)

    def collection(name):
        result = bpy.data.collections.new(name)
        scene.collection.children.link(result)
        return result

    plaster = clay.copy()
    plaster.name = "03  /  Studio plaster"
    plaster.diffuse_color = (.38, .387, .397, 1)
    plaster.node_tree.nodes.get("Ambient Occlusion").inputs["Color"].default_value = plaster.diffuse_color
    porcelain = clay.copy()
    porcelain.name = "04  /  Smooth stage porcelain"
    porcelain.node_tree.nodes.get("Principled BSDF").inputs["Roughness"].default_value = .31
    def station(name, builder, x, y, angle, offset=(0,0,0), scale=(1,1,1)):
        group = collection(name)
        builder(group, clay)
        base = bpy.data.objects.new(name.split('|')[0].strip()+' pivot', None)
        base.location, base.rotation_euler.z, base.scale = (x,y,0), radians(angle), scale
        for obj in group.objects:
            if not obj.parent:
                obj.location -= Vector(offset)
                obj.parent = base
        group.objects.link(base)

    studio_floor.build(collection("02   Stage   |   inlaid floor"), porcelain, studio_walls.BOUNDS)
    studio_walls.build(collection("03   Studio   |   square shell and light channels"), plaster)
    station("04   The Vault   |   angled cabinet",studio_cashier.build,-4.25,3.67,66,
            (-1.335,1.285,0), (2.45,2.3,1.30))
    station("05   Payday   |   coin",studio_payday.build,-4.78,-.82,85)
    station("06   Pink Slip   |   pegboard",studio_pegs.build,-.12,6.28,0)
    studio_portal.build(collection("07   Blast Off   |   portal and launch room"), clay)
    rig = collection("08   Photography   |   non-exporting")
    rig.hide_select = True
    # The camera is 72 cm inside the fourth wall. Lens shift leaves the wheel round
    # while the presenter stands forward of the wheel on the left of the floor plan.
    front = camera(rig,"A   Broadcast", (0,-3.48,1.98), (0,0,1.98),20.1,(-.052,-.139))
    overview = camera(rig,"B   Studio", (2.95,-5.45,15.7), (1.90,1.82,1.42),18.8)
    plan = camera(rig,"C   Plan", (2.26,1.8,21), (2.26,1.8,0),36)
    plan.data.type = 'ORTHO'
    plan.data.ortho_scale = 18
    plan.data.clip_start = 21-3.14
    plan.rotation_euler = (0,0,0)
    wing = camera(rig,"D   West", (-.16,2.0,1.87), (-4.6,2.04,1.52),16.5)
    door = camera(rig,"E   East", (1.1,3.05,1.90), (6,3.05,1.90),20.5)
    rear = camera(rig,"F   Back", (.2,1.05,1.65), (-.12,6.28,1.56),27)
    annotate = collection("09   Plan marks   |   non-exporting")
    plan_marks(annotate,front)
    scene.name = "01   Crazy Wheel   |   Broadcast"
    light(rig,"Key", (-3.75,-1.98,4.30), (0,0,1.3), 399,1.22,.71)
    light(rig,"Fill", (3.7,-2.7,2.28), (0,0,1.26), 85,2.85,1.9)
    light(rig,"Crown", (.46,.65,4.5), (0,.05,1.3), 162,2.75,.55)
    light(rig,"Left wing", (-1.64,.64,4.4),(-4.48,1.34,1.43), 340,2.28,1.35)
    light(rig,"Right wing", (3.53,1.62,4.54),(5.72,3.04,1.95), 330,2.77,1.6)
    light(rig,"Grid", (-.43,3.63,5.41),(-.23,6.7,1.52), 670,4.75,1.27)
    light(rig,"Annex", (8.67,2.25,4.65),(8,3.4,.22), 400,2.55,2.4)
    light(rig,"House", (-1.6,1.2,9.9),(0,2.2,0), 620,9.5,7.0)
    scene.world.color = (.055,.060,.069)
    scene.camera = front
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.max_bounces = 2
    scene.view_settings.exposure = -1.35
    scene.cycles.samples = 6
    scene.cycles.use_denoising = True
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 4
    scene.render.resolution_x, scene.render.resolution_y = 1920,1080
    scene.render.resolution_percentage = 100
    scene.render.filepath = "//Review/"
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.render.image_settings.file_format = 'PNG'
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                view = area.spaces.active
                view.camera = front
                view.region_3d.view_location = (0,0,1.36)
                view.region_3d.view_rotation = front.rotation_euler.to_quaternion()
                view.region_3d.view_distance = 5
                view.region_3d.view_perspective = 'CAMERA'
                view.region_3d.view_camera_zoom = 17
                view.overlay.show_overlays = False
                view.shading.show_object_outline = False
                view.shading.color_type = 'MATERIAL'
                view.shading.show_cavity = True
                view.shading.cavity_type = 'BOTH'
                view.shading.show_shadows = False
    # The plan has its own lens, section plane and view layer but shares every
    # physical object with the broadcast. Moving a machine updates both views.
    diagram = scene.copy()
    # A camera copy has no owning window in a background build. Keep it on disk.
    diagram.use_fake_user = True
    diagram.name = "02   Crazy Wheel   |   Floor plan"
    diagram.camera = plan
    diagram.render.resolution_x,diagram.render.resolution_y = 1600,1200
    scene.view_layers[0].layer_collection.children[annotate.name].exclude = True
    bpy.context.view_layer.update()
    return scene, (front,overview,plan,wing,door,rear)


def plan_marks(group,front):
    ink = bpy.data.materials.new("Plan | Graphite")
    ink.diffuse_color = (.025,.033,.044,1)
    ink.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = ink.diffuse_color
    def link(name,data,point):
        data.materials.append(ink)
        obj = bpy.data.objects.new(name,data)
        group.objects.link(obj)
        obj.location = point
        return obj

    for txt,x,y,z in [("PINK SLIP",-.12,5.27,.02),("THE VAULT",-2.56,2.53,.02),
                      ("PAYDAY",-3.51,-.82,.02),("BLAST OFF",8.41,3.05,.15),
                      ("WHEEL",0,.73,.02),("HOST",-1.64,-1.24,.02),("CAMERA",0,-3.94,.02)]:
        font = bpy.data.curves.new("Plan | "+txt,'FONT')
        font.body = txt
        font.align_x = font.align_y = 'CENTER'
        font.size = .284
        font.space_character = 1.12
        link(font.name,font,(x,y,z))

    def outline(label,x,y,points):
        line = bpy.data.curves.new("Plan | "+label,'CURVE')
        line.dimensions = '3D'
        line.bevel_depth = .017
        spline = line.splines.new('POLY')
        spline.points.add(len(points)-1)
        for p,(dx,dy) in zip(spline.points,points):
            p.co = (dx,dy,0,1)
        spline.use_cyclic_u = True
        link(line.name,line,(x,y,.021))
    outline("Standing mark",-1.64,-.66,[(.32*cos(tau*i/64),.32*sin(tau*i/64)) for i in range(64)])
    outline("Passage",6.04,3.05,[(-.62,.021),(.31,.021),(.17,.16),(.25,.16),(.44,0),(.25,-.16),(.17,-.16),(.31,-.021),(-.62,-.021)])
    outline("Lens",front.location.x,front.location.y,[(-.32,.14),(.32,.14),(0,-.19)])


def verify(scene):
    # Check the actual transforms after loading. An orphaned action on an imported empty can
    # leave a good-looking still even if the wheel no longer drives the numbered plates.
    rotor = scene.objects["SPIN   /   clockwise Y"]
    blade = scene.objects["Clicker | Blade"]
    assert len([o for o in rotor.children if o.type == 'EMPTY']) == 48
    assert len([o for o in scene.objects if o.type == 'CAMERA']) == 6
    assert not bpy.data.libraries
    assert scene.frame_end == 475 and scene.render.fps == 60
    assert scene.camera.name == "A   Broadcast"
    for frame in (1,44,445):
        scene.frame_set(frame)
        if frame == 1:
            assert abs(rotor.rotation_euler.y) < .0001
        elif frame == 44:
            assert rotor.rotation_euler.y > 0 and blade.rotation_euler.y < -.02
        else:
            assert abs(rotor.rotation_euler.y - 8.37758041) < .0001
            assert abs(blade.rotation_euler.y) < .0001
    scene.frame_set(1)
    wheel,stage,walls,vault,payday,pegs,portal,rig,marks = scene.collection.children
    assert len(stage.objects) == 14
    assert len([o for o in vault.objects if o.name.endswith(" lock")]) == 21
    assert sum(o.name.startswith("Pink Slip | Peg ") for o in pegs.objects) == 116
    assert sum(o.name.startswith("Pink Slip | Tray ") for o in pegs.objects) == 15
    diagram = bpy.data.scenes["02   Crazy Wheel   |   Floor plan"]
    assert diagram.camera.name == "C   Plan" and diagram.camera.data.type == 'ORTHO'
    assert diagram.objects[rotor.name] == rotor
    assert scene.view_layers[0].layer_collection.children[marks.name].exclude
    assert not diagram.view_layers[0].layer_collection.children[marks.name].exclude
    west, east, near, rear = studio_walls.BOUNDS
    assert abs(east-west-(rear-near)) < .0001
    for group in (vault,payday,pegs):
        corners = [o.matrix_world @ Vector(p) for o in group.objects if o.type == 'MESH'
                   for p in o.bound_box]
        assert all(west+.11 < p.x < east-.11 and near+.11 < p.y < rear-.11 for p in corners)
        assert abs(min(p.z for p in corners)) < .001
    # A rendered facade alone cannot prove the passage is clear. Trace at shin,
    # chest and head height through the opening, then check both solid returns.
    graph = bpy.context.evaluated_depsgraph_get()
    for y in (1.78,3.05,4.32,.95,5.15):
        for z in (.25,1.4,2.4):
            hit = scene.ray_cast(graph, (5.1,y,z), (1,0,0), distance=1.70)[0]
            assert hit == (y<1.20 or y>4.90), (y,z,hit)
    # At a folded corner the plaster and both sides of each lip share vertices.
    # Count channels that actually cross the mitre, not ones terminating nearby.
    for x in (west,east):
        for y in (near,rear):
            channels = 0
            for item in walls.objects:
                if not item.name.endswith(" lip"):
                    continue
                points = [v.co for v in item.data.vertices
                          if abs(x-v.co.x) < .15 and abs(y-v.co.y) < .15]
                if any(abs(abs(x-p.x)-abs(y-p.y)) < .00001 for p in points):
                    channels += 1
            print("Corner",x,y,channels,"channels")
            assert channels>=4
    print("Wall lenses",sum(face.loop_total == 8 for item in walls.objects
                           if item.name.endswith(" lamps") for face in item.data.polygons))
    for group in (stage,walls,vault,payday,pegs,portal):
        meshes = {o.data for o in group.objects if o.type == 'MESH'}
        for mesh in meshes:
            assert not mesh.validate(verbose=True), mesh.name
            assert mesh.materials and len(mesh.polygons), mesh.name
        print(group.name, len(group.objects), "objects,", len(meshes), "unique meshes")
    bounds = [world_to_camera_view(scene, scene.camera, o.matrix_world @ Vector(corner))
              for o in wheel.all_objects if o.type == 'MESH' for corner in o.bound_box]
    assert all(v.z > 0 and 0 < v.x < 1 and 0 < v.y < 1 for v in bounds)
    mark = [world_to_camera_view(scene, scene.camera, Vector((x,-.66,z)))
            for x in (-1.88,-1.40) for z in (0,1.86)]
    print("Host bounds", [(p.x,p.y) for p in mark])
    print("Wheel bounds", min(v.x for v in bounds), max(v.x for v in bounds),
          min(v.y for v in bounds), max(v.y for v in bounds))
    assert all(0 < p.x < min(v.x for v in bounds) and 0 < p.y < 1 for p in mark)
    print("Studio checks passed")


def main():
    if not bpy.app.background:
        raise RuntimeError("Run this studio build in background Blender only")
    if '--check' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(STUDIO), load_ui=False, use_scripts=False)
        verify(bpy.context.scene)
        return
    scene, cameras = assemble()
    verify(scene)
    if '--validate' in sys.argv:
        return
    draft = '--draft' in sys.argv
    folder = ART/'Review'
    if draft:
        folder = PREVIEW
        folder.mkdir(parents=True,exist_ok=True)
        scene.cycles.samples = 3
    else:
        study.save_copy(STUDIO)
        if '--save-only' in sys.argv:
            return
    for i, label in enumerate(("Front","Wide","Plan","West","East","Back")):
        shot = bpy.data.scenes["02   Crazy Wheel   |   Floor plan"] if i==2 else scene
        shot.camera = cameras[i]
        width = 900 if draft else (1920 if i==0 else 1600)
        shot.cycles.samples = scene.cycles.samples
        shot.render.resolution_x = width
        shot.render.resolution_y = width*3//4 if i==2 else width*9//16
        shot.render.filepath = str(folder/('Room'+label+'.png'))
        bpy.ops.render.render(write_still=True,scene=shot.name)


if __name__ == "__main__":
    main()
