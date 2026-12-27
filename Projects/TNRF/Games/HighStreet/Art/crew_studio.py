# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/crew_studio.py
#  Description: Live High Street crew model review in a dedicated Blender instance.
# ======================================================================================================================

import bpy, pathlib, runpy, traceback, time
from mathutils import Vector
root=pathlib.Path(__file__).parent
scene=bpy.context.scene
scene.name="High Street crew | Department of Highways"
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
        v.view_location=(0,0,0.8)
        v.view_distance=7.2
last={}
queue=[]
def tick():
    if queue:
        for _ in range(min(len(queue),4)):
            queue.pop(0).hide_viewport=False
        return .045
    for script,roles in [('workers',['Melee','Ranged']),('sweeper',['Siege'])]:
        f=root/(script+'.py')
        if not f.exists() or last.get(script)==f.stat().st_mtime or time.time()-f.stat().st_mtime<.35: continue
        last[script]=f.stat().st_mtime
        try:
            for ob in list(scene.objects):
                if ob.get('crew') in roles:
                    data=ob.data
                    bpy.data.objects.remove(ob,do_unlink=True)
                    if not data.users:bpy.data.meshes.remove(data)
            for role in roles:
                for team in ['Teal','Red']:
                    before=set(bpy.data.objects)
                    runpy.run_path(str(f),init_globals=dict(scene=scene,root=root,role=role,team=team))
                    for ob in bpy.data.objects:
                        if ob in before:continue
                        ob['crew']=role
                        ob['team']=team
                        ob.location=({'Melee':-2.45,'Ranged':0,'Siege':2.45}[role],-1.55 if team=='Teal' else 1.55,0)
                        ob.hide_viewport=True
                        queue.append(ob)
            msg=script+' OK '+str(len(queue))
        except Exception:msg=traceback.format_exc()
        with (root/'crew.log').open('a') as out:print(msg,file=out)
        return .1
    return .5
look((3,-12,7))
bpy.app.timers.register(tick,first_interval=.2)
