# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/split_forts.py
#  Description: Separate council defences from the spatial batches produced by Art/export.py.
# ======================================================================================================================

from pathlib import Path
import json
import runpy
import struct
import numpy as np

tools=runpy.run_path(str(Path(__file__).with_name("packed.py")))
save,guid=tools["save"],tools["guid"]


def split(blob,positions):
    # The arena packer emits one primitive per named mesh, tight 32-bit
    # attributes and triangle lists. Never rewrite an unfamiliar layout.
    n=struct.unpack_from("<I",blob,12)[0]
    doc=json.loads(blob[20:20+n])
    start=28+n
    if any(m["name"].startswith("Fort") for m in doc["meshes"]):
        assert {m["name"] for m in doc["meshes"] if m["name"].startswith("Fort")}==set(positions)
        return None
    binary=bytearray()
    output=json.loads(json.dumps(doc))
    output.update(accessors=[],bufferViews=[],nodes=[],meshes=[],scenes=[dict(nodes=[])])
    buckets={k:[] for k in positions}

    def read(index,dim=3):
        a=doc["accessors"][index]
        v=doc["bufferViews"][a["bufferView"]]
        assert not a.get("byteOffset") and not v.get("byteStride") and v["byteLength"]==a["count"]*dim*4
        assert a["componentType"]==(5125 if dim==1 else 5126)
        return np.frombuffer(blob,dtype="<u4" if dim==1 else "<f4",offset=start+v["byteOffset"],
                             count=a["count"]*dim).reshape(-1,dim)

    def write(array,position=False):
        i=len(output["accessors"])
        output["bufferViews"].append(dict(buffer=0,byteOffset=len(binary),byteLength=array.nbytes))
        binary.extend(array.tobytes())
        name="SCALAR" if array.ndim==1 else "VEC"+str(array.shape[1])
        data=dict(bufferView=i,count=len(array),type=name,componentType=5125 if name=="SCALAR" else 5126)
        if position:
            data.update(min=array.min(axis=0).tolist(),max=array.max(axis=0).tolist())
        output["accessors"].append(data)
        return i

    def emit(key,vertices,indices):
        assert len(indices) and len(indices)%3==0 and indices.max()<len(vertices)
        i=len(output["meshes"])
        attrs=dict(POSITION=write(vertices[:,:3],True),NORMAL=write(vertices[:,3:6]),
                   COLOR_0=write(vertices[:,6:9]),TEXCOORD_0=write(vertices[:,9:]))
        output["meshes"].append(dict(name=key,primitives=[dict(attributes=attrs,indices=write(indices))]))
        output["nodes"].append(dict(name=key,mesh=i))
        output["scenes"][0]["nodes"].append(i)

    for m in doc["meshes"]:
        key=m["name"]
        p,=m["primitives"]
        a=p["attributes"]
        v=np.column_stack([read(a[k],d) for k,d in (("POSITION",3),("NORMAL",3),("COLOR_0",3),("TEXCOORD_0",2))])
        ids=read(p["indices"],1).reshape(-1,3)
        if key.startswith("Block_"):
            # Only Paint batches contain statues. Their clearances are
            # guaranteed by paint.py, districts.py and councils.py.
            _,bx,by=key.split("_")
            keep=np.ones(len(ids),dtype=bool)
            for fort,(x,z,r) in positions.items():
                if abs(x-int(bx)*24-12)>12+r or abs(z+int(by)*24+12)>12+r: continue
                inside=(v[:,0]-x)**2+(v[:,2]-z)**2<=r*r
                take=inside[ids].all(axis=1)
                if take.any():
                    assert keep[take].all()
                    keep[take]=False
                    selected=v[ids[take].ravel()]
                    selected[:,0]-=x
                    selected[:,2]-=z
                    buckets[fort].append(selected)
            if not keep.all():
                used,new=np.unique(ids[keep].ravel(),return_inverse=True)
                v,ids=v[used],new.astype("<u4")
        emit(key,v,ids.ravel())

    counts=[]
    for key,groups in buckets.items():
        vertices,indices=np.unique(np.concatenate(groups),axis=0,return_inverse=True)
        emit(key,vertices,indices.ravel().astype("<u4"))
        counts.append(indices.size//3)
    print("Extracted defence triangles",counts)
    assert counts[:15]==counts[15:]
    assert len(set(counts[:11]))==len(set(counts[11:14]))==1
    output["buffers"]=[dict(byteLength=len(binary))]
    raw=json.dumps(output,separators=(",",":")).encode()
    raw+=b" "*(-len(raw)%4)
    return struct.pack("<4sIII4s",b"glTF",2,28+len(raw)+len(binary),len(raw),b"JSON")+raw+struct.pack("<I4s",len(binary),b"BIN\0")+binary


def install(level,root):
    plan=runpy.run_path(str(root/"towers.py"))
    home=plan["HOME"]+plan["INHIBITORS"][:3]+[(-plan["CORE"],0)]
    positions={}
    for sign in (1,-1):
        for x,y in home:
            positions["Fort"+str(len(positions)+1)]=(sign*x,-sign*y,4.7 if x==-plan["CORE"] else 2.21)
    file=root.parent/"Assets/Arena.glb"
    meta=file.with_suffix(".glb.meta")
    sidecar=json.loads(meta.read_bytes())
    result=split(file.read_bytes(),positions)
    existing={o["id"] for o in level["data"]["objects"]}
    for key,(x,z,_) in positions.items():
        uid=guid("match/"+key)
        sub=sidecar["data"]["subAssets"]
        mesh=sub.setdefault("mesh/"+key,guid("mesh/"+key))
        if uid in existing: continue
        parts=dict(Metadata=dict(name=key,active=True),
                   Transform=dict(position=[x,0,z],rotation=[0,0,0,1],scale=[1,1,1]),
                   MeshRenderer=dict(mesh=mesh,material=guid("Paint.rmmat")))
        level["data"]["objects"].append(dict(id=uid,parent=None,components=parts))
    if result is not None: save(file,result)
    save(meta,sidecar)
