# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/framing.py
#  Description: Keep editor, runtime and Blender gameplay projections aligned.
# ======================================================================================================================

import math
from pathlib import Path

PITCH = math.radians(56)
YAW = math.radians(-45)
FOV = math.radians(40)
DISTANCE = 29
START_X = -5


def configure(components):
    sx, cx = math.sin(-PITCH / 2), math.cos(PITCH / 2)
    sy, cy = math.sin(YAW / 2), math.cos(YAW / 2)
    horizontal = math.cos(PITCH) * DISTANCE
    components["Camera"]["verticalFov"] = FOV
    components["Transform"].update(
        position=[START_X + horizontal * math.sin(YAW), DISTANCE * math.sin(PITCH), horizontal * math.cos(YAW)],
        rotation=[cy * sx, sy * cx, -sy * sx, cy * cx])


def review_camera():
    import bpy
    from mathutils import Vector
    scene = bpy.context.scene
    cam = bpy.data.objects.get("High Street Gameplay")
    if cam is None:
        cam = bpy.data.objects.new("High Street Gameplay", bpy.data.cameras.new("Gameplay"))
        scene.collection.objects.link(cam)
    settings = {"Camera": {}, "Transform": {}}
    configure(settings)
    x, y, z = settings["Transform"]["position"]
    cam.location = (x, -z, y)
    cam.rotation_euler = (Vector((START_X, 0, 0)) - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam.data.type = "PERSP"
    cam.data.sensor_fit = "VERTICAL"
    cam.data.angle_y = FOV
    scene.camera = cam
    scene.render.resolution_x, scene.render.resolution_y = 1600, 900
    for obj in scene.objects:
        if obj.name.startswith("token#"):
            obj.location.x = START_X
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.camera = cam
            space.region_3d.view_perspective = "CAMERA"
            space.region_3d.view_camera_zoom = 22
            area.tag_redraw()


if globals().get("__name__") == "__main__":
    import bpy
    path = Path(__file__).parent / "HighStreet.blend"
    if Path(bpy.data.filepath).resolve() == path.resolve():
        review_camera()
        bpy.ops.wm.save_as_mainfile(filepath=str(path))
        def snap():
            bpy.ops.screen.screenshot(filepath=str(path.with_name("Gameplay.png")))
        bpy.app.timers.register(snap, first_interval=1.5)
