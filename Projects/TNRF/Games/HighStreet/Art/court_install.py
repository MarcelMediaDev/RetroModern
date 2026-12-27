# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/court_install.py
#  Description: Remove the legacy groves and courts from shared arena batches.
# ======================================================================================================================

from pathlib import Path
import json,runpy,struct
import numpy as np


def separate(root):
    assets=root.parent/'Assets'
    tools=runpy.run_path(str(root/'binlid_motion.py'))
    old=np.array(json.loads((root/'Court/Legacy.json').read_text()),dtype='<f4')
    grove=np.load(root/'OldGroves.npz')['tri']
    old=np.concatenate((old,grove))
    empty=[]
    def signature(tri):
        return b''.join(sorted(v.tobytes() for v in tri))
    known={signature(t) for t in old}
    blob=(assets/'Arena.glb').read_bytes()
    length=struct.unpack_from('<I',blob,12)[0]
    doc=json.loads(blob[20:20+length])
    def read(index,n=3):
        a=doc['accessors'][index]
        view=doc['bufferViews'][a['bufferView']]
        return np.frombuffer(blob,offset=28+length+view['byteOffset'],count=a['count']*n,
                             dtype='<u4' if n==1 else '<f4').reshape(-1,n)
    cells={}
    removed=0
    for mesh in doc['meshes']:
        key=mesh['name']
        if not key.startswith('Block_'): continue
        p,=mesh['primitives']
        a=p['attributes']
        pos=read(a['POSITION'])
        idx=read(p['indices'],1).reshape(-1,3)
        keep=np.array([signature(t) not in known for t in pos[idx]])
        if keep.all(): continue
        removed+=int((~keep).sum())
        if not keep.any():
            empty.append(key)
            continue
        verts=np.column_stack([pos,read(a['NORMAL']),read(a['COLOR_0']),read(a['TEXCOORD_0'],2)])
        lut={}
        ids=[lut.setdefault(tuple(verts[i].tolist()),len(lut)) for i in idx[keep].ravel()]
        cells['Court'+key]=(lut,ids)
    print('Retired',removed,'of',len(old),'triangles in',len(cells),'blocks')
    assert removed==len(old)
    tools['meta']('CourtEdge.glb','gltf',tools['tools']['pack'](assets/'CourtEdge.glb',cells))
    return cells,empty


def install(level,root):
    helpers=runpy.run_path(str(root/'packed.py'))
    guid=helpers['guid']
    objects=level['data']['objects']
    lookup={o['id']:o for o in objects}
    cells,empty=separate(root)
    for key in empty:
        parts=lookup[guid(key)]['components']
        parts['Metadata']['active']=False
        parts['MeshRenderer']['mesh']=guid('mesh/'+key)
    for key in cells:
        base=key.removeprefix('Court')
        obj=lookup[guid(base)]['components']['MeshRenderer']
        assert obj['mesh'] in (guid('mesh/'+base),guid('mesh/'+key))
        obj['mesh']=guid('mesh/'+key)
    nodes={}
    refs=json.loads((root.parent/'Assets/Underwood.glb.meta').read_text())['data']['subAssets']
    for name,mesh in refs.items():
        key=name.removeprefix('mesh/')
        assert key.startswith('Wild_')
        uid=guid(key)
        parts=dict(Metadata=dict(name=key,active=True),
            Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
            MeshRenderer=dict(mesh=mesh,material=guid('Underwood.rmmat')))
        nodes[uid]=dict(id=uid,parent=None,components=parts)
    for team in ('Azure','Crimson'):
        for part in ('Return','North','South'):
            key='Court'+team+part
            uid=guid(key)
            parts=dict(Metadata=dict(name=key,active=True),
                Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
                MeshRenderer=dict(mesh=guid('mesh/'+key),material=guid('Court.rmmat')))
            nodes[uid]=dict(id=uid,parent=None,components=parts)
    objects[:]=[o for o in objects if o['id'] not in nodes]+list(nodes.values())


if __name__=='__main__':
    art=Path(__file__).resolve().parent
    path=art.parent/'Scenes/HighStreet.rmscene'
    scene=json.loads(path.read_text())
    install(scene,art)
    runpy.run_path(str(art/'packed.py'))['save'](path,scene)
