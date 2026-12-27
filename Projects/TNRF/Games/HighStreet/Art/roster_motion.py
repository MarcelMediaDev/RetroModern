# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/roster_motion.py
#  Description: Bake the approved solo performances for High Street's rigid joint player.
# ======================================================================================================================

from collections import defaultdict
import json
import math
from pathlib import Path
import runpy

art = Path(__file__).resolve().parent
game = art.parent
assets = game/'Assets'
knight = runpy.run_path(str(art/'binlid_motion.py'))
save, guid, xyz, meta = (knight[k] for k in ('save','guid','xyz','meta'))
roster = dict(forklift='BigDot', hedge='SkintSteve', badger='Brockley', kettle='MagsKettle',
              pylon='Volt', warden='Kayleigh', dart='RickyOche', lollipop='Pat', seer='Lottie')


def joint(champ, slot, key):
    return guid(f'performance/{champ}/{slot}/{key}')


def install(level, root):
    layouts = json.loads((root/'RosterRig.json').read_text())
    nodes = {}
    for champ, layout in layouts.items():
        for slot in range(10):
            anchor = guid('match/Bot'+str(slot)) if slot else knight['hero']
            for key, parent, position, mesh, material in layout:
                uid = joint(champ, slot, key)
                parts = dict(Metadata=dict(name=champ+' '+key,active=bool(parent)),
                             Transform=dict(position=position,rotation=[0,0,0,1],scale=[1,1,1]))
                if mesh:
                    parts['MeshRenderer'] = dict(mesh=guid('mesh/'+mesh),material=guid(material+'.rmmat'))
                nodes[uid] = dict(id=uid,parent=joint(champ,slot,parent) if parent else anchor,components=parts)
    objects = level['data']['objects']
    objects[:] = [o for o in objects if o['id'] not in nodes]+list(nodes.values())


def geometry(scene, rig, name, textures):
    from mathutils import Vector
    cells = defaultdict(lambda: ({},[]))
    materials = defaultdict(set)
    bones = rig.data.bones
    for obj in scene.objects:
        if obj.type!='MESH':
            continue
        data = obj.data
        data.calc_loop_triangles()
        groups = [g.name for g in obj.vertex_groups]
        edges = defaultdict(list)
        for tri in data.loop_triangles:
            weights = defaultdict(float)
            for i in tri.vertices:
                for g in data.vertices[i].groups:
                    weights[groups[g.group]] += g.weight
            bone = max(weights,key=weights.get)
            image = data.materials[tri.material_index].node_tree.nodes.active.image
            material = 'Cast'+Path(image.name).stem
            if material not in textures:
                textures[material] = bytes(image.packed_file.data)
            materials[bone].add(material)
            table, indices = cells[name+'_'+bone+'_'+material]
            corners = []
            for loop in tri.loops:
                i = data.loops[loop].vertex_index
                point = data.vertices[i].co-bones[bone].head_local
                u,v = data.uv_layers.active.data[loop].uv
                vert = xyz(point)+xyz(data.corner_normals[loop].vector)+(1,1,1,u,1-v)
                corners.append((i,table.setdefault(vert,len(table)),vert))
                indices.append(corners[-1][1])
            if len(groups)>1:
                for a,b in zip(corners,corners[1:]+corners[:1]):
                    edges[tuple(sorted((a[0],b[0])))].append((bone,table,indices,a,b))
        # Close both sides of splits in continuous fabric. Tuck each cut edge
        # towards its joint so an elbow flex cannot expose a hollow sleeve.
        for pair in edges.values():
            if len(pair)!=2 or pair[0][0]==pair[1][0]:
                continue
            for i,(bone,table,indices,a,b) in enumerate(pair):
                other = pair[1-i][0]
                pivot = bones[other] if bones[other].parent==bones[bone] else bones[bone]
                centre = xyz(pivot.head_local-bones[bone].head_local)
                tip = centre+a[2][3:]
                indices.extend((b[1],a[1],table.setdefault(tip,len(table))))
    asset = name+'Motion.glb'
    meta(asset,'gltf',knight['tools']['pack'](assets/asset,cells))
    layout = []
    for b in bones:
        delta = b.head_local-(b.parent.head_local if b.parent else Vector())
        for i,mat in enumerate(sorted(materials[b.name]) or [None]):
            layout.append([b.name+mat if i else b.name,b.name if i else b.parent.name if b.parent else None,
                           [0]*3 if i else xyz(delta),name+'_'+b.name+'_'+mat if mat else None,mat])
    return layout


def tracks(scene, rig, champ):
    import bpy
    from mathutils import Matrix
    bones = list(rig.data.bones)
    assert bones[0].name=='Root'
    basis = Matrix.Rotation(-math.pi/2,3,'X')
    axes = [basis@b.matrix_local.to_3x3() for b in bones]
    poses = [rig.pose.bones[b.name] for b in bones]
    clips = {}
    translated, scaled = set(), set()
    for n in range(1,17):
        act = next(a for a in bpy.data.actions if a.name.startswith(f'{rig.data.name} | {n:02} '))
        rig.animation_data.action = act
        rig.animation_data.action_slot = act.slots[0]
        if champ=='badger' and n==9:
            runpy.run_path(str(art/'sett_collapse.py'))['slide'](scene,rig)
        count = int(act.frame_range[1])-1
        rows = []
        previous = {}
        # Keep full rate for attacks and fine prop work. Sample long motions at 30 Hz.
        samples = count if count<=90 or champ=='dart' else (count+1)//2
        for frame in range(samples+1):
            scene.frame_set(1+round(frame*count/samples))
            row = []
            for i,(pb,axis) in enumerate(zip(poses,axes)):
                pos = [round(x*10000) for x in axis@pb.location]
                if any(pos):
                    translated.add(i)
                scale = round(pb.scale.x*10000)
                if scale!=10000:
                    scaled.add(i)
                rot = axis@pb.rotation_quaternion.to_matrix()@axis.transposed()
                e = rot.to_euler('XYZ',previous[i]) if frame else rot.to_euler('XYZ')
                previous[i] = e
                row.append((pos,[round(math.degrees(x)*100) for x in e],scale))
            rows.append(row)
        clips[n] = rows
    lines = ['    '+champ+'={slots={']
    for slot in range(10):
        lines.append(f'        [{slot}]={{'+','.join(json.dumps(joint(champ,slot,b.name)) for b in bones)+'},')
    lines.append('    },')
    for label,keys in [('pos',translated),('scale',scaled)]:
        lines.append('    '+label+'={'+','.join(f'[{i+1}]=true' for i in sorted(keys))+'},')
    for n,rows in clips.items():
        lines.append(f'    [{n}]={{')
        for row in rows:
            values = []
            for i,(pos,rot,scale) in enumerate(row):
                if i in translated:
                    values.extend(pos)
                values.extend(rot)
                if i in scaled:
                    values.append(scale)
            lines.append('        {'+','.join(map(str,values))+'},')
        lines.append('    },')
    return lines+['    },']


def build():
    import bpy
    layouts, textures = {}, {}
    lua = game/'Scripts/Lua'
    lines = (lua/'BinlidFrames.lua').read_text().splitlines()[:8]
    lines[5] = lines[5].replace('BinlidFrames','RosterFrames')
    lines[6] = '--  Description: Generated by Art/roster_motion.py from the nine solo rigs.'
    lines.append('return {')
    for champ,name in roster.items():
        bpy.ops.wm.open_mainfile(filepath=str(art/'RosterMotion'/(name+'.blend')))
        scene = bpy.context.scene
        rig, = [o for o in scene.objects if o.type=='ARMATURE']
        print(champ,rig.data.name,flush=True)
        layouts[champ] = geometry(scene,rig,name,textures)
        lines.extend(tracks(scene,rig,champ))
    for mat,data in textures.items():
        save(assets/(mat+'.png'),data)
        meta(mat+'.png','texture')
        save(assets/(mat+'.rmmat'),dict(format='rm.material',version=2,data=dict(
            baseColor=[1.,1.,1.],texture=guid(mat+'.png'),doubleSided=True)))
        meta(mat+'.rmmat','material')
    save(art/'RosterRig.json',layouts)
    save(lua/'RosterFrames.lua',('\n'.join(lines+['}',''])).encode())
    path = game/'Scenes/HighStreet.rmscene'
    level = json.loads(path.read_text())
    install(level,art)
    save(path,level)


if __name__=='__main__':
    build()

