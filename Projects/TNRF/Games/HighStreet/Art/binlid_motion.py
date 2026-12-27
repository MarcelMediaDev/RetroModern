# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/binlid_motion.py
#  Description: Export Sir Binlid's painted armour and Blender actions to the arena.
# ======================================================================================================================

from collections import defaultdict
from pathlib import Path
import json
import math
import runpy

root = Path(__file__).resolve().parent
game = root.parent
assets = game/'Assets'
tools = runpy.run_path(str(root/'packed.py'))
save, guid = tools['save'], tools['guid']
hero = 'f0240e69862a4c109e43caeb1165cb7d'


def meta(name, importer, sub=None):
    data = dict(id=guid(name), importer=importer, importerVersion=2 if importer=='material' else 1,
                settings=dict(srgb=True) if importer=='texture' else {}, subAssets=sub or {})
    save(assets/(name+'.meta'),dict(format='rm.meta',version=1,data=data))


def install(level, art):
    # The draft can assign the knight to any slot, including a mirror match.
    layout = json.loads((art/'BinlidRig.json').read_text())
    objects = level['data']['objects']
    nodes = {}
    for i in range(10):
        anchor = guid('match/Bot'+str(i)) if i else hero
        for key,parent,position,mesh,material in layout:
            uid = guid(f'knight/{i}/{key}')
            parts = dict(Metadata=dict(name='Binlid '+key,active=bool(parent)),
                         Transform=dict(position=position,rotation=[0,0,0,1],scale=[1,1,1]))
            if mesh:
                parts['MeshRenderer'] = dict(mesh=guid('mesh/'+mesh),material=guid(material+'.rmmat'))
            nodes[uid] = dict(id=uid,parent=guid(f'knight/{i}/{parent}') if parent else anchor,components=parts)
    objects[:] = [o for o in objects if o['id'] not in nodes]+list(nodes.values())


def xyz(v):
    return (v.x,v.z,-v.y)


def build():
    import bpy
    from mathutils import Matrix, Vector
    sc = bpy.context.scene
    rig = bpy.data.objects['Sir Binlid | Performance']
    bones = list(rig.data.bones)
    assert len(bones)==23 and bones[0].name=='Root'
    cells = defaultdict(lambda: ({},[]))
    materials = defaultdict(set)
    rig.data.pose_position='REST'
    sc.frame_set(1)
    graph = bpy.context.evaluated_depsgraph_get()
    for obj in sc.objects:
        if not obj.get('pilot'):
            continue
        # Bake the closed grip. Split at armour boundaries so plates stay rigid.
        bone = obj.vertex_groups[0].name
        data = obj.evaluated_get(graph).data
        data.calc_loop_triangles()
        # The padded shirt is weighted to both spine joints in Blender. The rigid
        # hip mesh only needs the skirt and a tapered join inside the closed cuirass.
        shirt = obj.name == 'Gambeson'
        for tri in data.loop_triangles:
            if shirt and any(data.vertices[v].co.z > 1.85 for v in tri.vertices):
                continue
            mat = 'Sir'+data.materials[tri.material_index].name.split()[-1]
            materials[bone].add(mat)
            table,indices = cells[mat+'_'+bone]
            for i in tri.loops:
                point = data.vertices[data.loops[i].vertex_index].co
                if shirt and point.z > 1.6:
                    point = Vector((point.x*.55,point.y*.55,point.z))
                u,v = data.uv_layers.active.data[i].uv
                vert = xyz(point-rig.data.bones[bone].head_local)+xyz(data.corner_normals[i].vector)+(1,1,1,u,1-v)
                indices.append(table.setdefault(vert,len(table)))
    rig.data.pose_position='POSE'
    assert sum(len(idx) for _,idx in cells.values())==(4139-32)*3
    for name in ('Head','Extras','Uniform'):
        key='Sir'+name
        save(assets/(key+'.png'),(root/'BinlidSkin'/(name+'Paint.png')).read_bytes())
        meta(key+'.png','texture')
        save(assets/(key+'.rmmat'),dict(format='rm.material',version=2,data=dict(
            baseColor=[1.,1.,1.],texture=guid(key+'.png'),doubleSided=True)))
        meta(key+'.rmmat','material')
    meta('SirMotion.glb','gltf',tools['pack'](assets/'SirMotion.glb',cells))
    layout=[]
    for b in bones:
        delta = b.head_local-(b.parent.head_local if b.parent else Vector())
        for j,mat in enumerate(sorted(materials[b.name]) or [None]):
            key=b.name
            parent=b.parent.name if b.parent else None
            layout.append([key+mat if j else key,key if j else parent,[0]*3 if j else xyz(delta),
                           mat+'_'+key if mat else None,mat])
    save(root/'BinlidRig.json',layout)
    lines=(game/'Scripts/Lua/KitRefs.lua').read_text().splitlines()[:8]
    lines[5]=lines[5].replace('KitRefs','BinlidFrames')
    lines[6]='--  Description: Generated local joint samples and GUIDs from Art/binlid_motion.py.'
    lines+=['return {','    slots={']
    for i in range(10):
        ids=[guid(f'knight/{i}/{b.name}') for b in bones]
        lines.append(f'        [{i}]={{'+','.join(json.dumps(x) for x in ids)+'},')
    lines+=['    },']
    basis=Matrix.Rotation(-math.pi/2,3,'X')
    for number in range(1,18):
        action=next(a for a in bpy.data.actions if a.name.startswith(f'{number:02} '))
        rig.animation_data.action=action
        last=int(action.frame_range[1])-1
        lines.append(f'    [{number}]={{ -- '+action.name)
        previous={}
        for j in range(last+1):
            sc.frame_set(j+1)
            row=[]
            for b in bones:
                pb=rig.pose.bones[b.name]
                axes=basis@b.matrix_local.to_3x3()
                if b.name in ('Root','Hips','Weapon'):
                    row.extend(round(x*10000) for x in axes@pb.location)
                rot=axes@pb.matrix_basis.to_3x3()@axes.transposed()
                angles=rot.to_euler('XYZ',previous[b.name]) if j else rot.to_euler('XYZ')
                previous[b.name]=angles
                row.extend(round(math.degrees(x)*100) for x in angles)
            lines.append('        {'+','.join(map(str,row))+'},')
        lines.append('    },')
    save(game/'Scripts/Lua/BinlidFrames.lua',('\n'.join(lines+['}',''])).encode())
    path=game/'Scenes/HighStreet.rmscene'
    level=json.loads(path.read_text())
    install(level,root)
    save(path,level)


if __name__=='__main__':
    build()
