# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/relic_install.py
#  Description: Bind shared crystal parts to the existing eight fortress anchors.
# ======================================================================================================================

from pathlib import Path
import json
import runpy


def install(level,root):
    helpers=runpy.run_path(str(root/'packed.py'))
    guid,save=helpers['guid'],helpers['save']
    tracks=json.loads((root/'Reliquary/Tracks.json').read_text())
    objects=level['data']['objects']
    lookup={o['id']:o for o in objects}
    nodes={}
    scripts=root.parent/'Scripts/Lua'
    lines=(scripts/'WarderFrames.lua').read_text().splitlines()[:8]
    lines[5]=lines[5].replace('WarderFrames','VaultFrames')
    lines[6]='--  Description: Crystal tracks from Art/reliquary.py, installed by Art/relic_install.py.'
    lines.append('return {slots={')
    for i in (12,13,14,15,27,28,29,30):
        model='Nexus' if i%15==0 else 'Lock'
        mat=guid('VaultAzure.rmmat' if i<=15 else 'VaultCrimson.rmmat')
        fort=lookup[guid('match/Fort'+str(i))]['components']
        origin=fort['Transform']
        origin['position'][1]=2.4
        fort['MeshRenderer']=dict(mesh=guid('mesh/Vault'+model+'Light'),material=mat)
        clip=tracks[model]
        ids=[]
        for n,key in enumerate(['Dais']+clip['names']):
            uid=guid(f'vault/{i}/{key}')
            ids.append(uid)
            pos=[v*.001 for v in clip['idle'][0][7*n-7:7*n-4]]
            transform=dict(position=pos,rotation=[0,0,0,1],scale=[1,1,1]) if n else origin
            data=dict(Metadata=dict(name=f'{model} {i} {key}',active=True),Transform=transform,
                      MeshRenderer=dict(mesh=guid('mesh/Vault'+model+key),material=mat))
            nodes[uid]=dict(id=uid,parent=ids[0] if n else None,components=data)
        lines.append(f'[{i}]={{model="{model}",'+','.join(map(json.dumps,ids[1:]))+'},')
    objects[:]=[o for o in objects if o['id'] not in nodes]+list(nodes.values())
    lines.append('},')
    for model,clip in tracks.items():
        lines.append(model+'={')
        for action in ('idle','fall'):
            lines.append(action+'={')
            for row in clip[action]:
                assert len(row)==7*len(clip['names'])
                lines.append('{'+','.join(map(str,row))+'},')
            lines.append('},')
        lines.append('},')
    save(scripts/'VaultFrames.lua',('\n'.join(lines+['}',''])).encode())


if __name__=='__main__':
    art=Path(__file__).resolve().parent
    path=art.parent/'Scenes/HighStreet.rmscene'
    scene=json.loads(path.read_text())
    install(scene,art)
    runpy.run_path(str(art/'packed.py'))['save'](path,scene)
