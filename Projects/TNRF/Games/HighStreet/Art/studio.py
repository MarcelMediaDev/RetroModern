# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/studio.py
#  Description: Run the live art review in a dedicated Blender window.
# ======================================================================================================================

import bpy, pathlib, traceback, time
from mathutils import Vector
root=pathlib.Path(__file__).parent
scene=bpy.context.scene
scene.name="The High Street"
for o in list(scene.objects): bpy.data.objects.remove(o,do_unlink=True)
def view(target=(0,0,0),distance=45):
    for area in bpy.context.screen.areas:
        if area.type!='VIEW_3D': continue
        space=area.spaces.active
        space.overlay.show_overlays=False
        sh=space.shading
        sh.type='SOLID'
        sh.color_type='MATERIAL'
        sh.show_cavity=True
        sh.cavity_type='BOTH'
        sh.show_shadows=True
        sh.shadow_intensity=.35
        sh.background_type='VIEWPORT'
        sh.background_color=(.03,.055,.085)
        v=space.region_3d
        v.view_perspective='ORTHO'
        v.view_rotation=Vector((.707,.707,-1.48256)).to_track_quat('-Z','Y')
        v.view_location=target
        v.view_distance=distance
        area.tag_redraw()
last={}
def update():
    for name in ('palette','land','bridge','market','groves','councils','districts','review'):
        f=root/(name+'.py')
        if not f.exists() or last.get(name)==f.stat().st_mtime or time.time()-f.stat().st_mtime<.6: continue
        last[name]=f.stat().st_mtime
        try:
            env=globals() if name=='palette' else dict(globals())
            if name not in ('palette','review'): begin(name)
            exec(compile(f.read_text(encoding='utf-8-sig'),str(f),'exec'),env)
            if name not in ('palette','review'): finish()
            (root/'studio.log').open('a').write(name+' OK\n')
        except Exception:
            (root/'studio.log').open('a').write(traceback.format_exc())
        return .45
    return 1
view()
bpy.app.timers.register(update,first_interval=.6)
