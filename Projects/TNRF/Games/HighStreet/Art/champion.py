# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/champion.py
#  Description: Sculpt Sir Binlid in world coordinates for the rigid-part match rig.
# ======================================================================================================================

import bpy,runpy
from math import sin,cos,pi,tau
from mathutils import Vector
for ob in list(scene.objects):
    if ob.get('part'):
        data=ob.data
        bpy.data.objects.remove(ob,do_unlink=True)
        if not data.users:bpy.data.meshes.remove(data)
green,edge,deep,lit='387467','8cc2a0','143c3e','59977c'
ink,cloth,leather,boot='0d1725','253447','693d28','382625'
brass,gold,steel,rust='b16a32','ffd276','bdcbd3','9f3e24'
orange,hi='f56a1e','ffab36'
skin,blush,hair='d89065','be674e','573e32'
pivots={'Torso':(0,0,1),'Head':(0,-.1,1.94),'Cape':(0,.29,1.86)}
for s,label in [(-1,'R'),(1,'L')]:
    pivots['Leg'+label]=(s*.255,0,.98)
    pivots['Arm'+label]=(s*.615,0,1.8)
pivots['Weapon']=pivots['ArmR']
def shape(name,points,faces,c):
    data=bpy.data.meshes.new(name)
    data.from_pydata(points,[],faces)
    data.update()
    mat=bpy.data.materials.get(c) or bpy.data.materials.new(c)
    mat.diffuse_color=tuple((k/255)**2.2 for k in bytes.fromhex(c))+(1,)
    data.materials.append(mat)
    ob=bpy.data.objects.new(name,data)
    ob['part']=part
    ob['pivot']=pivots[part]
    col=bpy.data.collections.get(part)
    if not col:
        col=bpy.data.collections.new(part)
        scene.collection.children.link(col)
    col.objects.link(ob)
def loft(name,rings,tones):
    n=len(rings[0])
    for i,(a,b) in enumerate(zip(rings,rings[1:])):
        faces=[(j,(j+1)%n,(j+1)%n+n,j+n) for j in range(n)]
        if not i:faces.append(tuple(reversed(range(n))))
        if i==len(rings)-2:faces.append(tuple(range(n,2*n)))
        shape(name,a+b,faces,tones[i%len(tones)])
def shell(name,rows,tones,n=12):
    loft(name,[[(x+rx*sin(tau*i/n),y-ry*cos(tau*i/n),z) for i in range(n)]
               for x,y,z,rx,ry in rows],tones)
def oval(p,r,c,n=10):
    x,y,z=p
    a,b,d=r
    shell('Form',[(x,y,z+d*sin(t),a*cos(t),b*cos(t)) for t in (-1.39,-.85,-.3,.3,.85,1.39)],[c],n)
def rod(a,b,r,c,n=8,end=None):
    A,B=Vector(a),Vector(b)
    w=(B-A).normalized()
    u=w.orthogonal().normalized()
    v=w.cross(u)
    loft('Fitting',[[p+d*(cos(tau*i/n)*u+sin(tau*i/n)*v) for i in range(n)]
                    for p,d in [(A,r),(B,r if end is None else end)]],[c])
part='Torso'
shell('Cuirass',[(0,0,.79,.4,.32),(0,-.04,.93,.56,.46),(0,-.06,1.23,.64,.54),
    (0,-.055,1.49,.645,.535),(0,0,1.79,.67,.47),(0,.01,1.93,.54,.39),(0,0,2,.36,.3)],
    [cloth,deep,green,green,lit,deep],16)
shell('Belt',[(0,-.04,.91,.57,.47),(0,-.05,1.08,.615,.51),(0,-.05,1.12,.615,.51)],
    [boot,brass],16)
for s,label in [(-1,'R'),(1,'L')]:
    part='Leg'+label
    x=s*.31
    oval((x,0,.71),(.235,.26,.4),cloth)
    shell('Sabatons',[(x,-.11,.01,.23,.36),(x,-.11,.09,.235,.37),
        (x,-.11,.19,.23,.36),(x,0,.28,.18,.21),(x,0,.44,.21,.22),
        (x,0,.49,.22,.23),(x,0,.52,.2,.21)],[ink,boot,leather,deep,green,brass])
    oval((x,-.2,.52),(.185,.105,.19),lit,8)
    part='Arm'+label
    oval((s*.69,0,1.56),(.22,.245,.4),cloth)
    rod((s*.75,0,1.32),(s*.83,-.53,1.38),.206,deep,10,.16)
    oval((s*.83,-.56,1.4),(.179,.182,.2),boot)
    shell('Mantle',[(s*.71,0,1.66,.315,.39),(s*.71,0,1.71,.34,.405),
            (s*.67,0,1.95,.315,.385),(s*.57,.01,2.075,.23,.25),
            (s*.57,.01,2.1,.155,.18)],[brass,green,lit,edge])
part='Head'
oval((0,-.165,2.145),(.368,.365,.385),skin,16)
shell('Bin lid',[(0,-.12,2.33,.52,.49),(0,-.12,2.39,.535,.51),
    (0,-.12,2.43,.485,.46),(0,-.12,2.6,.31,.3),(0,-.12,2.63,.25,.24)],
    [deep,edge,green,lit],16)
look((-3,-8,3))


# Orange municipal cross-belts follow the belly, with rolled edges.
part='Torso'
def strap(path,width,c,depth=.028):
    rings=[]
    for i,(x,y,z) in enumerate(path):
        a,b=path[max(0,i-1)],path[min(i+1,len(path)-1)]
        t=Vector((b[0]-a[0],0,b[2]-a[2])).normalized()
        w=Vector((t.z,0,-t.x))*width/2
        d=Vector((0,depth,0))
        rings.append([Vector((x,y,z))+j*w+k*d for j,k in [(-1,-1),(1,-1),(1,1),(-1,1)]])
    loft('Strap',rings,[c])
for s in (-1,1):
    path=[(s*x,y-.03*s,z) for x,y,z in [(-.48,-.37,1.08),(-.28,-.571,1.29),(0,-.624,1.51),
        (.245,-.503,1.74),(.41,-.355,1.94),(.49,-.279,2.06),(.52,-.11,2.118),(.52,.135,2.11)]]
    strap(path,.17,boot)
    strap([(x,y-.018,z+.018) for x,y,z in path],.126,orange)
    strap([(s*.46,-.375,1.07),(s*.428,-.49,1.34),(s*.402,-.47,1.58),
           (s*.418,-.376,1.88),(s*.44,-.328,2.02)],.089,rust)
    for z,y in [(1.8,-.49),(1.84,-.463)]:
        rod((s*.247,y,z+.04),(s*.384,y,z-.054),.018,gold)
for z,y,r in [(1.5,-.725,.169),(1,-.599,.116)]:
    rod((0,y+.14,z),(0,y,z),r,brass,12)
    rod((0,y-.001,z),(0,y-.021,z),r*.84,gold,12)
    rod((0,y-.022,z),(0,y-.033,z),r*.68,deep,12)
    for s in (-1,1):rod((s*r*.49,y-.036,z+.04),(0,y-.036,z-.034),.019,gold)
for s,label in [(-1,'R'),(1,'L')]:
    part='Arm'+label
    for y in (-.16,-.4):
        rod((s*.8,y,1.353),(s*.8,y-.065,1.359),.217,brass,10,.204)
    for i in range(3):
        oval((s*.84,-.706,1.31+i*.081),(.124,.055,.047),leather,8)
    for i in range(5):
        a=(i-2)*.52
        oval((s*(.69+.327*sin(a)),-.385*cos(a),1.789),(.034,)*3,gold,6)
    # A second articulated shoulder plate below the upper rim.
    shell('Lames',[(s*.79,0,1.49,.268,.31),(s*.79,0,1.54,.27,.33),
        (s*.756,0,1.72,.245,.33)],[edge,deep],10)
part='Head'
# Handle, metal seams, rolled rim and brass rivets.
for i in range(8):
    t=i*tau/8
    rod((.485*sin(t),-.12-.456*cos(t),2.425),(.296*sin(t),-.12-.29*cos(t),2.619),.016,lit,6)
    oval((.532*sin(t),-.12-.507*cos(t),2.373),(.023,)*3,brass,6)
for s in (-1,1):
    rod((s*.175,-.12,2.615),(s*.15,-.12,2.746),.045,brass)
rod((-.176,-.12,2.747),(.176,-.12,2.747),.048,deep)
rod((-.12,-.12,2.747),(.12,-.12,2.747),.052,lit)
# Folded orange council ribbons, tied through the lid handle and swept backwards.
for s in (-1,1):
    rod((s*.113,-.12,2.748),(s*.113,-.12,2.821),.073,brass,8,.056)
    rows=[(.113,-.12,2.813,.055),(.124,.021,3.063,.12),(.165,.321,3.171,.156),
          (.188,.549,3.092,.119),(.236,.724,2.934,.072),(.28,.917,2.854,.006)]
    loft('Festival ribbon', [[(s*x+dx*r,y+dy*r,z+dz*r) for dx,dy,dz in
        [(-.68,0,0),(0,-.53,.61),(.68,0,0),(0,.53,-.61)]] for x,y,z,r in rows],
        [rust,orange,hi,orange,rust])
    rod((s*.314,-.398,2.504),(s*.53,-.155,2.558),.023,brass)
    for i in range(3):
        x,y=.32+.065*i,-.394+.074*i
        rod((s*x,y,2.514),(s*(x+.061),y+.084,2.639+i*.045),.051,gold,5,.004)
# Broad cheekbones, swept greying sideburns and a lopsided grin.
oval((0,-.334,2.002),(.292,.234,.221),'71554a',12)
for s in (-1,1):
    oval((s*.34,-.16,2.14),(.078,.082,.116),blush)
    oval((s*.164,-.436,2.109),(.135,.084,.112),skin)
    for i in range(4):
        oval((s*(.309+.013*i),-.308+i*.125,2.231-i*.031),(.072,.138,.164),('86705a',hair)[i%2])
    oval((s*.132,-.503,2.213),(.086,.045,.048),'fbe6bc',8)
    oval((s*.126,-.545,2.211),(.032,.018,.042),ink,8)
    rod((s*.035,-.555,2.239),(s*.238,-.475,2.304),.044,hair,7,.029)
    rod((0,-.585,2.096),(s*.19,-.531,2.064+s*.029),.057,hair,8,.027)
oval((0,-.543,2.149),(.086,.1,.074),'e59569')
rod((-.104,-.563,2.008),(.13,-.561,2.032),.027,boot,8)
rod((-.077,-.582,2.016),(.11,-.584,2.034),.014,'ffeec3')
look((2,-8,1.6))


def proof(name,eye,span):
    cam=bpy.data.cameras.new('Inspection')
    ob=bpy.data.objects.new('Inspection',cam)
    scene.collection.objects.link(ob)
    scene.camera=ob
    cam.type='ORTHO'
    cam.ortho_scale=span
    ob.location=Vector((-.07,-.18,1.42))+Vector(eye)
    ob.rotation_euler=Vector(eye).to_track_quat('Z','Y').to_euler()
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x,scene.render.resolution_y=960,960
    sh=scene.display.shading
    sh.color_type='MATERIAL'
    sh.studio_light='paint.sl'
    sh.show_cavity=True
    sh.cavity_type='BOTH'
    scene.world.color=(.022,.036,.061)
    scene.render.filepath=str(root/(name+'.png'))
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(ob,do_unlink=True)
    bpy.data.cameras.remove(cam)

# Reinforced rectangular wheelie-bin lid with fluted panels, council keep and twin wheels.
part='ArmL'
def shield(u,v,w):
    return .935+.883*u+.47*w,-.795+.47*u-.883*w+.17*v,1.331+v+.17*w
def panel(x,y,w,h,b,d,c,cut=.06):
    outline=[(-w+cut,-h),(w-cut,-h),(w,-h+cut),(w,h-cut),(w-cut,h),
             (-w+cut,h),(-w,h-cut),(-w,-h+cut)]
    loft('Dustbin shield',[[shield(x+i,y+j,z) for i,j in outline] for z in (b,d)],[c])
panel(0,0,.502,.656,-.1,.02,deep,.135)
panel(0,0,.485,.64,.02,.055,brass,.125)
panel(0,0,.465,.62,.056,.086,green,.114)
panel(0,0,.4,.555,.087,.108,deep,.115)
for j in range(-2,3):
    panel(j*.151,0,.067,.512-.032*abs(j),.11,.142,lit if j%2 else green,.043)
for s in (-1,1):
    rod(shield(s*.426,-.415,.093),shield(s*.426,.415,.093),.019,edge)
    rod(shield(s*.29,.636,0),shield(s*.425,.636,0),.071,ink,10)
    rod(shield(s*.307,-.596,0),shield(s*.457,-.596,0),.109,boot,12)
    for t in (-1,1):oval(shield(s*.413,t*.454,.099),(.033,)*3,gold,6)
rod(shield(-.435,.636,0),shield(.435,.636,0),.038,brass)
rod(shield(0,0,.144),shield(0,0,.169),.316,brass,12)
rod(shield(0,0,.17),shield(0,0,.189),.284,ink,12)
panel(0,.006,.137,.136,.191,.214,gold,.008)
for i in (-1,0,1):panel(i*.118,.143,.042,.052,.192,.213,gold,.006)
panel(0,-.064,.043,.078,.215,.219,ink,.012)
panel(0,-.158,.185,.021,.191,.216,brass,.01)
# Long-handled litter grabber with forged hooked jaws.
part='Weapon'
def haft(t):
    return (-.842-.165*(t-1.4),-.56-.184*(t-1.4),t)
rod(haft(.175),haft(2.41),.056,leather,10)
for a,b,c,r in [(.17,.32,brass,.077),(.33,.94,deep,.067),(.94,1,gold,.078),
        (1.04,1.78,boot,.064),(1.74,1.81,gold,.084),(1.81,2.3,green,.063),
        (2.27,2.36,brass,.099),(2.36,2.49,deep,.122)]:
    rod(haft(a),haft(b),r,c,10)
for j in range(4):
    t=2.03+j*.069
    rod(haft(t),haft(t+.03),.072,edge)
for s in (-1,1):
    path=[(0,2.376,.09),(.212,2.568,.079),(.239,2.792,.068),(.119,2.994,.045),(.052,3.052,.002)]
    if s==1:path=[(0,2.376,.09),(.22,2.55,.065),(.221,2.73,.058),(.117,2.84,.003)]
    rings=[]
    for u,z,r in path:
        x,y,_=haft(z)
        rings.append([(x+u*s+i*r,y+j*r,z) for i,j in [(1,0),(0,1),(-1,0),(0,-1)]])
    loft('Grabber',rings,[deep,steel,edge,gold])
    for a,b in zip(rings,rings[1:]):
        rod(a[3],b[3],.012,gold,5)
rod(haft(2.418),(-1.018,-.902,2.418),.067,gold,10)
# Rear tabard. A split hem and orange stripe read clearly from the lane camera.
part='Cape'
for j in range(10):
    def fold(i,t):
        x=(i-5)*.108
        return x*(1+.18*t),.32+.48*t+.062*cos(i*pi*.8)-.39*x*x,1.963-1.32*t+.3*abs(x)*t+(.116 if i==5 else 0)*t
    for a,b,c in [(0,.82,cloth if j%3 else ink),(.82,.877,orange),(.877,1,deep)]:
        shape('Tabard',[fold(j,a),fold(j+1,a),fold(j+1,b),fold(j,b)],[(0,1,2,3),(3,2,1,0)],c)
look((2,-8,3))
proof('Binlid',(2,-9,3),3.94)
proof('BinlidPlay',(-4,-4,8),4.32)


runpy.run_path(str(root/'actors.py'))['build'](scene,root)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'SirBinlid.blend'))

