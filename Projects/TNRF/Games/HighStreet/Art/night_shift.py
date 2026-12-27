# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/night_shift.py
#  Description: Fractured basalt, molten seams and suspended rubble for Brockley's targeted eruption.
# ======================================================================================================================

from collections import defaultdict
from math import sin,cos,pi
from pathlib import Path
from random import Random


def geometry(cells):
    def poly(key,points,*tones,uv=None):
        verts,indices=cells[key]
        for k in range(1,len(points)-1):
            for j in (0,k,k+1):
                rgb=tuple((v/255)**2.2 for v in bytes.fromhex(tones[j%len(tones)]))
                vertex=(*points[j],0,1,0,*rgb,*(uv[j] if uv else (.5,.5)))
                indices.append(verts.setdefault(vertex,len(verts)))

    def basalt(key,x,z,h,w,d,lean,seed,hot=True):
        rand=Random(seed)
        outline=[]
        for i in range(7):
            a=(i+rand.uniform(-.22,.22))*2*pi/7
            outline.append((cos(a)*rand.uniform(.79,1.1),sin(a)*rand.uniform(.76,1.1)))
        rings=[]
        for y,scale in [(-.11,.87),(.17,1),(.52,.83),(.558,.81),(.91,.59),(1,.48)]:
            row=[]
            for i,(u,v) in enumerate(outline):
                cut=(.16*u-.12*v)*y+.049*sin(i*5+seed)*min(1,y*4)
                row.append((x+w*(u*scale+lean*y),h*(y+cut),z+d*(v*scale+.18*y)))
            rings.append(row)
        for i in range(7):
            k=(i+1)%7
            for n,(a,b) in enumerate(zip(rings,rings[1:])):
                shade=['392723','251f21','43302b','342a2a','533f32'][n]
                light=['8b4522','6d4831','945332','79583c','b28a58'][n]
                if hot and n==2 and i not in (2,5):
                    shade,light='d33809','ffae2d'
                elif n==0 and hot and i%2:
                    shade,light='fd7415','a4310c'
                elif (i+seed)%3==1:
                    light,shade=shade,'241e1e'
                poly(key,[a[i],a[k],b[k],b[i]],shade,shade,light,light)
            poly(key,[rings[-1][i],rings[-1][k],(x+w*lean,h*1.04,z)],
                 '946943','bc9059' if i%3 else '70503a','654530')
        poly(key,rings[0],'2e211e')

    for i,key in enumerate(('FaultCrown','FaultSpur')):
        basalt(key,0,0,1,.58,.51,.82+i*.38,7+i)
        basalt(key,-.28,.42,.61,.42,.3,.32,11+i)
        basalt(key,.38,-.26,.47,.24,.4,1.45,23+i)
        for j in range(6):
            a=j*2.4
            basalt(key,.72*cos(a),.65*sin(a),.14+.065*cos(j*9),.22,.16,.2,41+j,False)
    basalt('FaultClast',0,0,.9,.76,.59,.2,52,False)
    # Branches terminate at unequal lengths. The ember thread is inset
    # in a wider burnt edge so the cut stays legible on pale cobbles.
    def vein(path,width):
        for j,((x,z),(xx,zz)) in enumerate(zip(path,path[1:])):
            size=width*(1-j/len(path))
            for ratio,y,base,tip in [(1,.022,'291716','41251b'),(.34,.039,'ffad29','e7450b')]:
                w=size*ratio
                end=w*(.05 if j+2==len(path) else .81)
                poly('FaultVein',[(x-w,y,z),(x+w,y,z),(xx+end,y,zz),(xx-end,y,zz)],
                     base,base,tip,tip)
    vein([(0,0),(.17,.16),(-.19,.33),(.13,.43),(.04,.63),(.35,.72),(.13,.86),(.21,1)],.19)
    vein([(-.19,.33),(-.57,.44),(-.51,.57),(-.89,.69)],.103)
    vein([(.35,.72),(.7,.73),(.86,.86)],.074)
    # Small tumbling hot flecks in clusters with long, dim tails.
    for i in range(9):
        a=2.4*i
        x,z=.55*cos(a),.55*sin(a)
        y=.79*sin(5*i)
        w=.024+.012*cos(i*7)
        poly('FaultCinder',[(x-w,y,z),(x,y+.08,z),(x+w,y,z),(.8*x,y-.28-.1*cos(i),.8*z)],
             'ff690c','fff5af','ff9a18','a4300a')
    for name,colour in [('FaultSmoke','915425'),('FaultHeat','ff650c')]:
        for x,y,r in [(-.34,.04,.41),(.05,.1,.55),(.39,-.02,.37)]:
            poly(name,[(x+a*r,y+b*r,0) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],
                 colour,uv=[(0,0),(1,0),(1,1),(0,1)])


def preview():
    import bpy
    from mathutils import Vector
    scene=bpy.context.scene
    scene.frame_start,scene.frame_end=1,182
    scene.render.fps=46
    rig=next(o for o in scene.objects if o.type=='ARMATURE')
    action=next(a for a in bpy.data.actions if a.name.startswith('Brockley | 10 '))
    rig.animation_data.action=action
    rig.animation_data.action_slot=action.slots[0]
    scene.frame_set(1)
    layer=bpy.data.collections.new('Night Shift | fault and ejecta')
    scene.collection.children.link(layer)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.overlay.show_overlays=False
            space.shading.type='SOLID'
            space.shading.light='FLAT'
            space.shading.color_type='TEXTURE'
            view=space.region_3d
            view.view_perspective='ORTHO'
            view.view_location=Vector((0,-4.25,.95))
            view.view_rotation=Vector((5,3,-5.5)).to_track_quat('-Z','Y')
            view.view_distance=11.7
    cells=defaultdict(lambda: ({},[]))
    geometry(cells)
    meshes={}
    palette={}
    for name,(vertices,indices) in cells.items():
        if name in ('FaultSmoke','FaultHeat'):
            continue
        pts=list(vertices)
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata([(x,-z,y) for x,y,z,*_ in pts],[],[indices[j:j+3] for j in range(0,len(indices),3)])
        tones={}
        for p in mesh.polygons:
            rgb=tuple(round(sum(pts[v][k] for v in p.vertices)/3,3) for k in range(6,9))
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
        # Release at 52% of the .68s performance, then .55s to impact.
        for key,count in [('FaultVein',10),('FaultClast',18),('FaultCrown',3),('FaultSpur',6),('FaultCinder',7)]:
            for i in range(count):
                o=bpy.data.objects.new(key,meshes[key])
                layer.objects.link(o)
                for j in range(32,183,2):
                    t=(j-86)/94
                    a=i*2.4+.32
                    x,y,z=0,0,6
                    rx,ry,rz=0,0,0
                    if key=='FaultVein':
                        p=min(1,max(0,(j-34)/17)) if i==0 else min(1,max(0,(j-46-i*2)/23))
                        size=p*max(0,1-max(0,t)**2)
                        length=6 if i==0 else 3.64+.44*sin(i*7)
                        if i==0: z=0
                        else: rz=i*2*pi/9
                        scale=(size,size*length,1)
                    elif key=='FaultClast':
                        p=max(0,min(1,(j-40-i)/43))
                        f=max(0,t/(.57+.17*cos(i*7)))
                        r=(2.4+.9*sin(i*4))*(1-.52*p)+f*(2+.65*sin(i*3))
                        x,z=r*cos(a),6+r*sin(a)
                        y=p*(.42+.31*sin(i*8))+4*f*(1-f)*(1.8+.83*sin(i*3))
                        rx,ry,rz=a+f*8,p+f*6,2*p
                        size=max(0,1-f**4)*p*(.26+.11*cos(i))
                        scale=(size,)*3
                    elif key=='FaultCinder':
                        f=max(0,min(1,t/.66))
                        x,z=3.15*f*cos(a),6+3.15*f*sin(a)
                        y=4*f*(1-f)*(2.65+.6*sin(i))
                        size=sin(pi*f)**.48
                        scale=(size,)*3
                    else:
                        big=key=='FaultCrown'
                        f=max(0,min(1,(t-.021*i)/(.79 if big else .6)))
                        size=min(1,f*9)*(1-max(0,(f-.33)/.67)**2)
                        if big:
                            x,z=(i-1)*1.12,6+.48*sin(i*5)
                            rz=(1-i)*1.24-.14
                        else:
                            a=i*pi/3+.26*sin(i*4)
                            x,z=2.32*cos(a),6+2.32*sin(a)
                            rz=-a
                        h=(3.65 if i==1 else 2.3) if big else 1.13+.48*cos(i*5)
                        scale=(size,size,size*h)
                    o.location=(x,-z,y)
                    o.rotation_euler=(rx,ry,rz)
                    o.scale=scale
                    o.hide_viewport=min(scale)<.005
                    for prop in ('location','rotation_euler','scale','hide_viewport'):
                        o.keyframe_insert(data_path=prop,frame=j)
                scene.frame_set(102)
                yield .09
        bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('NightShift.blend')),copy=True)
        if not bpy.app.background and not bpy.context.screen.is_animation_playing:
            bpy.ops.screen.animation_play()
    steps=stage()
    if bpy.app.background:
        list(steps)
    else:
        bpy.app.timers.register(lambda:next(steps,None),first_interval=.5)


if __name__=='__main__':
    preview()
