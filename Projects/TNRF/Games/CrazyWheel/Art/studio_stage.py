# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_stage.py
#  Description: Assemble and photograph the revised Crazy Wheel stage around the approved rig.
# ======================================================================================================================

"""Rebuild the clay set from the three camera studies. Use Blender 5.2 in background mode."""
from math import radians, sin, cos, tau
from pathlib import Path
import sys

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

ART = Path(__file__).resolve().parent
STUDIO = ART/'CrazyWheel-Studio-Stage.blend'
PREVIEW = ART.parents[4]/'Build/CrazyWheelStudioPreview'
sys.path.insert(0, str(ART))
sys.dont_write_bytecode = True

from studio import camera, light
import studio_cashier
import studio_booth
import studio_drop
import studio_reels
import studio_scenery as setpiece
import study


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
            if obj.parent is None:
                obj.location -= Vector(offset)
                obj.parent = base
        group.objects.link(base)
        return base

    stage = collection("02   Apron   |   inlaid floor")
    walls = collection("03   Return   |   three wings")
    setpiece.room(stage,walls,porcelain,plaster)
    station("04   The Vault   |   safe",studio_cashier.build,-1.62,4.82,26,
            (-1.335,1.285,0),(1.57,2.5,1.04))
    station("05   Payday   |   booth",studio_booth.build,-3.86,-.72,16.3)
    station("06   Pink Slip   |   drop",studio_drop.build,1.22,4.54,-37.7)
    setpiece.launch(collection("07   Blast Off   |   airlock and screen"),clay,plaster)
    reels = station("08   Pre-spin   |   suspended display",studio_reels.build,0,.0814,0,
                    scale=(1.225,1,1.291))
    reels.location.z=3.542
    reels.rotation_euler.x=-.0737
    setpiece.gantry(reels.users_collection[0],clay,plaster)
    ceiling=collection("08b   Fly loft   |   overhead trim")
    setpiece.canopy(ceiling,clay,plaster)
    rig=collection("09   Cameras & lighting   |   non-exporting")
    rig.hide_select=True
    front=camera(rig,"A   Wheel",(0,-3.12,2.22),(0,0,2.22),17.91,(-.018,-.184))
    drop=camera(rig,"B   Pink Slip",(.317,2.262,1.03),(2.285,4.527,1.03),11.5,(-.20253,.05543))
    booth=camera(rig,"C   Payday",(-3.038,-3.96,2.08),(-2.831,-1.004,1.611),33.06,(-.1057,-.0599))
    high=camera(rig,"D   Pre-spin",(0,-3.4255,5.1564),(0,-2.4255,4.38514),25.765,(0,-.0137))
    vault=camera(rig,"E   The Vault",(-.57,1.89,1.44),(-1.62,4.82,1.34),18.45)
    launch=camera(rig,"F   Blast Off",(0,-1.68,1.49),(2.85,-1.68,1.49),16.1)
    cove=camera(rig,"G   Screen",(3.17,-1.62,1.27),(6.84,-1.62,1.48),19)
    wide=camera(rig,"H   Stage",(1.45,-8.52,16.36),(.07,1.28,1.18),25)
    plan=camera(rig,"I   Camera plan",(.12,.88,21),(.12,.88,0),36)
    plan.data.type='ORTHO'
    plan.data.ortho_scale=16.7
    plan.data.clip_start=21-3.37
    plan.rotation_euler=(0,0,0)
    cameras=[front,drop,booth,high,vault,launch,cove,wide,plan]
    annotate=collection("10   Diagram   |   non-exporting")
    plan_marks(annotate,cameras)
    light(rig,"Key",(-2.38,-2.13,3.92),(0,0,1.32),275,1.56,1.1)
    light(rig,"Fill",(2.36,-2.68,2.51),(0,0,1.26),75,2.85,1.9)
    light(rig,"Crown",(.76,-1.13,4.45),(0,.5,3.45),112,1.3,.51)
    light(rig,"Stage left",(-5.31,-2.14,3.15),(-3.86,-.7,1.66),134,1.53,1.1)
    light(rig,"Airlock",(1.86,-2.26,3.57),(2.62,-1.54,1.45),92,1.88,1.6)
    light(rig,"Board",(-1.34,2.42,3.8),(1.41,4.2,1.5),271,2.3,1.21)
    light(rig,"Safe",(1.69,2.24,4.12),(-1.56,4.6,1.66),227,1.85,.85)
    light(rig,"Annex",(4.25,-.84,3.9),(5.88,-2.32,.95),232,2.14,1.72)
    light(rig,"House",(-.32,1,7.55),(0,1.24,0),407,6.5,4.7)
    scene.world.color = (.055,.060,.069)
    scene.camera = front
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.max_bounces = 2
    scene.view_settings.exposure = -1.1
    scene.cycles.samples = 6
    scene.cycles.use_denoising = True
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 8
    scene.render.resolution_percentage = 100
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.render.image_settings.file_format = 'PNG'
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                view = area.spaces.active
                view.camera = high
                view.region_3d.view_location = (0,0,1.36)
                view.region_3d.view_rotation = high.rotation_euler.to_quaternion()
                view.region_3d.view_distance = 5
                view.region_3d.view_perspective = 'CAMERA'
                view.region_3d.view_camera_zoom = 17
                view.overlay.show_overlays = False
                view.shading.show_object_outline = False
                view.shading.color_type = 'MATERIAL'
                view.shading.show_cavity = True
                view.shading.cavity_type = 'BOTH'
                view.shading.show_shadows = False
    # All shots refer to the same stage. Switching scenes preserves the camera
    # and the aspect ratio of the supplied view without altering the wheel action.
    shots=[scene]
    for i,cam in enumerate(cameras):
        shot=scene if i==0 else scene.copy()
        if i:
            shots.append(shot)
        shot.use_fake_user=True
        shot.camera=cam
        shot.name=f"{i+1:02d}   "+cam.name[4:]
        if cam==booth:
            shot.render.resolution_x,shot.render.resolution_y=1600,1152
        elif cam==plan:
            shot.render.resolution_x,shot.render.resolution_y=1680,1120
            shot.view_layers[0].layer_collection.children[annotate.name].exclude=False
        else:
            shot.render.resolution_x,shot.render.resolution_y=1600,900
        if cam in (plan,wide,high):
            shot.view_layers[0].layer_collection.children[ceiling.name].exclude=True
        if cam==plan:
            shot.view_layers[0].layer_collection.children[reels.users_collection[0].name].exclude=True
        if cam!=plan:
            shot.view_layers[0].layer_collection.children[annotate.name].exclude=True
        shot.render.filepath="//Review/Stage"+LABELS[i]+".png"
    bpy.context.window.scene = shots[3]
    bpy.context.view_layer.update()
    return shots


LABELS=("Wheel","Drop","Payday","Reels","Vault","Door","Screen","Wide","Plan")


def plan_marks(group,cameras):
    ink = bpy.data.materials.new("Plan | Graphite")
    ink.diffuse_color = (.025,.033,.044,1)
    ink.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = ink.diffuse_color
    def link(name,data,point):
        data.materials.append(ink)
        obj = bpy.data.objects.new(name,data)
        group.objects.link(obj)
        obj.location = point
        return obj

    for txt,x,y,z in [("PINK SLIP",1.54,3.25,.022),("THE VAULT",-1.48,3.49,.022),
                      ("PAYDAY",-3.94,-1.74,.022),("BLAST OFF",4.14,-1.62,.02),
                      ("WHEEL",0,-.51,.02),("HOST",-1.80,-1.29,.02),
                      ("PRE-SPIN",0,.86,.02),("SCREEN",6.24,-2.88,.02),
                      ("LAUNCH",5.64,-2.08,.02),("DOOR",2.27,-1.67,.02)]:
        font=bpy.data.curves.new("Plan | "+txt,'FONT')
        font.body=txt
        font.align_x=font.align_y='CENTER'
        font.size=.196
        font.space_character=1.04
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
    outline("Standing mark",-1.8,-.70,[(.33*cos(tau*i/64),.33*sin(tau*i/64)) for i in range(64)])
    outline("Reels",0,.865,[(-.90,-.42),(.90,-.42),(.90,.42),(-.90,.42)])
    for i,cam in enumerate(cameras[:4]):
        q=cam.rotation_euler.to_quaternion()
        forward=(q@Vector((0,0,-1))).xy.normalized()
        cross=Vector((forward.y,-forward.x))
        pos=cam.location.xy
        guide=[cross*x+forward*y for x,y in ((-.17,.08),(.17,.08),(0,-.17))]
        outline(cam.name,pos.x,pos.y,guide)
        label=bpy.data.curves.new("Plan | "+cam.name,'FONT')
        label.body=cam.name[0]
        label.size=.21
        label.align_x=label.align_y='CENTER'
        link(label.name,label,(pos.x+.265,pos.y,.02))


def verify(shots, prefix='Stage'):
    scene = shots[3]
    assert bpy.context.window.scene == scene and scene.name == "04   Pre-spin"
    assert len(shots) == len(LABELS) and not bpy.data.libraries
    rotor = scene.objects["SPIN   /   clockwise Y"]
    blade = scene.objects["Clicker | Blade"]
    assert len([o for o in rotor.children if o.type == 'EMPTY']) == 48
    for i,shot in enumerate(shots):
        assert shot.camera.name.startswith(chr(65+i)+"   ")
        assert shot.objects[rotor.name] == rotor
        assert shot.frame_end == 475 and shot.render.fps == 60
        layers = shot.view_layers[0].layer_collection.children
        assert layers["10   Diagram   |   non-exporting"].exclude == (i != 8)
        assert shot.render.filepath.endswith(prefix+LABELS[i]+".png")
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
    bpy.context.view_layer.update()
    for group in list(scene.collection.children)[1:9]:
        meshes = {o.data for o in group.objects if o.type == 'MESH'}
        for mesh in meshes:
            assert not mesh.validate(verbose=True), mesh.name
            assert mesh.materials and len(mesh.polygons), mesh.name
        corners = [o.matrix_world @ Vector(p) for o in group.objects
                   if o.type == 'MESH' for p in o.bound_box]
        if group.name.startswith(("04 ","06 ")):
            assert all(setpiece.WEST+.11 < c.x < setpiece.EAST-.11 and
                       setpiece.RETURN < c.y < setpiece.REAR-.11 for c in corners)
        print(group.name, len(meshes), "meshes",
              [(round(min(c[k] for c in corners),3),round(max(c[k] for c in corners),3)) for k in range(3)])
    assert sum(o.name.startswith("Pink Slip | Peg ") for o in scene.objects) == 275
    assert sum(o.name.startswith("Pink Slip | Tray ") for o in scene.objects) == 15
    assert sum(o.name.startswith("Reels | ") and " lamp" in o.name for o in scene.objects) == 22
    # Measure the actual camera projection, including the shift and the 16:9 gate.
    pivot = scene.objects["08   Pre-spin pivot"]
    for z,width,top in ((.378,.335,.041),(-.378,.294,.385)):
        a,b = [world_to_camera_view(scene,scene.camera,pivot.matrix_world @ Vector((x,-.363,z)))
               for x in (-.615,.615)]
        print("Bezel width and distance from top",b.x-a.x,1-a.y)
        assert abs(a.x+b.x-1)<.002 and abs(b.x-a.x-width)<.02 and abs(1-a.y-top)<.025
    hub = world_to_camera_view(scene,scene.camera,Vector((0,-.04,1.385)))
    assert abs(hub.x-.5)<.002 and abs(1-hub.y-.71)<.04, hub
    # Trace through both leaves at rest and at their parked positions.
    doors = [scene.objects["Airlock | "+name] for name in ("Front","Back")]
    for opened in (False,True):
        for door in doors:
            door.location.y = setpiece.GATE + (door["open_offset_y"] if opened else 0)
        bpy.context.view_layer.update()
        graph = bpy.context.evaluated_depsgraph_get()
        for dy in (-.27,.27):
            for z in (.28,1.30,1.89):
                hit = scene.ray_cast(graph,(2.15,setpiece.GATE+dy,z),(1,0,0),distance=1.5)
                assert hit[0] != opened, (dy,z,opened,hit[4])
    for door in doors:
        door.location.y = setpiece.GATE
    bpy.context.view_layer.update()
    print("Stage checks passed",len(shots),"shots")


def main():
    if not bpy.app.background:
        raise RuntimeError("Use background Blender to protect open work")
    draft = '--draft' in sys.argv
    if '--check' in sys.argv or '--render' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(STUDIO),use_scripts=False)
        shots = sorted(bpy.data.scenes,key=lambda s:s.name)
    else:
        shots = assemble()
    verify(shots)
    if '--validate' in sys.argv or '--check' in sys.argv:
        return
    if not draft and '--render' not in sys.argv:
        study.save_copy(STUDIO)
    folder = PREVIEW if draft else ART/'Review'
    folder.mkdir(parents=True,exist_ok=True)
    for i in ((3,) if "--insert" in sys.argv else (3,1,2,0,8,7,4,5,6)):
        shot = shots[i]
        if draft:
            shot.cycles.samples = 3
            shot.render.resolution_percentage = 52
        shot.render.filepath = str(folder/('Stage'+LABELS[i]+'.png'))
        bpy.ops.render.render(write_still=True,scene=shot.name)


if __name__ == '__main__':
    main()
