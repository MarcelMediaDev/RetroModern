# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/actors.py
#  Description: Export the articulated champion, practice targets and ability meshes into the existing arena scene.
# ======================================================================================================================

from collections import defaultdict
from math import cos, sin, tau
from pathlib import Path
import json
import runpy
import struct
import numpy as np

packed = runpy.run_path(str(Path(__file__).with_name('packed.py')))
save, guid, pack = packed['save'], packed['guid'], packed['pack']
hero = 'f0240e69862a4c109e43caeb1165cb7d'
bones = dict(Torso=None, Head='Torso', LegL=None, LegR=None, ArmL='Torso', ArmR='Torso',
             Cape='Torso', Weapon='ArmR')


def vertex(bucket, pt, normal, color):
    vertices, indices = bucket
    x, y, z = pt
    v = (x, y, z, *normal, *color, x*.47+z*.35, y*.47+z*.15)
    indices.append(vertices.setdefault(v,len(vertices)))


def champion(scene, cells):
    pivots = {}
    for ob in scene.objects:
        part = ob.get('part')
        if not part:
            continue
        assert part in bones, part
        u,v,h=ob['pivot']
        pivot = u,h,-v
        assert pivots.setdefault(part,pivot)==pivot
        data=ob.data
        data.calc_loop_triangles()
        for tri in data.loop_triangles:
            material=data.materials[tri.material_index]
            color=tuple(max(.006,min(1.,1.2*c)) for c in material.diffuse_color[:3])
            n=tri.normal
            for i in tri.vertices:
                p=data.vertices[i].co
                vertex(cells[part], (p.x-u,p.z-h,v-p.y), (n.x,n.z,-n.y), color)
    assert pivots.keys()==bones.keys(), bones.keys()-pivots.keys()
    return pivots


def equipment(cells):
    def face(name,col,*points):
        p,q,r=map(np.asarray,points[:3])
        normal=np.cross(q-p,r-p)
        normal/=np.linalg.norm(normal)
        rgb=tuple((k/255)**2.2 for k in bytes.fromhex(col))
        for i in range(1,len(points)-1):
            for pt in (points[0],points[i],points[i+1]):
                vertex(cells[name],pt,normal,rgb)

    def ring(name,col,r,w,y=0,count=32,fill=1):
        for i in range(count):
            a,b=i*tau/count,(i+fill)*tau/count
            face(name,col,*[(u*cos(t),y,u*sin(t)) for u,t in
                            [(r,a),(r-w,a),(r-w,b),(r,b)]])

    ring('Footing','37e5de',1,.047)
    ring('Footing','bbead8',1.07,.047,.002,12,.48)
    for name,col in [('Move','60ffad'),('Attack','ff553f'),('Cast','42ddff')]:
        ring(name,col,1,.085)
        for i in range(4):
            a=i*tau/4
            face(name,col,*[(r*cos(t),.01,r*sin(t)) for r,t in
                            [(.77,a),(.5,a+.28),(.5,a-.28)]])
    ring('Blast','ffb738',1,.043)
    ring('Blast','ffdc92',.93,.022,0,32,.62)
    ring('Guard','72ecff',1.12,.085)
    ring('Hit','ffdf90',1,.15,.04,8,.64)
    for i in range(10):
        a=i*tau/10
        def radial(r,h,t):
            return r*cos(t),h,r*sin(t)
        for name,col,r,h in [('Guard','befcff',1.1,.46),('Hit','fff0ba',.78,.79)]:
            face(name,col,radial(r,0,a-.13),radial(r+.15,h,a),radial(r,0,a+.13))
        face('Burn','ff7426',radial(.66,0,a-.27),radial(.79,.78+.24*sin(3*a),a+.21),radial(.66,0,a+.28))
    # A segmented grapple along local +Z, scaled to the distance to the hooked target.
    for i in range(15):
        a,b=i/15,(i+.88)/15
        for x,y in [(.05,0),(0,.05)]:
            face('Chain','ffbf46' if i%2 else 'ffeec5',(-x,-y,a),(-x,-y,b),(x,y,b),(x,y,a))

    # Spring-loaded sparring scarecrow. A painted bullseye sits on a salvaged barrel.
    def drum(col,base,top,r,s,n=12,origin=(0,0,0),axis='y'):
        def pt(a,w,t):
            x,y,z=origin
            u,v=cos(a)*w,sin(a)*w
            if axis=='x':
                return x+t,y+v,z+u
            if axis=='z':
                return x+v,y+u,z+t
            return x+u,y+t,z+v
        for i in range(n):
            a,b=i*tau/n,(i+1)*tau/n
            face('Straw',col,pt(a,r,base),pt(a,s,top),pt(b,s,top),pt(b,r,base))
            face('Straw',col,pt(b,s,top),pt(a,s,top),pt(0,0.,top))
    ink,gold,red,wood,cream='322433','e6b267','c52932','8f5434','ffe3a4'
    for spec in [(ink,0,.12,.72,.68),(red,.12,.18,.68,.64),(wood,.18,1.93,.16,.16),
                 (wood,.68,1.69,.48,.51),(ink,.71,.8,.5,.51),(ink,1.58,1.7,.53,.55),
                 (cream,1.75,2.21,.29,.34),(ink,2.1,2.21,.41,.43),(red,2.21,2.53,.37,.12)]:
        drum(*spec)
    drum(wood,-.98,.98,.1,.1,8,(0.,1.39,0.),'x')
    for sign in (-1,1):
        drum(gold,1.22,1.58,.18,.2,8,(sign*.87,0.,0.))
        drum(ink,.26,.36,.066,.05,6,(sign*.12,1.97,0.),'z')
    for i,(col,r) in enumerate([(gold,.58),(red,.53),(cream,.39),(red,.26),(cream,.12)]):
        drum(col,.41+.04*i,.45+.04*i,r,r,16,(0.,1.24,0.),'z')


def install(level,root):
    file=root.parent/'Assets/Binlid.glb'
    with file.open('rb') as src:
        size=struct.unpack_from('<I',src.read(20),12)[0]
        nodes=json.loads(src.read(size))['nodes']
    pivots={n['name']:n['translation'] for n in nodes if n['name'] in bones}
    objects=level['data']['objects']
    token=next(o for o in objects if o['id']==hero)['components']
    token['Metadata']['name']='Sir Binlid'
    token.pop('MeshRenderer',None)
    token['Transform']['rotation']=[0,.70710678,0,.70710678]
    generated=[]
    ids={}
    def add(key,mesh=None,parent=None,pos=(0,0,0),active=True):
        uid=guid('actor/'+key)
        ids[key]=uid
        parts=dict(Metadata=dict(name=key,active=active),
                   Transform=dict(position=pos,rotation=[0,0,0,1],scale=[1,1,1]))
        if mesh:
            parts['MeshRenderer']=dict(mesh=guid('mesh/'+mesh),material=guid('Paint.rmmat'))
        generated.append(dict(id=uid,parent=parent,components=parts))
    for key,parent in bones.items():
        delta=[u-v for u,v in zip(pivots[key],pivots.get(parent,(0,0,0)))]
        add(key,key,ids.get(parent,hero),delta)
    add('Footing','Footing',hero,(0,.03,0))
    for effect in ('Move','Attack','Cast','Blast','Chain','Guard','Hit'):
        add(effect,effect,active=False)
    for i,(x,y) in enumerate([(-66,2.44),(-51,.29),(-17,.04)],1):
        add('Dummy'+str(i),'Straw',pos=(x,y,4 if i==1 else 13 if i==3 else 0))
        for effect in ('Hit','Burn'):
            add(effect+str(i),effect,active=False)
    # The runtime imports sounds referenced by the scene before Lua one-shots.
    takes=root/'ElevenLabs.json'
    manifest=json.loads(takes.read_text()) if takes.exists() else {}
    for path in sorted((root.parent/'Assets/Foley').glob('*.wav.meta')):
        name=path.stem.split('.')[0]
        music=name in ('BellsAtDusk','SiegeDrums')
        loop=music or name in ('Willows','MillRace')
        add('Foley '+name)
        generated[-1]['components']['AudioSource']=dict(
            sound=json.loads(path.read_text())['data']['id'],volume=0. if loop else 1.,pitch=1.,
            loop=loop,playOnStart=False,spatial=False,minDistance=1.,maxDistance=25.,bus='Music' if music else 'Effects')
        if manifest.get(name,{}).get('voice_id'):
            generated[-1]['components']['AudioSource'].update(volume=.59,bus='Voice')
    objects[:]=[o for o in objects if o['id'] not in ids.values()]+generated
    if (root/'hud.py').exists():
        runpy.run_path(str(root/'hud.py'))['install'](level,root)
    if (root/'impact.py').exists():
        runpy.run_path(str(root/'impact.py'))['install'](level,root)
    for module in ('match','shop','beasts','champion_badges','split_forts','tactical','binlid_motion','roster_motion','warden_export','den_install','relic_install','court_install','fieldkit'):
        runpy.run_path(str(root/(module+'.py')))['install'](level,root)


def build(scene,root):
    cells=defaultdict(lambda: ({},[]))
    pivots=champion(scene,cells)
    equipment(cells)
    file=root.parent/'Assets/Binlid.glb'
    sub=pack(file,cells,pivots)
    data=dict(id=guid(file.name),importer='gltf',importerVersion=1,settings={},subAssets=sub)
    save(file.with_suffix('.glb.meta'),dict(format='rm.meta',version=1,data=data))
    update(root)


def update(root):
    path=root.parent/'Scenes/HighStreet.rmscene'
    level=json.loads(path.read_text())
    install(level,root)
    save(path,level)


if __name__=='__main__':
    update(Path(__file__).resolve().parent)
