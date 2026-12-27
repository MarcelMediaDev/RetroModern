# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/payday.py
#  Description: Install the Payday token, mechanical cues and the original presenter in the studio scene.
# ======================================================================================================================

"""Run after table.py, payday_coin.py, host_studio.py -- export and payday_sounds.py --stage."""

import argparse
import json
from pathlib import Path
import uuid

from table import HERE, encode, put

STAGE = HERE.parents[4] / 'Build/CrazyWheelStudioPreview/PaydayAssets'


def uid(name):
    return uuid.uuid5(uuid.NAMESPACE_URL, 'CrazyWheel/Payday/'+name).hex


def install(game):
    assets = game/'Assets'
    scene = game/'Scenes/CrazyWheel.rmscene'
    level = json.loads(scene.read_bytes())
    objs = level['data']['objects']
    made, refs = [], {}

    def deploy(folder, source):
        dest = assets/folder/source.name
        dest.parent.mkdir(exist_ok=True)
        meta = dest.with_name(dest.name+'.meta')
        data = json.loads(source.with_name(source.name+'.meta').read_bytes())
        if meta.exists():
            existing = json.loads(meta.read_bytes())
            assert existing['data']['id']==data['data']['id'], str(meta)
            if source.suffix=='.glb':
                parts = existing['data']['subAssets']
                for name,key in data['data']['subAssets'].items():
                    assert parts.setdefault(name,key)==key, name
                put(meta,encode(existing))
        else:
            put(meta,encode(data))
        put(dest,source.read_bytes())
        return json.loads(meta.read_bytes())['data']

    def add(key,parent=None,pos=(0,0,0),active=True,**components):
        assert key not in refs
        refs[key] = uid(key)
        made.append(dict(id=uid(key),parent=refs[parent] if parent else None,components=dict(
            Metadata=dict(name='Payday | '+key,active=active),
            Transform=dict(position=list(pos),rotation=[0,0,0,1],scale=[1,1,1]),**components)))

    meshes = deploy('Models',STAGE/'Payday.glb')['subAssets']
    for name in ('Token','Plunger'):
        add(name,active=False,MeshRenderer=dict(mesh=meshes['mesh/'+name],material='b49c2e093a1d5d2d896fbe59bdff46b1'))
    for key,volume in dict(Shuffle=.34,Red=.52,Blue=.54,Launch=.56,Land=.56,Shine=.42).items():
        if (assets/'Audio/Music/wheel.wav').exists():
            sound = json.loads((assets/'Audio'/('Payday'+key+'.wav.meta')).read_bytes())['data']['id']
        else:
            sound = deploy('Audio',STAGE/'Audio'/('Payday'+key+'.wav'))['id']
        add(key,AudioSource=dict(sound=sound,volume=volume,pitch=1,loop=False,playOnStart=False,
                                 spatial=False,minDistance=1,maxDistance=25,bus='Effects'))

    # The tabletop owns no bonus buttons. Retire only the old generated controls.
    retired = {uid(key) for key in ('Ribbon','Band','Caption','Crown','Sun','Moon','Flip','Top',
                                     'Bottom','Foot','Prompt','Gleam')}
    sound_refs = refs
    refs = {}
    parts = deploy('Models',STAGE.parent/'Presenter/StudioHost.glb')['subAssets']
    retired.add(uid('Mouth'))  # her smile is now painted directly onto the head
    texture = assets/'Textures/PresenterPaint.png'
    material = assets/'Materials/PresenterPaint.rmmat'
    def generated(path, kind, version, settings):
        meta = path.with_name(path.name+'.meta')
        if meta.exists():
            data = json.loads(meta.read_bytes())['data']
            assert data['importer']==kind
            return data['id']
        data = dict(id=uid(path.name),importer=kind,importerVersion=version,settings=settings,subAssets={})
        put(meta,encode(dict(format='rm.meta',version=1,data=data)))
        return data['id']

    paint = generated(texture,'texture',1,dict(srgb=True))
    skin = generated(material,'material',2,{})
    put(texture,(HERE/'PresenterPaint.png').read_bytes())
    put(material,encode(dict(format='rm.material',version=2,
                             data=dict(baseColor=[1.,1.,1.],texture=paint,doubleSided=True))))

    # The window pass blends over the actual stage without writing depth.
    # Black tint suppresses reflection, leaving only contact darkening.
    contact = assets/'Materials/PresenterContact.rmmat'
    shadow = generated(contact,'material',2,dict(window=True))
    put(contact,encode(dict(format='rm.material',version=2,
                            data=dict(baseColor=[0.,0.,0.],texture='',doubleSided=False))))

    def body(key,parent=None,pos=(0,0,0),active=True,mesh=None):
        add(key,parent,pos,active,MeshRenderer=dict(mesh=parts['mesh/HostUV'+(mesh or key)],
                                                   material=shadow if key=='Shadow' else skin))
        made[-1]['components']['Metadata']['name'] = 'Presenter | '+key

    for mark in ('MasterMark','FloorMark'):
        add(mark,active=False,MeshRenderer=dict(mesh=parts['mesh/HostUV'+mark],
                                                            material='473456d39eef58a594051d4cad96e596'))
    body('Shadow')
    body('Dock')
    body('Base',pos=(-1.55,.006,.46))
    body('Jacket','Base',(0,.971,0))
    body('Head','Jacket',(0,.569,0))
    body('Eyes','Head',active=False)
    body('Pony','Head')
    for side,sign in [('R',-1),('L',1)]:
        body('Thigh'+side,'Base',(.088*sign,.898,0))
        body('Shin'+side,'Thigh'+side,(0,-.405,0))
        body('Foot'+side,'Shin'+side,(0,-.381,0))
        body('Upper'+side,'Jacket',(.186*sign,.429,0))
        body('Lower'+side,'Upper'+side,(0,-.282,0))
        body('Mic'+side,'Lower'+side,(0,-.253,0),side=='R')
    body('Free','LowerL',(0,-.253,0))
    body('FreeR','LowerR',(0,-.253,0),False)
    body('Grip','LowerL',(0,-.253,0),False)
    body('Remote','LowerR',(0,-.253,0),False)
    for key in ('Switch','Thumb','Signal'):
        body(key,'Remote')
    add('Jack','Remote',(.021,-.20,0))
    for index in range(1,15):
        body('Lead'+str(index),mesh='Lead')
    owned = retired | set(refs.values()) | set(sound_refs.values())
    objs[:] = [o for o in objs if o['id'] not in owned] + made
    assert len({o['id'] for o in objs})==len(objs)
    put(scene,encode(level))
    header = (game/'Scripts/Lua/Show.lua').read_text().splitlines()[:8]
    for name,items in [('Payday',sound_refs),('Presenter',refs)]:
        header[5] = f'--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/{name}Refs.lua'
        header[6] = '--  Description: Studio objects generated by Art/payday.py.'
        lines = header+['','return {']+['    '+key+'="'+value+'",' for key,value in items.items()]
        put(game/f'Scripts/Lua/{name}Refs.lua', ('\n'.join(lines+['}'])+'\n').encode())
    print(len(made),'presenter and booth objects in',game)


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--project',type=Path,default=HERE.parent)
    install(parser.parse_args().project)
