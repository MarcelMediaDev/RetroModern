# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/court.py
#  Description: Build the twin gatehouses and the vaulted return shrines.
# ======================================================================================================================

import bpy, runpy, json
from pathlib import Path
from math import sin,cos,tau,radians,pi
from mathutils import Vector
from collections import defaultdict

root=Path(__file__).resolve().parent
scene=bpy.context.scene
out=root/'Court'
out.mkdir(exist_ok=True)
tools=runpy.run_path(str(root/'binlid_motion.py'))
xyz,meta,save,guid=[tools[k] for k in ('xyz','meta','save','guid')]
assets=root.parent/'Assets'
assert bpy.app.background and not bpy.data.filepath
for o in list(scene.objects): bpy.data.objects.remove(o,do_unlink=True)

# Match only the old council triangles. Keep the adjacent trees, cliffs and camp art.
env=dict(root=root,scene=scene,bpy=bpy,Vector=Vector)
exec((root/'palette.py').read_text(),env)
env['begin']('Legacy')
env['architecture_only']=True
exec((root/'councils.py').read_text(),env)
env['finish']()
legacy=[]
for o in list(scene.objects):
    data=o.data
    data.calc_loop_triangles()
    for tri in data.loop_triangles:
        legacy.append([xyz(data.vertices[j].co) for j in tri.vertices])
    bpy.data.objects.remove(o,do_unlink=True)
save(out/'Legacy.json',json.dumps(legacy,separators=(',',':')).encode())
print('legacy',len(legacy))

plan=env['plan']
clay=bpy.data.materials.new('Limestone')
clay.diffuse_color=(.78,.77,.74,1)
pieces=[]
# The building kit uses the same painted swatches as the warders.
def loft(label,tile,rings):
    n=len(rings[0])
    v=[(side*x,side*y,z+env['plateau'](x)-(.065 if group.endswith('Return') else 0)) for row in rings for x,y,z in row]
    faces=[tuple(reversed(range(n))),tuple(range(len(v)-n,len(v)))]
    for j in range(0,len(v)-n,n):
        for i in range(n):
            a,b=j+i,j+(i+1)%n
            faces.append((a,b,b+n,a+n))
    data=bpy.data.meshes.new(label)
    data.from_pydata(v,[],faces)
    data.update()
    o=bpy.data.objects.new(label,data)
    scene.collection.objects.link(o)
    data.materials.append(clay)
    pieces.append((o,group,tile))

def roundel(x,y,levels,tile,n=8):
    loft('Carving',tile,[[(x+r*cos(tau*(j+.5)/n),y+r*sin(tau*(j+.5)/n),z)
                           for j in range(n)] for z,r in levels])

def sector(x,r,a,b,z):
    return x+r*cos(a),b*r*sin(a),z

def course(x,bank,a,b,levels,tile,label='Ashlar'):
    rows=[]
    for z,inner,outer in levels:
        row=[sector(x,r,t,bank,z) for r,t in ((inner,a),(outer,a),(outer,b),(inner,b))]
        rows.append(row if bank>0 else row[::-1])
    loft(label,tile,rows)

def cap(x,y,h,r):
    roundel(x,y,[(h-.18,r*.82),(h,r),(h+.14,r),(h+.25,r*.83)],5)
    roundel(x,y,[(h+.22,r*.76),(h+.49,r*.64),(h+.61,r*.47)],6)
    roundel(x,y,[(h+.55,r*.55),(h+.68,r*.55)],1)
    roundel(x,y,[(h+.68,r*.32),(h+.95,r*.42),(h+1.65*r,.025)],8,6)

def gate(bank):
    a=radians(plan['WALL_START'])
    step=radians(plan['WALL_END']-plan['WALL_START'])/12
    r=plan['WALL']
    for j in range(12):
        t=a+j*step
        def block(levels,tile,gap=.0006):
            course(-92,bank,t+gap,t+step-gap,levels,tile)
        block([(-.28,r-.95,r+.95),(.45,r-.95,r+.95),(.68,r-.74,r+.74)],4,0)
        block([(.54,r-.68,r+.68),(2.42,r-.68,r+.68)],0,0)
        for k in range(3):
            z=.64+k*.54
            block([(z,r-.72,r+.72),(z+.44,r-.72,r+.72),(z+.51,r-.65,r+.65)],3 if (j+k)%4==1 else 4)
        block([(2.21,r-.76,r+.76),(2.34,r-.8,r+.8)],1,0)
        block([(2.34,r-.81,r+.81),(2.62,r-.91,r+.91),(2.73,r-.73,r+.73)],3)
        block([(2.72,r-.67,r+.67),(3.15,r-.58,r+.58),(3.28,r-.46,r+.46)],6,.006)
        if j%3==1:
            for sign in (-1,1):
                radius=r+sign*.8
                course(-92,bank,t+.005,t+step-.005,
                       [(.34,radius-.19,radius+.19),(2.48,radius-.12,radius+.12)],5)
    for j in (0,6,12):
        x,y,_=sector(-92,r,a+j*step,bank,0)
        h=4.06 if j==6 else 3.65
        roundel(x,y,[(-.48,1.44),(.45,1.44),(.76,1.18)],4)
        roundel(x,y,[(.76,1.18),(h-.38,.98),(h,1.25)],6)
        for k in range(4):
            t=k*pi/2
            roundel(x+1.04*cos(t),y+1.04*sin(t),[(.33,.4),(1,.34),(h-.18,.14)],3,5)
        roundel(x,y,[(.74,1.27),(.91,1.27)],1)
        cap(x,y,h,1.27 if j!=6 else .98)
        if j==6:
            # A forked standard held by two ropes inside the gate footprint.
            roundel(x,y,[(h+.4,.10),(8.34,.10),(8.65,.02)],1)
            # Double chevron woven into the two tails, with a continuous sleeve.
            for i in range(14):
                u=i/7-1
                def corner(q,z,d):
                    v=(.23+.18*cos(q*7+z*.63))*abs(q)+d
                    return x+1.5*q*.707+v*.707,y-1.5*q*.707+v*.707,z
                def edge(q): return 6.16-.65*abs(q)
                def hem(layer):
                    return [corner(q,edge(q)+(8.12-edge(q))*layer+.60*abs(q)*sin(pi*layer),d)
                            for q,d in [(u,-.05),(u+1/7,-.05),(u+1/7,.05),(u,.05)]]
                for lo,hi,tile in [(0,.07,1),(.07,.32,6),(.32,.40,1),(.40,.52,6),(.52,.60,1),(.60,.92,6),(.92,1,5)]:
                    if i in (0,13,6,7): tile=1
                    loft('Pennon',tile,[hem(lo),hem(hi)])

def shrine():
    x=-plan['SPAWN']
    roundel(x,0,[(-.18,4.42),(.035,4.42),(.085,4.24)],4,48)
    for i in range(32):
        a,b=i*tau/32,(i+1)*tau/32
        course(x,1,a+.004,b-.004,[(.08,3.31,4.26),(.14,3.35,4.21)],3 if i%4 else 5)
        course(x,1,a,b,[(.086,3.12,3.31),(.133,3.12,3.31)],1)
        course(x,1,a,b,[(.086,2.92,3.11),(.128,2.92,3.11)],8)
        if i%2==0:
            loft('Sun ray',1,[[sector(x,r,t,1,z) for t,r in
                 [(a,1.19 if i%4==0 else 2.01),(a+.117,2.82),(a-.117,2.82)]][::-1]
                 for z in (.109,.135)])
    roundel(x,0,[(.083,2.94),(.117,2.94)],6,32)
    roundel(x,0,[(.111,.94),(.14,.84)],1,16)
    roundel(x,0,[(.139,.69),(.164,.69)],8,8)
    for i in range(9):
        a=pi/2+i*pi/8
        u,v,_=sector(x,5.55,a,1,0)
        h=3.12-2.22*cos(a)
        roundel(u,v,[(-.22,.89),(.66,.89),(.94,.61)],4)
        roundel(u,v,[(.84,.69),(1.05,.69)],1)
        roundel(u,v,[(1,.54),(h-.46,.47),(h,.77)],3)
        roundel(u,v,[(1.12,.56),(1.75,.56),(1.91,.49)],6)
        cap(u,v,h,.8)
        if i==8: break
        course(x,1,a,a+pi/8,[(-.3,5.14,5.96),(.87,5.14,5.96),(1.16,5.25,5.85)],4)
        for j in range(6):
            def arc(k):
                t=a+k*pi/48
                z=2.51-2.22*cos(t)+1.38*sin(pi*k/6)
                return t,z
            rows=[]
            for delta in (0,.42):
                rows.append([sector(x,r,arc(k)[0],1,arc(k)[1]+delta)
                    for r,k in [(5.21,j),(5.89,j),(5.89,j+1),(5.21,j+1)]])
            loft('Voussoir',5 if j in (2,3) else 6,rows)

for side,team in [(1,'Azure'),(-1,'Crimson')]:
    group=team+'Return'
    shrine()
    for bank in (1,-1):
        group=team+('North' if bank>0 else 'South')
        gate(bank)

def view():
    for a in bpy.context.screen.areas:
        if a.type!='VIEW_3D': continue
        sp=a.spaces.active
        sp.overlay.show_overlays=False
        sp.shading.show_cavity=True
        sp.shading.cavity_type='BOTH'
        sp.shading.light='STUDIO'
        sp.shading.studio_light='paint.sl'
        sp.shading.show_specular_highlight=False
        sp.shading.color_type='TEXTURE'
        v=sp.region_3d
        v.view_perspective='ORTHO'
        v.view_location=(-96,0,4)
        v.view_distance=14
        v.view_rotation=Vector((-12,-4,-10)).to_track_quat('-Z','Y')

view()
scene.render.engine='BLENDER_WORKBENCH'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Clay.blend'))
skin=runpy.run_path(str(root/'warden_skin.py'))
im=bpy.data.images.load(str(root/'WardenSkin/Enamels.png'))
im.pack()
mat=bpy.data.materials.new('Ward stone')
skin['display'](im,mat)
cells=defaultdict(lambda:({},[]))
for o,key,tile in pieces:
    data=o.data
    data.materials[0]=mat
    data.uv_layers.new(name='UVMap')
    o['tile']=7 if tile==8 and key.startswith('Crimson') else tile
    skin['paint_uv'](o,key.startswith('Crimson'))
    data.uv_layers.remove(data.uv_layers[0])
    data.calc_loop_triangles()
    table,indices=cells['Court'+key]
    for tri in data.loop_triangles:
        for j in tri.loops:
            v=data.vertices[data.loops[j].vertex_index].co
            u,w=data.uv_layers[0].data[j].uv
            shade=.72+.28*min(1,max(0,(v.z-env['plateau'](v.x))/2))
            tint=(shade,)*3
            vert=xyz(v)+xyz(tri.normal)+tint+(u,1-w)
            indices.append(table.setdefault(vert,len(table)))
print('Court triangles',sum(len(v[1])//3 for v in cells.values()))
meta('Court.glb','gltf',tools['tools']['pack'](assets/'Court.glb',cells))
save(assets/'Court.png',(root/'WardenSkin/Enamels.png').read_bytes())
meta('Court.png','texture')
save(assets/'Court.rmmat',dict(format='rm.material',version=2,data=dict(
    baseColor=[1.,1.,1.],texture=guid('Court.png'),doubleSided=True)))
meta('Court.rmmat','material')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Stone.blend'))

