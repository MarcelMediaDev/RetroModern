# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/woodland.py
#  Description: Map painted swatches onto the two layers of the forest.
# ======================================================================================================================


from pathlib import Path
from collections import defaultdict
from math import floor
import runpy,sys
import bpy
import numpy as np
from mathutils import Vector

root=Path(__file__).resolve().parent
assets=root.parent/'Assets'
tools=runpy.run_path(str(root/'binlid_motion.py'))
save,guid,meta,xyz=[tools[k] for k in ('save','guid','meta','xyz')]
scene=bpy.context.scene
assert bpy.app.background and not bpy.data.filepath
bpy.context.preferences.filepaths.save_version=0
for o in list(scene.objects): bpy.data.objects.remove(o,do_unlink=True)


def legacy():
    # Capture the precise triangulation used by export.py, including pole fans.
    with bpy.data.libraries.load(str(root/'HighStreet.blend')) as (src,dst):
        dst.objects=[k for k in src.objects if k.startswith('groves')]
    for ob in dst.objects: scene.collection.objects.link(ob)
    triangles=[]
    for o in list(scene.objects):
        mesh=o.data
        mesh.calc_loop_triangles()
        pts=np.empty(len(mesh.vertices)*3,'f')
        mesh.vertices.foreach_get('co',pts)
        ids=np.empty(len(mesh.loop_triangles)*3,'i')
        mesh.loop_triangles.foreach_get('vertices',ids)
        triangles.append(pts.reshape(-1,3)[ids.reshape(-1,3)][:,:,[0,2,1]])
        bpy.data.objects.remove(o,do_unlink=True)
    arr=np.concatenate(triangles)
    arr[:,:,2]*=-1
    print('Previous triangles',len(arr))
    np.savez_compressed(root/'OldGroves.npz',tri=arr)


def build(mode):
    plateau=runpy.run_path(str(root/'palette.py'))['plateau']
    batches=defaultdict(lambda:([],[],[]))
    def emit(tile,verts,faces,tint):
        points=[(float(x),float(y),float(z)+plateau(x)) for x,y,z in verts]
        x,y,z=points[0]
        key='Wild_%d_%d'%(floor(x/24),floor(y/24))
        v,f,info=batches[key]
        offset=len(v)
        v.extend(points)
        for face in faces:
            f.append(tuple(i+offset for i in face))
            info.append((tile,tuple(map(float,tint))))
    for src in ('escarpment','canopy'):
        if src=='canopy' and mode=='stone': break
        runpy.run_path(str(root/(src+'.py')))['build'](root,emit)

    mat=bpy.data.materials.new('Underwood')
    im=bpy.data.images.load(str(assets/'Underwood.png'))
    im.pack()
    skin=runpy.run_path(str(root/'warden_skin.py'))
    skin['display'](im,mat)
    cells={}
    for key,(verts,faces,info) in batches.items():
        mesh=bpy.data.meshes.new(key)
        mesh.from_pydata(verts,[],faces)
        mesh.update()
        ob=bpy.data.objects.new(key,mesh)
        scene.collection.objects.link(ob)
        mesh.materials.append(mat)
        uv=mesh.uv_layers.new(name='Paint')
        # Project along the dominant plane. Shift the whole polygon at the
        # edge of a swatch so a fold never smears a leaf across a seam.
        for p,(tile,tint) in zip(mesh.polygons,info):
            axis=max(range(3),key=lambda k:abs(p.normal[k]))
            a,b=((1,2),(0,2),(0,1))[axis]
            span=(2.45,2.6,3.25,2.7,1.85,3.0,1.7,1.6,.9)[tile]
            def interval(dim,phase):
                values=[verts[i][dim] for i in p.vertices]
                lo,hi=min(values),max(values)
                width=max(span,hi-lo)
                origin=(lo/width+phase)%1
                if origin+(hi-lo)/width>1:
                    origin=.5-.5*(hi-lo)/width
                return [origin+(value-lo)/width for value in values]
            for li,s,t in zip(p.loop_indices,interval(a,.31),interval(b,.47)):
                uv.data[li].uv=((tile%3+.05+.9*s)/3,(2-tile//3+.05+.9*t)/3)
        if mode!='game': continue
        mesh.calc_loop_triangles()
        table,idx=cells[key]=({},[])
        for tri in mesh.loop_triangles:
            normal=xyz(tri.normal)
            tile,tint=info[tri.polygon_index]
            for j,vi in zip(tri.loops,tri.vertices):
                x,y,z=verts[vi]
                u,v=uv.data[j].uv
                vert=(x,z,-y)+normal+tint+(u,1-v)
                idx.append(table.setdefault(vert,len(table)))
    skin['view']()
    scene.render.engine='BLENDER_WORKBENCH'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active.region_3d
            v.view_perspective='ORTHO'
            v.view_location=(-21,16,1)
            v.view_distance=24
            v.view_rotation=Vector((.6,.6,-1.2)).to_track_quat('-Z','Y')
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Woodland.blend'))
    if mode=='game':
        print('New triangles',sum(len(ids)//3 for _,ids in cells.values()))
        meta('Underwood.glb','gltf',tools['tools']['pack'](assets/'Underwood.glb',cells))
        meta('Underwood.png','texture')
        save(assets/'Underwood.rmmat',dict(format='rm.material',version=2,data=dict(
            baseColor=[1.,1.,1.],texture=guid('Underwood.png'),doubleSided=True)))
        meta('Underwood.rmmat','material')

mode=sys.argv[-1]
if mode=='legacy': legacy()
else: build(mode)
