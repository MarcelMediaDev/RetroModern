# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/den_studio.py
#  Description: Build and review the painted lane crews and river wildlife.
# ======================================================================================================================

import bpy
from mathutils import Vector, Euler, Matrix
from math import sin, cos, pi, radians, degrees
from pathlib import Path
import sys, runpy, json
from collections import defaultdict

art=Path(__file__).resolve().parent
out=art/'Den'
assets=art.parent/'Assets'
helpers=runpy.run_path(str(art/'binlid_motion.py'))
save,guid,xyz,meta=(helpers[k] for k in ('save','guid','xyz','meta'))
batch=sys.argv[-1]
module,roles,gap={'Crew':('crew',['Melee','Ranged','Siege','Super'],2.2),
                  'Camps':('camp',['Spring','Cap','Furnace'],4.45),
                  'Bosses':('epic',['Kite','Toll','Crown'],6.6)}[batch]
build=runpy.run_path(str(art/(module+'_sculpt.py')))['build']
assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=2
scene.render.bake.margin=3
scene.render.bake.margin_type='EXTEND'
scene.render.fps=30
scene.frame_end=180
scene.sync_mode='FRAME_DROP'
sheets=[bpy.data.images.load(str(p)) for p in (art/'WardenSkin/Enamels.png',out/'Hide.png')]
cells=defaultdict(lambda:({},[]))
layout={}
zones='steel gold silver stone slate ornate team red gem leather wood cloth skin bone scale shell cap lava'.split()
accents={'Spring':(.13,1,.77),'Cap':(.83,.29,1),'Furnace':(1,.29,.044),
         'Kite':(.92,.14,.082),'Toll':(.17,.47,1),'Crown':(.62,.13,1)}
tiles={'eye':'gem','black':'steel','leaf':'cloth','fur':'leather'}
colors={'black':(.036,.03,.026),'leaf':(.27,.78,.13),'fur':(1.1,.83,.73)}


def paint(role,finish,red,im):
    mat=bpy.data.materials.new(finish)
    mat.use_nodes=True
    tree=mat.node_tree
    tree.nodes.clear()
    def node(k): return tree.nodes.new('ShaderNode'+k)
    link=tree.links.new
    sample=node('TexImage')
    sample.image=sheets[zones.index(tiles.get(finish,finish))//9]
    uv=node('UVMap')
    uv.uv_map='Brush'
    link(uv.outputs[0],sample.inputs[0])
    tint=colors.get(finish,(1,1,1))
    team=accents.get(role,(1,.1,.045) if red else (.03,.79,1))
    if finish=='team':
        if role in accents: tint=tuple(2.15*k for k in team)
        else: tint=(1.8,1.4,1) if red else (.62,2.9,1.5)
    if finish in ('eye','gem'): tint=tuple(.075+1.86*k for k in team)
    if finish=='scale': tint=tuple(.45+1.14*k for k in team)
    mix=node('MixRGB')
    mix.blend_type='MULTIPLY'
    mix.inputs[0].default_value=1
    mix.inputs[2].default_value=(*tint,1)
    link(sample.outputs[0],mix.inputs[1])
    ao=node('AmbientOcclusion')
    ao.samples=8
    ao.inputs['Distance'].default_value=.19 if batch=='Crew' else .33
    shade=node('MixRGB')
    shade.blend_type='MULTIPLY'
    shade.inputs[0].default_value=.63
    link(mix.outputs[0],shade.inputs[1])
    link(ao.outputs[0],shade.inputs[2])
    em=node('Emission')
    link(shade.outputs[0],em.inputs[0])
    if finish=='eye': em.inputs[0].default_value=(*team,1)
    if finish=='eye': tree.links.remove(em.inputs[0].links[0])
    link(em.outputs[0],node('OutputMaterial').inputs[0])
    target=node('TexImage')
    target.image=im
    tree.nodes.active=target
    return mat


def assemble(role):
    before=set(scene.objects)
    pivots={k:Vector(v) for k,v in build(role).items()}
    parts=sorted(set(scene.objects)-before,key=lambda o:o.name)
    verts,faces,tags,owners,brush=[],[],[],[],[]
    bpy.context.view_layer.update()
    for o in parts:
        key=o['joint']
        assert key in pivots,key
        co=[o.matrix_world@v.co for v in o.data.vertices]
        lo=[min(v[i] for v in co) for i in range(3)]
        span=[max(.0001,max(v[i] for v in co)-lo[i]) for i in range(3)]
        for face in o.data.polygons:
            tags.append(o['finish'])
            owners.append(key)
            faces.append([len(verts)+i for i in face.vertices])
            axis=max(range(3),key=lambda i:abs(face.normal[i]))
            a,b=((1,2),(0,2),(0,1))[axis]
            brush.append([((co[i][a]-lo[a])/span[a],(co[i][b]-lo[b])/span[b]) for i in face.vertices])
        verts.extend(co)
        bpy.data.objects.remove(o,do_unlink=True)
    mesh=bpy.data.meshes.new(role)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    ob=bpy.data.objects.new(role,mesh)
    scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    mesh.uv_layers.new(name='Skin')
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.14,island_margin=.002,margin_method='ADD')
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(shape_method='AABB',margin_method='FRACTION',margin=.0023)
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.uv_layers.new(name='Brush')
    mesh.uv_layers.active_index=0
    mesh.uv_layers[0].active_render=True
    mats=[]
    for red in range(2 if batch=='Crew' else 1):
        tag='Den'+role+('Red' if red else '')
        im=bpy.data.images.new(tag,1024,1024,alpha=False)
        finishes=sorted(set(tags))
        mesh.materials.clear()
        for label in finishes: mesh.materials.append(paint(role,label,red,im))
        for p,label,coords in zip(mesh.polygons,tags,brush):
            p.material_index=finishes.index(label)
            swatch=tiles.get(label,label)
            if label=='team':
                if role in accents: swatch='cloth'
                elif red: swatch='red'
            if label in ('eye','gem') and (red or role in accents): swatch='silver'
            i=zones.index(swatch)%9
            for j,(u,v) in zip(p.loop_indices,coords):
                mesh.uv_layers['Brush'].data[j].uv=((i%3+.05+u*.9)/3,(2-i//3+.05+v*.9)/3)
        bpy.ops.object.bake(type='EMIT',use_clear=True)
        im.filepath_raw=str(assets/(tag+'.png'))
        im.file_format='PNG'
        im.save()
        im.pack()
        meta(tag+'.png','texture')
        save(assets/(tag+'.rmmat'),dict(format='rm.material',version=2,data=dict(
            baseColor=[1.,1.,1.],texture=guid(tag+'.png'),doubleSided=True)))
        meta(tag+'.rmmat','material')
        mat=bpy.data.materials.new(tag)
        helpers_display(im,mat)
        mat.use_fake_user=True
        mats.append(mat)
    return ob,pivots,owners,mats[0]


def helpers_display(im,mat):
    mat.use_nodes=True
    tree=mat.node_tree
    tree.nodes.clear()
    tex=tree.nodes.new("ShaderNodeTexImage")
    tex.image=im
    shader=tree.nodes.new("ShaderNodeBsdfPrincipled")
    shader.location=(320,0)
    output=tree.nodes.new("ShaderNodeOutputMaterial")
    output.location=(650,0)
    tree.links.new(tex.outputs[0],shader.inputs[0])
    tree.links.new(shader.outputs[0],output.inputs[0])
    tree.nodes.active=tex




def worker(role,joint,clip,t):
    x=y=z=a=b=c=0
    side=1 if joint.endswith('L') else -1
    if joint=='Weapon' and role!='Siege': joint='ArmR'
    step=sin(t*2*pi)
    if clip=='idle':
        if joint in ('Head','Body','ArmR','ArmL'): z=.012*step
        if joint=='Head': c=6*step
        if joint.startswith('Arm'): a=2*step
    elif clip=='walk':
        if joint.startswith('Wheel'): a=360*t
        elif joint.startswith('Leg'):
            a=side*31*step
            z=max(0,side*cos(2*pi*t))*.09
        else:
            z=(.015 if role=='Siege' else .045)*step**2
            if joint.startswith('Arm'): a=-side*13*step
            if joint=='Body': c=-5*step
            if joint=='Head': b=3*step
    elif clip=='attack':
        wind=sin(pi*min(1,t/.44))**2
        hit=(t/.45)**5 if t<.45 else ((1-t)/.55)**2
        if role=='Siege':
            if joint=='Weapon': y=.24*hit; a=-14*wind-8*hit
            if joint=='Head': a=-17*hit
            if joint=='Body': a=-7*hit
        elif joint=='ArmR':
            if role=='Ranged': a=-6*wind-19*hit; y=.087*hit
            else:
                a=-49*wind+(35 if role=='Super' else 63)*hit
                c=-14*wind+10*hit
        elif joint=='ArmL': a=-23*wind+14*hit; c=12*hit
        elif joint=='Body': a=-4*wind+6*hit; c=9*(hit-wind)
        elif joint=='Head': a=6*hit; y=.048*(wind-hit)
    elif clip=='death':
        if joint.startswith('Arm'): b=side*56*t; a=-44*t
        if joint=='Head': a=24*t; c=side*28*t
        if joint.startswith('Leg'): a=side*19*t
        if joint=='Weapon': a=36*t
    return x,y,z,a,b,c


pose=worker if batch=='Crew' else runpy.run_path(str(art/'den_actions.py'))['pose']
basis=Matrix.Rotation(-pi/2,3,'X')
clips=[('idle',1,60),('walk',61,91),('attack',92,132),('death',133,166)]
for label,start,end in clips: scene.timeline_markers.new(label,frame=start)


def finish(role,index):
    ob,pivots,owners,mat=assemble(role)
    mesh=ob.data
    mesh.calc_loop_triangles()
    names=sorted(pivots)
    rig={}
    data=layout[role]=dict(names=names,pivots={},clips={})
    offset=Vector(((index-(len(roles)-1)*.5)*gap,0,0))
    for name in names:
        pivot=pivots[name]
        points={}
        faces=[]
        table,indices=cells['Den'+role+name]
        for tri in mesh.loop_triangles:
            if owners[tri.polygon_index]!=name: continue
            face=[]
            for j in tri.loops:
                v=mesh.loops[j].vertex_index
                p=mesh.vertices[v].co-pivot
                uv=mesh.uv_layers[0].data[j].uv
                packed=xyz(p)+xyz(tri.normal)+(1,1,1,uv.x,1-uv.y)
                indices.append(table.setdefault(packed,len(table)))
                face.append(points.setdefault((tuple(p),tuple(uv)),len(points)))
            faces.append(face)
        assert faces,(role,name)
        part=bpy.data.meshes.new(role+' '+name)
        part.from_pydata([v for v,uv in points],[],faces)
        part.update()
        tex=part.uv_layers.new(name='Skin')
        coords=[uv for v,uv in points]
        for loop in part.loops: tex.data[loop.index].uv=coords[loop.vertex_index]
        part.materials.append(mat)
        obj=bpy.data.objects.new(part.name,part)
        scene.collection.objects.link(obj)
        rig[name]=obj
        obj.hide_render=True
        origin=pivot-pivots['Head'] if name=='Jaw' else pivot
        data['pivots'][name]=xyz(origin)
    bpy.data.objects.remove(ob,do_unlink=True)
    if 'Jaw' in rig: rig['Jaw'].parent=rig['Head']
    for label,start,end in clips:
        if label=='walk' and batch!='Crew': label='idle'
        rows=[]
        for f in range(start,end+1):
            t=(f-start)/(end-start)
            row=[]
            for k,obj in rig.items():
                vals=pose(role,k,label,t)
                delta=Vector(vals[:3])
                rot=Euler(tuple(map(radians,vals[3:])),'XYZ')
                obj.location=pivots[k]+delta+(offset if k!='Jaw' else -pivots['Head'])
                obj.rotation_euler=rot
                obj.keyframe_insert('location',frame=f)
                obj.keyframe_insert('rotation_euler',frame=f)
                r=(basis@rot.to_matrix()@basis.transposed()).to_euler('XYZ')
                angles=[degrees(a) for a in r]
                if k.startswith('Wheel') and label=='walk': angles=[360*t,0,0]
                row.extend(round(a*1000) for a in xyz(delta))
                row.extend(round(a*100) for a in angles)
            rows.append(row)
        data['clips'].setdefault(label,rows)
    print(role,len(mesh.polygons),len(rig),flush=True)


for i,role in enumerate(roles): finish(role,i)
for o in scene.objects: o.hide_render=False
scene.frame_set(1)
scene.render.engine='BLENDER_WORKBENCH'
for area in bpy.context.screen.areas:
    if area.type!='VIEW_3D': continue
    sp=area.spaces.active
    sp.overlay.show_overlays=False
    sh=sp.shading
    sh.type='SOLID'
    sh.color_type='TEXTURE'
    sh.show_cavity=True
    sh.cavity_type='BOTH'
    sh.studio_light='paint.sl'
    sh.show_specular_highlight=False
    v=sp.region_3d
    v.view_perspective='ORTHO'
    v.view_rotation=Vector((1,-12,3)).to_track_quat('Z','Y')
    v.view_distance=gap*len(roles)*1.03
    v.view_location=(0,0,gap*.36)
file=assets/('Den'+batch+'.glb')
meta(file.name,'gltf',helpers['tools']['pack'](file,cells))
save(out/(batch+'.json'),json.dumps(layout,separators=(',',':')).encode())
bpy.ops.wm.save_as_mainfile(filepath=str(out/(batch+'.blend')))

