# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/crew.py
#  Description: Pack municipal workers and assemble their shared rigs in the arena.
# ======================================================================================================================

from collections import defaultdict
import json
from math import sin, tau
from pathlib import Path
import runpy

root = Path(__file__).parent
actors = runpy.run_path(str(root/'actors.py'))
guid, save = actors['guid'], actors['save']
parts = ('Body','LegL','LegR','Arm')


def install(pivots):
    path = root.parent/'Scenes/HighStreet.rmscene'
    level = json.loads(path.read_text())
    objects = level['data']['objects']
    generated = {}
    refs = []
    for slot in range(126):
        rank = slot%7
        role = 'Melee' if rank<3 else 'Ranged' if rank<6 else 'Siege'
        model = ('Teal' if slot%42<21 else 'Red')+role
        name = model+' '+str(slot+1)
        ids = []
        for part in ('Root',*parts):
            key = model+part
            uid = guid('crew/'+name+'/'+part)
            body = dict(Metadata=dict(name=name+' '+part,active=bool(ids)),
                        Transform=dict(position=pivots.get(key,[0,0,0]),rotation=[0,0,0,1],scale=[1,1,1]))
            if ids:
                body['MeshRenderer'] = dict(mesh=guid('mesh/'+key),material=guid('Paint.rmmat'))
            generated[uid] = dict(id=uid,parent=ids[0] if ids else None,components=body)
            ids.append(uid)
        refs.append('    '+json.dumps(ids).replace('[','{').replace(']','}')+',')
    objects[:] = [o for o in objects if o['id'] not in generated]+list(generated.values())
    target = root.parent/'Scripts/Lua/CrewRefs.lua'
    header = (target.parent/'HudRefs.lua').read_text().split('return {')[0].replace('HudRefs','CrewRefs').replace('match canvas','council crews').replace('hud.py','crew.py')
    save(target,(header+'return {\n'+'\n'.join(refs)+'\n}\n').encode())
    save(path,level)


def build():
    import bpy
    scene = bpy.context.scene
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.frame_end = 32
    scene.render.fps = 30
    cells = defaultdict(lambda: ({},[]))
    pivots = {}
    for team in ('Teal','Red'):
        for x,role in enumerate(('Melee','Ranged','Siege')):
            script = 'sweeper.py' if role=='Siege' else 'workers.py'
            before = set(bpy.data.objects)
            runpy.run_path(str(root/script),init_globals=dict(team=team,role=role,scene=scene,root=root))
            model = team+role
            rig = {}
            for ob in list(bpy.data.objects):
                if ob in before: continue
                part = ob['part']
                key = model+part
                u,v,h = ob['pivot']
                assert pivots.setdefault(key,(u,h,-v))==(u,h,-v)
                if part not in rig:
                    joint = bpy.data.objects.new(key,None)
                    scene.collection.objects.link(joint)
                    joint.location = (u+(x-1)*2.6,v+(-1.45 if team=='Teal' else 1.45),h)
                    joint.empty_display_size = .08
                    rig[part] = joint
                ob.parent = rig[part]
                ob.location = (-u,-v,-h)
                data = ob.data
                data.calc_loop_triangles()
                for tri in data.loop_triangles:
                    col = tuple(max(.006,min(1.,1.2*c)) for c in data.materials[tri.material_index].diffuse_color[:3])
                    n = tri.normal
                    for i in tri.vertices:
                        p = data.vertices[i].co
                        actors['vertex'](cells[key],(p.x-u,p.z-h,v-p.y),(n.x,n.z,-n.y),col)
            assert set(rig)==set(parts)
            for part,j in rig.items():
                z = j.location.z
                for frame in range(33):
                    t = frame*tau/32
                    if role=='Siege':
                        if part=='Arm': j.rotation_euler.z = 2*t
                        elif part!='Body': j.rotation_euler.x = t
                    else:
                        j.rotation_euler.x = sin(2*t)*dict(Body=0,Arm=.32,LegL=.6,LegR=-.6)[part]
                        j.location.z = z+.04*sin(2*t)**2
                        j.keyframe_insert('location',frame=frame+1)
                    j.keyframe_insert('rotation_euler',frame=frame+1)
    scene.frame_set(1)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            from mathutils import Vector
            space = area.spaces.active
            space.overlay.show_overlays = False
            space.shading.color_type = 'MATERIAL'
            space.shading.show_cavity = True
            v = space.region_3d
            v.view_location = (0,0,.85)
            v.view_distance = 7.8
            v.view_rotation = Vector((3,-12,8)).to_track_quat('Z','Y')
            v.view_perspective = 'ORTHO'
    file = root.parent/'Assets/Crew.glb'
    sub = actors['pack'](file,cells,pivots)
    save(file.with_suffix('.glb.meta'),dict(format='rm.meta',version=1,data=dict(
        id=guid(file.name),importer='gltf',importerVersion=1,settings={},subAssets=sub)))
    install(pivots)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'CouncilCrew.blend'))


if __name__=='__main__':
    build()
