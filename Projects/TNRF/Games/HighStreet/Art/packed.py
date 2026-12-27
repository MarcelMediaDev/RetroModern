# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/packed.py
#  Description: Pack vertex-painted arena and champion geometry with stable mesh identifiers.
# ======================================================================================================================

import json
import struct
import uuid
import os

def save(file,data):
    tmp=file.with_suffix(file.suffix+f'.{os.getpid()}.tmp')
    tmp.write_bytes(data if isinstance(data,bytes) else (json.dumps(data,indent=2)+'\n').encode())
    tmp.replace(file)
def guid(key):
    return uuid.uuid5(uuid.NAMESPACE_URL,'tnrf/high-street/'+key).hex

def pack(file,cells,pivots=None):
    doc=dict(asset=dict(version='2.0'),nodes=[],meshes=[],scenes=[dict(nodes=[])],scene=0,accessors=[],bufferViews=[])
    blob=bytearray()
    def attr(raw,count,kind,**kwargs):
        i=len(doc['accessors'])
        doc['bufferViews'].append(dict(buffer=0,byteOffset=len(blob),byteLength=len(raw)))
        doc['accessors'].append(dict(bufferView=i,count=count,type=kind,componentType=5125 if kind=='SCALAR' else 5126,**kwargs))
        blob.extend(raw)
        return i
    sub={}
    for key,(verts,idx) in sorted(cells.items()):
        pos=list(zip(*verts))[:3]
        def vectors(offset,**kw):
            return attr(b''.join(struct.pack('<3f',*v[offset:offset+3]) for v in verts),len(verts),'VEC3',**kw)
        attrs=dict(POSITION=vectors(0,min=list(map(min,pos)),max=list(map(max,pos))),NORMAL=vectors(3),COLOR_0=vectors(6))
        attrs['TEXCOORD_0']=attr(b''.join(struct.pack('<2f',*v[9:11]) for v in verts),len(verts),'VEC2')
        indices=attr(struct.pack('<%dI'%len(idx),*idx),len(idx),'SCALAR')
        i=len(doc['nodes'])
        doc['nodes'].append(dict(name=key,mesh=i))
        if pivots and key in pivots:
            doc['nodes'][-1]['translation']=pivots[key]
        doc['scenes'][0]['nodes'].append(i)
        doc['meshes'].append(dict(name=key,primitives=[dict(attributes=attrs,indices=indices)]))
        sub['mesh/'+key]=guid('mesh/'+key)
    doc['buffers']=[dict(byteLength=len(blob))]
    raw=json.dumps(doc,separators=(',',':')).encode()
    raw+=b' '*(-len(raw)%4)
    save(file,struct.pack('<4sIII4s',b'glTF',2,28+len(raw)+len(blob),len(raw),b'JSON')+raw+struct.pack('<I4s',len(blob),b'BIN\0')+blob)
    return sub
