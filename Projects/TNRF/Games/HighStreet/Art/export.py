# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/export.py
#  Description: Write spatially grouped vertex-painted glTF and stable arena scene references.
# ======================================================================================================================

import json,math,runpy
import numpy as np
river_depth=np.load(root/"Banks.npz")["wet"]
from collections import defaultdict
game=root.parent
assets=game/'Assets'
assets.mkdir(exist_ok=True)
(game/'Scenes').mkdir(exist_ok=True)
packed=runpy.run_path(str(root/'packed.py'))
save,guid,pack=packed['save'],packed['guid'],packed['pack']
def meta(file,importer,version,sub):
    save(assets/(file+'.meta'),dict(format='rm.meta',version=1,data=dict(id=guid(file),importer=importer,importerVersion=version,settings={},subAssets=sub)))
def point(v):
    return (v.x,v.z,-v.y)
cells=defaultdict(lambda: ({},[]))
for ob in scene.objects:
    if ob.type!='MESH':continue
    data=ob.data
    data.calc_loop_triangles()
    rgb=tuple(round(max(.006,k),4) for k in data.materials[0].diffuse_color[:3])
    color=data.materials[0].name
    ground=ob.name.startswith(('land','bridge')) and color=='#557e46'
    water=ob.name.startswith('land') and color in ('#135475','#12667c','#147e87','#31918a')
    if ground: rgb=(.78,.83,.84)
    for tri in data.loop_triangles:
        ctr=tri.center
        key='Block_%d_%d'%(math.floor(ctr.x/24), math.floor(ctr.y/24))
        if ground:key='Vale'+key
        if water:key='Water'+key
        if ob.name.startswith('token'):key='Courier'
        verts,idx=cells[key]
        normal=point(tri.normal)
        for vi in tri.vertices:
            pt=data.vertices[vi].co
            x,y,z=pt
            uv=(.5+x/256,.5-y/256) if ground else ((x+.46*z)/6,(y-.7*z)/6)
            paint=rgb
            if water:
                # Continuous depth tint across spatial batches and face boundaries.
                t=float(river_depth[round(y*4)+512,round(x*4)+512])
                shoal=max(0,1-max(t,0)*.26)**2
                light=.5+.46*math.sin(.85*x+.41*y+math.sin(y*.75))
                paint=(.012+.074*shoal,.095+.245*shoal+.049*light,.17+.16*shoal+.044*light)
            elif key!='Courier':
                occlusion=.88+.12*min(1,max(0,z))
                if ground:occlusion=1
                cloud=.94+.065*math.sin(.39*x+.32*y)+.05*math.cos(.21*y-.63*x)
                lift=1.27 if ob.name.startswith(('districts','groves','councils','market')) else 1
                paint=tuple(min(1.,round(k*occlusion*cloud*lift,4)) for k in rgb)
            vert=point(pt)+normal+paint+uv
            idx.append(verts.setdefault(vert,len(verts)))
spin=game.parent/'Spin'
project=json.loads((spin/'Spin.rmproject').read_text())
project['data'].update(name='HighStreet',startupScene='Scenes/HighStreet.rmscene')
if not (game/'HighStreet.rmproject').exists():
    save(game/'HighStreet.rmproject',project)
level=json.loads((spin/'Scenes/Spin.rmscene').read_text())
sun,_,_,cam=level['data']['objects']
sun['id']=guid('light')
cam['id']=guid('camera')
cc=cam['components']
runpy.run_path(str(root/'framing.py'))['configure'](cc)
cc['Script']=dict(script='Scripts/Lua/Arena.lua',values={})
objects=level['data']['objects']=[sun,cam]
level['data']['environment']['sky'].update(sunDirection=[-.42,.8,-.43],sunIntensity=3.1,haze=1.8,exposure=.86)
sun['components']['Light'].update(intensity=.43,color=[1.,.91,.73])
import copy
for x,z in [(-14,8),(-11,-11),(11,12),(15,-7)]:
    glow=copy.deepcopy(sun)
    glow['id']=guid(str((x,z)))
    values=glow['components']
    values['Metadata']['name']='Reed light'
    values['Transform']['position']=[x,2.1,z]
    values['Light'].update(type='Point',color=[.09,.91,1.],intensity=14.,range=5.,castsShadows=False)
    objects.append(glow)
layout=runpy.run_path(str(root/'towers.py'))
for i,(x,y,_,_,kind) in enumerate(layout['CAMPS']):
    z=-y
    tint=([.2,1.,.85],[.87,.36,1.],[.21,.73,1.],[1.,.48,.19])[kind]
    light=copy.deepcopy(glow)
    light['id']=guid('camp'+str(i))
    values=light['components']
    values['Metadata']['name']='Geode light'
    values['Transform']['position']=[x,3.65,z]
    values['Light'].update(color=tint,intensity=80.,range=9.)
    objects.append(light)
# Remember the previous named batches before replacing their sidecar.
arena_meta=assets/'Arena.glb.meta'
old_keys=json.loads(arena_meta.read_text())['data']['subAssets'] if arena_meta.exists() else {}
sub=pack(assets/'Arena.glb',cells)
for key in sorted(cells):
    token=key=='Courier'
    objects.append(dict(id='f0240e69862a4c109e43caeb1165cb7d' if token else guid(key),parent=None,components=dict(
        Metadata=dict(name=key,active=True),Transform=dict(position=[-layout['SPAWN'],2.44,0] if token else [0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
        MeshRenderer=dict(mesh=guid('mesh/'+key),material=guid('Vale.rmmat' if key.startswith('Vale') else 'Water.rmmat' if key.startswith('Water') else 'Paint.rmmat')))))
meta('Arena.glb','gltf',1,sub)
for kind,texture in [('Paint','Pigment'),('Water','Flow'),('Vale','Vale')]:
    file=texture+'.png'
    meta(file,'texture',1,{})
    def settings(name,opts):
        path=assets/(name+'.meta')
        data=json.loads(path.read_text())
        data['data']['settings']=opts
        save(path,data)
    settings(file,dict(srgb=True))
    name=kind+'.rmmat'
    save(assets/name,dict(format='rm.material',version=2,data=dict(baseColor=[1.,1.,1.],texture=guid(file),doubleSided=True)))
    meta(name,'material',2,{})
    if kind=='Water':settings(name,dict(water=True))
# Existing maps retain artist-added objects, camera, lighting and environment.
# Remove retired spatial cells only; live ones keep their transform and material.
level_path=game/'Scenes/HighStreet.rmscene'
if level_path.exists():
    level=json.loads(level_path.read_text(encoding='utf-8-sig'))
    retired={guid(k.removeprefix('mesh/')) for k in old_keys.keys()-sub.keys()}
    current=level['data']['objects']
    current[:]=[o for o in current if o['id'] not in retired]
    known={o['id'] for o in current}
    current.extend(o for o in objects if o['id'] not in known)
if (assets/'Binlid.glb').exists():
    runpy.run_path(str(root/'actors.py'))['install'](level,root)
save(level_path,level)
