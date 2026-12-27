# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/sett_collapse.py
#  Description: Sculpt the torn earth, displaced stones and slowed dash study for Brockley's Sett Collapse.
# ======================================================================================================================

from math import sin, cos, pi, sqrt
from pathlib import Path
from collections import defaultdict


def geometry(cells):
    def face(key, points, colours):
        vertices,indices=cells[key]
        for i in range(1,len(points)-1):
            for j in (0,i,i+1):
                tint=tuple((v/255)**2.2 for v in bytes.fromhex(colours[j%len(colours)]))
                vertex=(*points[j],0,1,0,*tint,.5,.5)
                indices.append(vertices.setdefault(vertex,len(vertices)))

    def shale(key,x,z,w,d,h,lean,seed):
        # Split cap over an ochre seam and a darker freshly exposed face.
        rings=[]
        for y,scale in [(-.15,.76),(.29,1),(.72,.85),(.88,.76)]:
            ring=[]
            for j in range(6):
                a=j*pi/3+seed
                r=scale*(1+.15*sin(19*a+seed))
                ring.append((x+w*(r*cos(a)+lean*y),h*y*(1+.17*sin(5*a+seed)),z+d*r*sin(a)))
            rings.append(ring)
        for j in range(6):
            k=(j+1)%6
            for level,(low,high) in enumerate(zip(rings,rings[1:])):
                dark,light=[('291c16','57311c'),('49291c','87502b'),('83502d','b17b42')][level]
                face(key,[low[j],low[k],high[k],high[j]],[dark,dark,light,light if j%2 else dark])
            face(key,[rings[-1][j],rings[-1][k],(x+w*lean,h,z)],
                 ['ac8049','cc9855' if j%2 else '89592e','926435'])
        face(key,rings[0],['30231b'])

    for n,key in enumerate(('SettRift','SettBank')):
        for j in range(5):
            z=.25*j-.5
            x=.077*sin(4*j+n*3)
            l=.22+.09*cos(3*j+n)
            if j:
                face(key,[prev[0],prev[1],(x+l,.028,z),(x-l,.028,z)],['392216','251b14','402818'])
            prev=[(x-l,.028,z),(x+l,.028,z)]
            side=(-1)**(j+n)
            shale(key,x+l*side,z,.21,.19,.29+.2*sin(j*4+n),side*.7,j+.4*n)
            shale(key,x-l*side,z+.06,.18,.14,.19+.08*cos(j*7+n),-side*.6,j*.72)
            if j%2:
                face(key,[(x,.05,z-.12),(x+side*.75,.025,z-.33),(x,.05,z+.09)],['362118','694322','21150e'])
    shale('SettFlint',0,0,.54,.38,.74,.29,1.3)
    shale('SettFlint',-.39,.21,.17,.21,.34,-.35,.86)
    # Each lip rises outwards, leaving the landing itself clear.
    shale('SettLip',0,0,.43,.49,1.08,.79,1.41)
    shale('SettLip',.27,.39,.35,.31,.62,.93,.23)
    shale('SettLip',-.1,-.38,.29,.26,.47,.52,.87)
    for j in range(5):
        a=2.4*j
        shale('SettLip',.76*cos(a),.85*sin(a),.13,.12,.18,.41,j)
    # Low soft dust with a broken silhouette, separate from W's breath.
    vertices,indices=cells['SettPlume']
    for x,y,r in [(-.42,.01,.45),(-.12,.17,.59),(.24,.06,.49),(.53,.01,.24)]:
        for j in (0,1,2,0,2,3):
            a,b=[(-1,-1),(1,-1),(1,1),(-1,1)][j]
            v=(x+r*a,y+r*b,0,0,0,1,.33,.155,.039,(a+1)/2,(b+1)/2)
            indices.append(vertices.setdefault(v,len(vertices)))


def slide(scene,rig):
    """Apply the same shoulder lead to the study and the baked runtime clip."""
    import bpy
    from mathutils import Quaternion,Vector
    def ease(t):
        t=max(0,min(1,t))
        return t*t*(3-2*t)
    bones=[rig.pose.bones[k] for k in ('Root','Torso','Head','UpperR','UpperL')]
    axes=[b.bone.matrix_local.to_quaternion() for b in bones]
    samples=[]
    for frame in range(1,35):
        scene.frame_set(frame)
        samples.append([(b.rotation_quaternion.copy(),b.location.copy()) for b in bones])
    for j,row in enumerate(samples):
        # Lead with the shoulder. Eyes find the target before the feet square up.
        turn=ease(j/6)-ease((j-17)/8)
        settle=ease((j-23)/4)-ease((j-27)/6)
        lean=ease(j/9)-ease((j-16)/9)
        look=ease(j/5)-ease((j-14)/10)
        for i,(yaw,bank) in enumerate(((70*turn-10*settle,-13*lean),
                                      (-12*turn+5*settle,-7*lean),(-31*look,13*lean),
                                      (14*turn,-18*lean),(-18*turn,12*lean))):
            pose,axis=bones[i],axes[i]
            q=Quaternion((0,0,1),yaw*pi/180) @ Quaternion((0,1,0),bank*pi/180)
            q=axis.inverted() @ q @ axis @ row[i][0]
            q.make_compatible(row[i][0])
            pose.rotation_quaternion=q
            pose.keyframe_insert(data_path='rotation_quaternion',frame=1+j)
    # Banking the torso also rolls the outside foot. Measure the skinned
    # silhouette before adding the travel parent, keeping the lowest toe planted.
    root=rig
    while root.parent:
        root=root.parent
    body=[o for o in root.children_recursive if o.type=='MESH']
    graph=bpy.context.evaluated_depsgraph_get()
    lifts=[]
    for frame in range(1,35):
        scene.frame_set(frame)
        floor=min((o.matrix_world @ v.co).z for part in body
                  for o in [part.evaluated_get(graph)] for v in o.data.vertices)
        lifts.append(max(0,.006-floor))
    for j,lift in enumerate(lifts):
        bones[0].location=samples[j][0][1]+axes[0].inverted() @ Vector((0,0,lift))
        bones[0].keyframe_insert(data_path='location',frame=1+j)


def preview():
    import bpy
    from mathutils import Vector
    scene=bpy.context.scene
    scene.frame_start,scene.frame_end=1,57
    scene.render.fps=22
    scene.frame_set(1)
    rig=next(o for o in scene.objects if o.type=='ARMATURE')
    root=rig
    while root.parent:
        root=root.parent
    action=next(a for a in bpy.data.actions if a.name.startswith('Brockley | 08 '))
    rig.animation_data.action=action
    rig.animation_data.action_slot=action.slots[0]
    slide(scene,rig)
    layer=bpy.data.collections.new('Sett Collapse | displaced earth')
    scene.collection.children.link(layer)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.overlay.show_overlays=False
            space.shading.type='SOLID'
            space.shading.color_type='TEXTURE'
            space.shading.light='FLAT'
            view=space.region_3d
            view.view_perspective='ORTHO'
            view.view_location=Vector((0,-4,.85))
            view.view_rotation=Vector((5,3,-4)).to_track_quat('-Z','Y')
            view.view_distance=9.1
    cells=defaultdict(lambda: ({},[]))
    geometry(cells)
    meshes={}
    palette={}
    for name,(verts,idx) in cells.items():
        if name=='SettPlume':
            continue
        pts=list(verts)
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata([(x,-z,y) for x,y,z,*_ in pts],[],[idx[j:j+3] for j in range(0,len(idx),3)])
        tones={}
        for p in mesh.polygons:
            rgb=tuple(round(sum(pts[v][k] for v in p.vertices)/3,2) for k in range(6,9))
            if rgb not in palette:
                m=bpy.data.materials.new(name)
                m.diffuse_color=(*rgb,1)
                palette[rgb]=m
            if rgb not in tones:
                tones[rgb]=len(mesh.materials)
                mesh.materials.append(palette[rgb])
            p.material_index=tones[rgb]
        meshes[name]=mesh

    def stage():
        # A preview parent carries the dash without modifying the source action.
        pivot=bpy.data.objects.new('Seven metre travel',None)
        layer.objects.link(pivot)
        root.parent=pivot
        for j in range(57):
            t=min(1,j/25)
            pivot.location=(0,-7*(1-(1-t)**2),0)
            pivot.keyframe_insert(data_path='location',frame=1+j)
        for kind,count in [('track',7),('lip',7),('flint',15)]:
            for i in range(count):
                key=('SettBank' if i%2 else 'SettRift') if kind=='track' else 'SettLip' if kind=='lip' else 'SettFlint'
                o=bpy.data.objects.new(key,meshes[key])
                layer.objects.link(o)
                a=i*.898+.16*sin(5*i)
                at=25 if kind=='lip' or i>=7 else 25*(1-sqrt(1-i/7))
                for j in range(57):
                    t=max(0,min(1,(j-at)/(19 if kind=='flint' else 28)))
                    s=min(1,t*10)*(1-t**3)
                    if kind=='track':
                        o.location=(0,-i-.5,0)
                        o.scale=(s,1.03,s)
                    elif kind=='lip':
                        r=1+1.5*(1-(1-t)**3)
                        o.location=(r*cos(a),-7-r*sin(a),0)
                        o.rotation_euler.z=-a
                        o.scale=(s,s,s*(1+.36*cos(i*4)))
                    else:
                        x,z=(0,i+.5) if i<7 else (1.3*cos(a),7+1.3*sin(a))
                        o.location=(x+1.6*t*cos(a),-z-1.6*t*sin(a),4*t*(1-t)*(1.58+.65*cos(i)))
                        o.rotation_euler=(i+7*t,4*t,i)
                        o.scale=(s*(.29+.13*sin(i)),)*3
                    o.hide_viewport=s<.001
                    for prop in ('location','rotation_euler','scale','hide_viewport'):
                        o.keyframe_insert(data_path=prop,frame=1+j)
                scene.frame_set(30)
                yield .16
        bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('SettCollapse.blend')),copy=True)
        if not bpy.app.background and not bpy.context.screen.is_animation_playing:
            bpy.ops.screen.animation_play()
    steps=stage()
    if bpy.app.background:
        list(steps)
    else:
        bpy.app.timers.register(lambda:next(steps,None),first_interval=.5)


if __name__=='__main__':
    preview()
