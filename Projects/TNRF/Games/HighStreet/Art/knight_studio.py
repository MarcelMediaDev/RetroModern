# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/knight_studio.py
#  Description: Live Sir Binlid model review in a dedicated Blender instance.
# ======================================================================================================================

import bpy, pathlib, runpy, traceback, time
from mathutils import Vector
root=pathlib.Path(__file__).parent
scene=bpy.context.scene
scene.name="Sir Binlid | Collection Day"
for o in list(scene.objects): bpy.data.objects.remove(o,do_unlink=True)
def look(eye):
    for area in bpy.context.screen.areas:
        if area.type!='VIEW_3D':continue
        space=area.spaces.active
        space.overlay.show_overlays=False
        sh=space.shading
        sh.type='SOLID'
        sh.color_type='MATERIAL'
        sh.studio_light='paint.sl'
        sh.show_cavity=True
        sh.cavity_type='BOTH'
        sh.show_specular_highlight=True
        sh.background_type='VIEWPORT'
        sh.background_color=(.025,.043,.065)
        v=space.region_3d
        v.view_perspective='ORTHO'
        v.view_rotation=Vector(eye).to_track_quat('Z','Y')
        v.view_location=(0,0,1.37)
        v.view_distance=5.15
        area.tag_redraw()
last=None
def update():
    global last
    f=root/'champion.py'
    if not f.exists() or last==f.stat().st_mtime or time.time()-f.stat().st_mtime<.4:return .6
    last=f.stat().st_mtime
    try:
        runpy.run_path(str(f),init_globals=dict(root=root,scene=scene,look=look))
        msg='OK'
    except Exception: msg=traceback.format_exc()
    with (root/'knight.log').open('a') as out:print(msg,file=out)
    return .6
look((-3,-8,3))
bpy.app.timers.register(update,first_interval=.3)
