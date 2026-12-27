# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/reliquary.py
#  Description: Sculpt and pack the High Street orrery and three-pronged inhibitor.
# ======================================================================================================================

import bpy
from math import sin,cos,pi,tau
from mathutils import Vector, Matrix
from pathlib import Path
import runpy,sys,json
from collections import defaultdict

art=Path(__file__).resolve().parent
out=art/'Reliquary'
out.mkdir(exist_ok=True)
scene=bpy.context.scene
parts={}
centres={'Nexus':-2.3,'Lock':5}
clay=bpy.data.materials.new('Porcelain')
clay.diffuse_color=(.85,.85,.85,1)


def solid(label,tile,rows,edge=0):
    n=len(rows[0])
    verts=sum(rows,[])
    faces=[list(reversed(range(n))),list(range(len(verts)-n,len(verts)))]
    for i in range(0,len(verts)-n,n):
        for j in range(n):
            a,b=i+j,i+(j+1)%n
            faces.append((a,b,b+n,a+n))
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    ob=bpy.data.objects.new(label,mesh)
    scene.collection.objects.link(ob)
    ob.location.x=centres[model]
    ob['group']=group
    ob['model']=model
    ob['tile']=tile
    mesh.materials.append(clay)
    if edge:
        m=ob.modifiers.new('Chamfer','BEVEL')
        m.width=edge
        m.segments=1
    return ob


def drum(label,tile,levels,n=24):
    solid(label,tile,[[(r*cos(i*tau/n),r*sin(i*tau/n),z) for i in range(n)] for z,r in levels])


def point(a,r,u,z):
    return (r*cos(a)-u*sin(a),r*sin(a)+u*cos(a),z)


def thorn(label,tile,a,levels,n=6):
    solid(label,tile,[[point(a,r+w*cos(i*tau/n),d*sin(i*tau/n),z)
                        for i in range(n)] for z,r,w,d in levels])


def segment(label,tile,t,b,r,R,z,h):
    solid(label,tile,[[point(a,d,0,v) for a,d in [(t,r),(t,R),(b,R),(b,r)]]
                     for v in [z,z+h]],.018)


def hoop(label,tile,h,r,w,tilt=0):
    rot=Matrix.Rotation(tilt,3,'X')
    def arc(a):
        return [tuple(rot@Vector(point(a,r+w*cos(t),0,w*sin(t)))+Vector((0,0,h)))
                for t in [i*tau/6 for i in reversed(range(6))]]
    solid(label,tile,[arc(tau*i/48) for i in range(49)])


def section(key,p=(0,0,0)):
    global group
    group=key
    parts[model][key]=p


def sculpt(name):
    global model
    model=name
    parts[name]={}
    big=name=='Nexus'
    R=4.59 if big else 2.04
    section('Dais')
    drum('Basalt',4,[(-.15,R*.96),(.04,R),(.14,R),(.22,R*.96)])
    drum('Brass step',1,[(.11,R*1.001),(.17,R*1.001),(.2,R*.975)])
    drum('Shadow course',0,[(.18,R*.955),(.29,R*.965),(.36,R*.89)])
    count=32 if big else 16
    for i in range(count):
        a=i*tau/count
        segment('Flagstone',3 if i%4 else 5,a+.006,a+tau/count-.006,R*.69,R*.964,.265,.16)
        if i%2==0:
            thorn('Compass',1,a+pi/count,[(.423,R*.815,R*.118,.093),(.47,R*.815,R*.08,.02)],4)
    hoop('Piping',1,.428,R*.693,.045)
    drum('Pedestal',0,[(.3,R*.7),(.55,R*.66),(.66,R*.55),(.76,R*.51)])
    drum('Frieze',5,[(.47,R*.69),(.54,R*.695),(.61,R*.63)])
    drum('Well',6,[(.725,R*.55),(.83,R*.57),(.87,R*.54)])
    hoop('Light channel',8,.87,R*.45,.067)
    drum('Socket',5,[(.85,R*.37),(.94,R*.33),(.99,R*.31)])
    drum('Spring',8,[(.98,R*.27),(1.01,R*.27)])
    n=6 if big else 3
    for j in range(n):
        a=tau*j/n+pi/2
        r=R*.675
        h=(4.55 if j%2==0 else 3.19) if big else 2.13
        w=.61 if big else .375
        section('Clasp'+str(j),point(a,r,0,.48))
        thorn('Foot',4,a,[(.39,r,w*1.35,w*1.48),(.72,r,w*1.33,w*1.45),(.85,r,w,w*1.26)],8)
        thorn('Anklet',5,a,[(.71,r,w*1.39,w*1.51),(.86,r,w*1.2,w*1.31)],8)
        thorn('Arch',0,a,[(.82,r,w,w*1.21),(.55*h,r+.17,w*.9,w*.91),
                         (.76*h,r,w*.71,w*.84),(h,r-w*.87,.025,.024)])
        thorn('Enamel',6,a,[(.87,r+w*.73,.31*w,w*.94),(.58*h,r+w*.89,.36*w,w*.69),
                            (.76*h,r+w*.63,.23*w,w*.51),(h-.11,r-w*.65,.04,.03)])
        thorn('Spine',1,a,[(.79,r+w*1.1,.08,.12),(.58*h,r+w*1.24,.075,.11),
                           (.76*h,r+w*.86,.067,.08),(h+.04,r-w*.87,.024,.025)],4)
        thorn('Finial',1,a,[(.76*h,r,w*.82,w*.95),(.8*h,r-.06,w*.73,w*.9)])
        thorn('Jewel',8,a,[(.8*h,r-.06,w*.54,w*.63),(h+.11,r-w*.87,.012,.018)],5)
        if big:
            for s in (-1,1):
                thorn('Wing',2,a+s*.16,[(.78,r,.36,.28),(1.51,r+.42,.31,.25),
                    (h*.68,r+.54,.04,.03)],4)
    h=4.12 if big else 2.02
    r=1.65 if big else .82
    section('Heart',(0,0,h))
    # Each crystal is made of closed radial wedges, with an irregular second belt.
    n=8 if big else 6
    for i in range(n):
        a=i*tau/n
        section('Shard'+str(i),point(a+pi/n,r*.52,0,h))
        rows=[]
        for z,radius,twist in [(-1.46,.04,0),(-.21,.94,0),(.15,1,.12),(.98,.61,.12),(1.68,.015,0)]:
            rows.append([point(a+t+twist,r*radius*m,0,h+r*z) for t,m in
                         [(0,.01),(.004,1),(tau/n-.004,1),(tau/n,.01)]])
        solid('Cut crystal',8,rows)
    section('Meridian',(0,0,h))
    hoop('Equator',1,h,r*1.075,.078 if big else .046)
    for i in range(n):
        a=i*tau/n
        thorn('Setting',5,a,[(h-r*.34,r,.02,.02),(h,r*1.07,.14,.19),(h+r*.29,r,.02,.02)],4)
    if big:
        section('Orbit',(0,0,h))
        hoop('Armillary',5,h,2.24,.095,.61)
        hoop('Orbit light',8,h,2.35,.036,.61)
        for i in range(8):
            a=tau*i/8
            p=Matrix.Rotation(.61,3,'X')@Vector(point(a,2.27,0,0))
            solid('Star',1,[[(p.x+w*cos(tau*k/4),p.y+w*sin(tau*k/4),h+p.z+z)
                            for k in range(4)] for z,w in [(-.27,.01),(0,.165),(.27,.01)]])
    parts[name].pop('Heart')


def clay_study():
    assert bpy.app.background and not bpy.data.filepath
    for ob in list(scene.objects): bpy.data.objects.remove(ob,do_unlink=True)
    for key in centres: sculpt(key)
    for a in bpy.context.screen.areas:
        if a.type!='VIEW_3D': continue
        s=a.spaces.active
        s.overlay.show_overlays=False
        s.shading.show_cavity=True
        s.shading.cavity_type='BOTH'
        s.shading.studio_light='paint.sl'
        s.region_3d.view_perspective='ORTHO'
        s.region_3d.view_location=(0,0,2.85)
        s.region_3d.view_distance=14
        s.region_3d.view_rotation=Vector((.7,-12,7)).to_track_quat('Z','Y')
    (out/'Pivots.json').write_text(json.dumps(parts,indent=2))
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Clay.blend'))


def pose(key,p,phase,t):
    # Pivot each buttress at its foot. The cut faces move as one until release.
    z=Vector((0,0,1))
    if key.startswith('Clasp'):
        axis=Vector((-p.y,p.x,0)).normalized()
        opening=1-(1-min(1,t*1.8))**3
        return p,Matrix.Rotation(.98*opening,3,axis),1-.78*opening
    radial=Vector((p.x,p.y,0))
    if key.startswith('Shard'):
        i=int(key[-1])
        spin=Matrix.Rotation(.24*sin(phase),3,'Z')
        lift=.11*sin(phase*2)
        if t:
            spin=Matrix.Rotation((4+i*.44)*t,3,(-p.y,p.x,.23))@spin
            lift+=t*(6+i%3-13*t)
            p=p+radial.normalized()*t*(3.2+i%4)
        else:
            p=p-radial+spin@radial
        return p+z*lift,spin,max(0,1-t*(1.33+i%3*.13))**1.3
    angle=phase if key=='Orbit' else -phase
    rot=Matrix.Rotation(angle+7*t,3,'Z')@Matrix.Rotation(t*3,3,'X')
    return p+z*(.11*sin(phase*2)-3*t),rot,max(0,1-2*t)


def motion():
    assert Path(bpy.data.filepath).name=='Skin.blend'
    helpers=runpy.run_path(str(art/'binlid_motion.py'))
    save,guid,xyz,meta=(helpers[k] for k in ('save','guid','xyz','meta'))
    assets=art.parent/'Assets'
    pivots=json.loads((out/'Pivots.json').read_text())
    cells=defaultdict(lambda:({},[]))
    controls={}
    for o in list(scene.objects):
        model,key=o['model'],o['group']
        p=Vector(pivots[model][key])
        if key=='Dais' and o['tile'] in (6,8): key='Light'
        mesh=o.data
        mesh.calc_loop_triangles()
        table,idx=cells['Vault'+model+key]
        for tri in mesh.loop_triangles:
            for j in tri.loops:
                v=mesh.vertices[mesh.loops[j].vertex_index].co
                u,w=mesh.uv_layers.active.data[j].uv
                vert=xyz(v-p)+xyz(mesh.corner_normals[j].vector)+(1,1,1,u,1-w)
                idx.append(table.setdefault(vert,len(table)))
        if key=='Dais': continue
        if (model,key) not in controls:
            ctrl=bpy.data.objects.new(model+' '+key,None)
            scene.collection.objects.link(ctrl)
            ctrl.rotation_mode='QUATERNION'
            controls[model,key]=ctrl
        o.parent=controls[model,key]
        o.location=-p
    meta('Vault.glb','gltf',helpers['tools']['pack'](assets/'Vault.glb',cells))
    for team in ('Azure','Crimson'):
        name='Vault'+team
        save(assets/(name+'.png'),(out/(team+'.png')).read_bytes())
        meta(name+'.png','texture')
        save(assets/(name+'.rmmat'),dict(format='rm.material',version=2,data=dict(
            baseColor=[1.,1.,1.],texture=guid(name+'.png'),doubleSided=True)))
        meta(name+'.rmmat','material')
    basis=Matrix.Rotation(-pi/2,3,'X')
    tracks={}
    scene.render.fps=30
    scene.frame_end=216
    for model,parts in pivots.items():
        keys=[k for k in parts if k!='Dais']
        clip=tracks[model]=dict(names=keys,idle=[],fall=[])
        for frame in range(1,217):
            phase=tau*(frame-1)/75 if frame<=75 else 0
            tick=max(0,min(39,frame-76,196-frame if model=='Lock' else 39))
            row=[]
            for key in keys+['Light']:
                if key=='Light':
                    v,r,size=Vector(),Matrix.Identity(3),int(tick==0)
                else:
                    v,r,size=pose(key,Vector(parts[key]),phase,tick/39)
                    e=(basis@r@basis.transposed()).to_euler('XYZ')
                    row.extend(round(x*1000) for x in xyz(v))
                    row.extend(round(x*18000/pi) for x in e)
                    row.append(round(size*1000))
                ctrl=controls[model,key]
                ctrl.location=v+Vector((centres[model],0,0))
                ctrl.rotation_quaternion=r.to_quaternion()
                ctrl.scale=(size,)*3
                for prop in ('location','rotation_quaternion','scale'):
                    ctrl.keyframe_insert(data_path=prop,frame=frame)
            if frame<=115: clip['idle' if frame<=75 else 'fall'].append(row)
    for f,label in [(1,'Pulse'),(76,'Release'),(115,'Spent'),(157,'Reforge'),(196,'Online')]:
        scene.timeline_markers.new(label,frame=f)
    save(out/'Tracks.json',tracks)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Motion.blend'))

if __name__=='__main__':
    mode=sys.argv[-1]
    if mode=='clay':
        clay_study()
    elif mode in ('grid','skin'):
        helper=runpy.run_path(str(art/'warden_skin.py'))
        if mode=='grid': helper['unwrap']('Clay.blend',out)
        else: helper['bake'](out/'Skin.blend',out)
    elif mode=='motion': motion()
    else: raise ValueError(mode)
