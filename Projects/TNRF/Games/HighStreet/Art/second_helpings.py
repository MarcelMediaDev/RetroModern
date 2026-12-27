# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/second_helpings.py
#  Description: Shared folded leaves, ragged gusts and breath for Brockley's W and its Blender study.
# ======================================================================================================================

from math import sin, cos, pi
from pathlib import Path


def geometry(cells):
    def panel(name, points, colours, uv=None):
        verts,idx=cells[name]
        for j in (0,1,2,0,2,3):
            rgb=tuple((c/255)**2.2 for c in bytes.fromhex(colours[j]))
            vertex=(*points[j],0,1,0,*rgb,*(uv[j] if uv else (.5,.5)))
            idx.append(verts.setdefault(vertex,len(verts)))

    # Two unequal folded halves with a raised gold midrib and a curled tip.
    for side in (-1,1):
        rows=[]
        for i,w in enumerate((.006,.09,.156,.174,.144,.095,.054,.018,.002)):
            t=i/8
            x=.064*sin(t*4)
            y=.075*sin(t*5)-.11*t**3
            z=t-.5
            rows.append([(x,y,z),(x+side*.012,y-.01,z),
                         (x+side*w*(1+.14*side),y-w*.46,z+.22*w*side)])
        for i,(a,b) in enumerate(zip(rows,rows[1:])):
            def strip(j,c,d,e,f):
                panel('HedgerowLeaf',[a[j],b[j],b[j+1],a[j+1]],[c,d,e,f])
            strip(0,'c3ab40','f3da74','919431','858125')
            if side>0:
                strip(1,'7f9b19','b7c230','e1cb46' if i in (3,4,6) else '93aa18','6b8515')
            else:
                strip(1,'6b8110','99ac21','607605','384a0d')
    # A torn double filament. Only its soft edges use the particle falloff.
    for band in range(2):
        def edge(j,side):
            t=j/24
            a=t*(2.46-.5*band)+.46*band
            r=1+.045*sin(a*4)+.078*band
            w=(.23 if not band else .057)*sin(pi*t)**.78*(.89+.11*cos(t*33))
            return (r*cos(a),.06+.81*t+.075*sin(5*t)+side*w+.21*band,r*sin(a))
        for i in range(24):
            corners=[(i,-1),(i+1,-1),(i+1,1),(i,1)]
            panel('BriarWind',[edge(j,k) for j,k in corners],
                  ['99a743','c8ba62','9db834','739429'],
                  [(.18+.64*j/24,.5+k*.39) for j,k in corners])
    # Uneven overlapping lobes break up the billows.
    for name,col in [('LoamDust','996632'),('RoarMist','897957')]:
        for x,y,r in [(-.28,-.02,.37),(.18,.07,.51),(.39,-.09,.26)]:
            panel(name,[(x+r*a,y+r*b,0) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],
                  [col]*4,[(0,0),(1,0),(1,1),(0,1)])


def preview():
    import bpy
    from mathutils import Vector
    from collections import defaultdict
    scene=bpy.context.scene
    scene.frame_start,scene.frame_end=708,756
    scene.render.fps=24
    scene.frame_set(708)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.overlay.show_overlays=False
            space.shading.type='SOLID'
            space.shading.color_type='TEXTURE'
            space.shading.light='FLAT'
            view=space.region_3d
            view.view_perspective='ORTHO'
            view.view_location=Vector((0,0,1.4))
            view.view_rotation=Vector((4,5,-4)).to_track_quat('-Z','Y')
            view.view_distance=6.3
    layer=bpy.data.collections.new('Second Helpings | wind and leaves')
    scene.collection.children.link(layer)
    cells=defaultdict(lambda: ({},[]))
    geometry(cells)
    def make(name):
        verts,idx=cells[name]
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata([(x,-z,y) for x,y,z,*_ in verts],[],[idx[j:j+3] for j in range(0,len(idx),3)])
        # Workbench uses material colours. Keep the runtime mist in the game only.
        points=list(verts)
        tones={}
        for p in mesh.polygons:
            rgb=tuple(round(sum(points[v][k] for v in p.vertices)/3,2) for k in range(6,9))
            if rgb not in tones:
                m=bpy.data.materials.new(name)
                m.diffuse_color=(*rgb,1)
                tones[rgb]=len(mesh.materials)
                mesh.materials.append(m)
            p.material_index=tones[rgb]
        return mesh
    def stage():
        for name,count in [('HedgerowLeaf',9),('BriarWind',3)]:
            mesh=make(name)
            for i in range(count):
                obj=bpy.data.objects.new(name,mesh)
                layer.objects.link(obj)
                for j in range(49):
                    t=max(0,min(1,(j-5-i%4)/(41-i%4)))
                    a=i*2.4+4.2*t
                    strength=max(.0001,sin(pi*t)**.6)
                    if name=='HedgerowLeaf':
                        r=.72+(1-t)*(1.4+.45*sin(i*9))
                        obj.location=(r*cos(a),-r*sin(a),.12+t*(2.25+.58*cos(i*4)))
                        obj.rotation_euler=(.48*sin(i+8*t),.46*cos(i-9*t),-a+1.55)
                        obj.scale=(strength*(.77+.12*sin(i)),)*3
                    else:
                        r=.85+(1-t)*1.04
                        obj.location=(0,0,.11+.4*i+1.25*t)
                        obj.rotation_euler.z=i*2.1-4.2*t
                        obj.scale=(r,r,strength*.43)
                    for prop in ('location','rotation_euler','scale'):
                        obj.keyframe_insert(data_path=prop,frame=708+j)
                    obj.hide_viewport=j<6+i%4 or j>=46
                    obj.keyframe_insert(data_path='hide_viewport',frame=708+j)
                yield .24
        scene.frame_set(729)
        bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('SecondHelpings.blend')),copy=True)
        if not bpy.app.background and not bpy.context.screen.is_animation_playing:
            bpy.ops.screen.animation_play()

    steps=stage()
    if bpy.app.background:
        list(steps)
    else:
        bpy.app.timers.register(lambda:next(steps,None),first_interval=.5)


if __name__=='__main__':
    preview()

