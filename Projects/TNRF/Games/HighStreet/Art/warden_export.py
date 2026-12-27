# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/warden_export.py
#  Description: Bake the warder review rig into shared High Street tower parts and motion tracks.
# ======================================================================================================================

from pathlib import Path
import json
import math
import runpy

art=Path(__file__).resolve().parent
game=art.parent
assets=game/'Assets'
loose={'WingL','WingR','Ratchet','FistR','FistL'}
helpers=runpy.run_path(str(art/'binlid_motion.py'))
save,guid,xyz,meta=(helpers[k] for k in ('save','guid','xyz','meta'))


def install(level,root):
    plan=runpy.run_path(str(root/'towers.py'))
    parts=json.loads((root/'WardenRig.json').read_text())
    objects=level['data']['objects']
    lookup={o['id']:o for o in objects}
    nodes={}
    slots=[]
    for n,(x,y) in enumerate(plan['TOWERS']):
        index=n+1 if n<11 else n+5
        team='Azure' if n<11 else 'Crimson'
        mat=guid('Warder'+team+'.rmmat')
        base=guid('match/Fort'+str(index))
        fort=lookup[base]['components']
        assert fort['Transform']['position'][::2]==[x,-y]
        u=max(0,min(1,(abs(x)-48)/16))
        heading=math.radians(90+plan['HEADINGS'][x,y])
        origin=dict(position=[x,2.4*u*u*(3-2*u),-y],
                    rotation=[0,math.sin(heading/2),0,math.cos(heading/2)],scale=[1,1,1])
        fort['Transform']=origin
        fort['MeshRenderer']=dict(mesh=guid('mesh/WarderIdle'),material=mat)
        ids=[]
        for key in ['Rig','Ruin']+parts:
            uid=guid('warder/'+str(index)+'/'+key)
            ids.append(uid)
            child=key in parts
            transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]) if child else origin
            data=dict(Metadata=dict(name=f'Warder {index} {key}',active=child),Transform=transform)
            if key!='Rig':
                data['MeshRenderer']=dict(mesh=guid('mesh/Warder'+key),material=mat)
            nodes[uid]=dict(id=uid,parent=ids[0] if child else None,components=data)
        slots.append(f'    [{index}]={{dx={math.sin(heading):.7f},dz={math.cos(heading):.7f},'+
                     ','.join(map(json.dumps,ids))+'},')
    objects[:]=[o for o in objects if o['id'] not in nodes]+list(nodes.values())
    return slots


def build():
    import bpy
    from mathutils import Matrix
    assert Path(bpy.data.filepath).name=='Warden_Motion.blend'
    scene=bpy.context.scene
    groups=sorted((o for o in scene.objects if o.type=='EMPTY'),key=lambda o:o.name)
    names=[o.name.removesuffix(' pivot').replace(' ','') for o in groups]
    assert len(set(names))==len(groups) and sum(len(o.children) for o in groups)==122
    save(art/'WardenRig.json',names)
    for team in ('Azure','Crimson'):
        name='Warder'+team
        image=bpy.data.images[team]
        save(assets/(name+'.png'),bytes(image.packed_file.data))
        meta(name+'.png','texture')
        save(assets/(name+'.rmmat'),dict(format='rm.material',version=2,data=dict(
            baseColor=[1.,1.,1.],texture=guid(name+'.png'),doubleSided=True)))
        meta(name+'.rmmat','material')
    cells={}

    def append(key,o,m):
        mesh=o.data
        mesh.calc_loop_triangles()
        table,indices=cells.setdefault('Warder'+key,({},[]))
        normal=m.to_3x3()
        for tri in mesh.loop_triangles:
            for j in tri.loops:
                v=mesh.vertices[mesh.loops[j].vertex_index]
                u,w=mesh.uv_layers.active.data[j].uv
                vert=xyz(m@v.co)+xyz(normal@mesh.corner_normals[j].vector)+(1,1,1,u,1-w)
                indices.append(table.setdefault(vert,len(table)))

    for frame,combined in [(1,'Idle'),(279,'Ruin')]:
        scene.frame_set(frame)
        for group,name in zip(groups,names):
            for o in group.children:
                if frame==1: append(name,o,o.matrix_local)
                if frame==1 or name not in loose:
                    append(combined,o,o.matrix_world)
    meta('Warders.glb','gltf',helpers['tools']['pack'](assets/'Warders.glb',cells))
    path=game/'Scenes/HighStreet.rmscene'
    level=json.loads(path.read_text())
    slots=install(level,art)
    basis=Matrix.Rotation(-math.pi/2,3,'X')
    lines=(game/'Scripts/Lua/BinlidFrames.lua').read_text().splitlines()[:8]
    lines[5]=lines[5].replace('BinlidFrames','WarderFrames')
    lines[6]='--  Description: Generated from Warden_Motion.blend by Art/warden_export.py.'
    lines+=['return {slots={',*slots,'},']
    for label,start,end in [('fire',1,66),('fall',137,279)]:
        lines.append(label+'={')
        previous={}
        for f in range(start,end+1):
            scene.frame_set(f)
            row=[]
            for group,name in zip(groups,names):
                q=group.rotation_quaternion.to_matrix()
                r=basis@q@basis.transposed()
                e=r.to_euler('XYZ',previous[group]) if f>start else r.to_euler('XYZ')
                previous[group]=e
                pos=group.location.copy()
                # Settle outer fragments below ground before switching to compact rubble.
                if f>247 and name in loose:
                    pos.z-=3*((f-247)/32)**2
                row.extend(round(x*1000) for x in xyz(pos))
                row.extend(round(math.degrees(x)*100) for x in e)
            lines.append('    {'+','.join(map(str,row))+'},')
        lines.append('},')
    save(game/'Scripts/Lua/WarderFrames.lua',('\n'.join(lines+['}',''])).encode())
    save(path,level)
    print(len(groups),'parts',len(slots),'towers',sum(len(v[1]) for k,v in cells.items() if k=='WarderIdle')//3,'triangles')


if __name__=='__main__':
    build()

