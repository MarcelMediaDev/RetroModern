# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/crew_sculpt.py
#  Description: Build the borough road crew, ticket patrol, sweeper and demolition foreman for the arena.
# ======================================================================================================================

from math import cos, sin, pi, tau

import bpy
from mathutils import Vector


def _solid(joint, finish, label, rings):
    n=len(rings[0])
    points=[p for ring in rings for p in ring]
    faces=[tuple(reversed(range(n))),tuple(range(len(points)-n,len(points)))]
    for start in range(0,len(points)-n,n):
        for j in range(n):
            a,b=start+j,start+(j+1)%n
            faces.append((a,b,b+n,a+n))
    data=bpy.data.meshes.new(label)
    data.from_pydata(points,[],faces)
    data.update()
    obj=bpy.data.objects.new(label,data)
    obj['joint']=joint
    obj['finish']=finish
    bpy.context.scene.collection.objects.link(obj)


def _shell(joint, finish, label, rings, n=8, phase=0):
    angles=[phase+i*tau/n for i in range(n)]
    _solid(joint,finish,label,[[(x+w*sin(a),y-d*cos(a),z) for a in angles]
                                for x,y,z,w,d in rings])


def _shaft(joint, finish, label, a, b, r, end=None, n=6):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.orthogonal().normalized()
    v=axis.cross(u)
    _solid(joint,finish,label,[[p+radius*(u*cos(tau*i/n)+v*sin(tau*i/n)) for i in range(n)]
                                for p,radius in [(a,r),(b,r if end is None else end)]])


def _box(joint, finish, label, x,y,z,w,d,h):
    _solid(joint,finish,label,[[(x-w,y-d,t),(x+w,y-d,t),(x+w,y+d,t),(x-w,y+d,t)]
                                for t in (z-h,z+h)])


def _head(role,pivot):
    x,y,z=pivot
    def face(finish,label,rows,n=8):
        _shell('Head',finish,label,[(x,y+v,z+h,w,d) for h,w,d,v in rows],n)
    def line(finish,label,a,b,r,end=None,n=5):
        _shaft('Head',finish,label,(x+a[0],y+a[1],z+a[2]),(x+b[0],y+b[1],z+b[2]),r,end,n)

    # A projecting chin, receding temples and full cheeks below a shaded brow.
    face('skin','Watchman',[(.008,.068,.08,-.04),(.058,.106,.117,-.019),(.126,.132,.139,-.006),
                             (.213,.128,.135,0),(.276,.094,.094,.006)],10)
    face('skin','Nose',[(.087,.02,.016,-.155),(.103,.032,.034,-.158),(.177,.016,.014,-.138)],5)
    for s in (-1,1):
        line('skin','Ear',(s*.111,0,.104),(s*.136,-.009,.13),.034,.028)
        line('bone','Eye',(s*.027,-.139,.142),(s*.079,-.117,.145),.016,.014)
        line('steel','Pupil',(s*.047,-.132,.142),(s*.047,-.151,.143),.012,.011)
        line('leather','Brow',(s*.021,-.141,.161),(s*.096,-.113,.18),.012,.016,4)
        line('leather','Sideburn',(s*.11,-.061,.206),(s*.114,-.052,.088),.028,.019)
        if role!='Ranged':
            tip=(s*.109,-.119,.1) if role=='Siege' else (s*.077,-.125,.059)
            line('leather','Moustache',(s*.005,-.145,.08),tip,.021,.01)
    line('leather','Lip',(-.037,-.133,.054),(.037,-.133,.054),.006,n=4)
    if role=='Super':
        face('leather','Beard',[(-.073,.058,.052,-.09),(.009,.088,.072,-.072),
                                (.048,.096,.064,-.067)],7)
    elif role=='Melee':
        face('leather','Goatee',[(-.004,.018,.012,-.117),(.04,.029,.016,-.127)],5)
    face('steel','Liner',[(.183,.14,.154,.008),(.247,.15,.148,.013)])
    if role=='Ranged':
        face('gold','Patrol brim',[(.19,.211,.214,-.008),(.218,.245,.238,-.028),
                                  (.229,.21,.209,-.018)],10)
        face('team','Traffic hood',[(.218,.182,.188,0),(.298,.132,.148,.022),
                                   (.387,.091,.088,.065),(.453,.025,.035,.176)])
        face('silver','Reflector',[(.305,.138,.147,.023),(.353,.113,.119,.046)])
        line('gold','Tassel',(0,.167,.429),(0,.237,.381),.033,.041)
    elif role=='Super':
        face('team','Foreman helm',[(.194,.169,.159,0),(.305,.147,.153,.014),
                                    (.351,.087,.091,.031)])
        face('ornate','Battlements',[(.186,.173,.173,0),(.241,.18,.177,0)])
        for i in range(8):
            a=tau*i/8
            _shell('Head','gold','Merlon',[(x+.149*sin(a),y-.151*cos(a),z+.232,.042,.042),
                                            (x+.156*sin(a),y-.16*cos(a),z+.31,.042,.042)],4,a)
        for s in (-1,1): line('steel','Cheek guard',(s*.13,-.053,.211),(s*.109,-.093,.02),.042,.023)
    else:
        face('gold','Hard hat brim',[(.19,.172,.188,-.014),(.212,.193,.216,-.029),
                                     (.233,.168,.18,0)],10)
        face('team','Road helmet',[(.223,.171,.175,0),(.303,.151,.145,.005),
                                    (.348,.092,.081,.006)],10)
        _solid('Head','gold','Crown rib',[[(x-.022,y+v,z+h),(x+.022,y+v,z+h),
                                          (x+.022,y+v,z+h+.035),(x-.022,y+v,z+h+.035)]
                                          for v,h in [(.16,.214),(.073,.337),(-.073,.337),(-.172,.215)]])
        line('ornate','Borough seal',(0,-.145,.275),(0,-.18,.275),.049,.041)


def _worker(role,pivots):
    heavy=role=='Super'
    patrol=role=='Ranged'
    width=.251 if heavy else .202
    shoulder=.29 if heavy else .233
    top=1.367 if heavy else 1.307
    pivots.update(Body=(0,0,.882),Head=(0,-.045,top+.122))
    _shell('Body','cloth','Split skirt',[(0,.025,.712,width+.06,.18),(0,0,.929,width,.16)])
    _shell('Body','team','Coat',[(0,.022,.742,width+.062,.188),(0,0,.965,width-.009,.163),
                                 (0,-.021,1.16,width+.024,.185),(0,-.01,top-.029,width+.056,.158),
                                 (0,.004,top+.044,.155,.119)])
    _shell('Body','leather','Belt',[(0,0,.885,width+.032,.181),(0,0,.966,width+.019,.174)])
    _box('Body','gold','Buckle',0,-.177,.927,.063,.019,.046)
    _box('Body','steel','Keeper',0,-.197,.927,.033,.006,.023)
    _shaft('Body','skin','Neck',(0,.003,top),(0,-.014,top+.186),.104,.085)
    _shell('Body','ornate','Collar',[(0,0,top-.022,.201,.166),(0,-.011,top+.054,.14,.132)])
    _shell('Body','cloth','Scarf',[(0,0,top+.04,.145,.135),(0,0,top+.092,.122,.117)])
    _head(role,pivots['Head'])
    for s,side in ((-1,'R'),(1,'L')):
        leg,arm='Leg'+side,'Arm'+side
        x=s*(.142 if heavy else .116)
        pivots[leg]=(x,0,.874)
        _shell(leg,'leather','Work boot',[(x,-.058,0,.106,.183),(x,-.06,.088,.109,.182),
                                          (x,.029,.161,.085,.092),(x,.024,.29,.104,.09)],6)
        _shell(leg,'steel','Greave',[(x,.017,.196,.094,.09),(x,.014,.344,.113,.121),
                                    (x,-.038,.453,.104,.107)],6)
        _shell(leg,'cloth','Breeches',[(x,-.027,.398,.093,.097),(x,-.043,.492,.105,.105),
                                      (x,-.004,.711,.13,.138),(x*.9,.006,.912,.114,.139)],7)
        _shaft(leg,'ornate','Knee cap',(x,-.084,.448),(x,-.164,.449),.091,.061)
        _shaft('Body','silver','Reflective stripe',(x,-.137,.974),(x*1.18,-.191,1.161),.029,n=4)
        _shaft('Body','silver','Reflective stripe',(x*1.18,-.191,1.161),(x*1.37,-.133,top-.013),.029,n=4)
        _shaft('Body','silver','Back stripe',(x,.132,.971),(x*1.29,.117,top-.009),.024,n=4)
        x=s*shoulder
        pivots[arm]=(x,-.006,top-.042)
        elbow=(x*1.37,-.053,top-.323)
        fist=(x*1.47,-.366,top-.249)
        _shaft(arm,'cloth','Sleeve',pivots[arm],elbow,.106,.078,7)
        _shaft(arm,'steel','Bracer',elbow,(fist[0],-.3,fist[2]-.018),.103,.071)
        _shaft(arm,'gold','Cuff',(fist[0],-.263,fist[2]-.026),(fist[0],-.301,fist[2]-.019),.086,.079)
        _shaft(arm,'leather','Palm',(fist[0],-.286,fist[2]-.022),fist,.065,.091)
        for i in (-1,0,1):
            _shaft(arm,'leather','Knuckles',(fist[0]+s*.046,-.37,fist[2]+i*.047),
                   (fist[0]-s*.034,-.419,fist[2]+i*.047),.038,.031,4)
        _shaft(arm,'leather','Thumb',(fist[0]-s*.061,-.337,fist[2]+.052),
               (fist[0]-s*.045,-.411,fist[2]+.011),.032,.025,5)
        cap=.18 if heavy else .122
        _shell(arm,'gold','Mantle trim',[(x,0,top-.14,cap+.018,.152),(x,0,top-.104,cap+.025,.16)],6)
        _shell(arm,'team','Pauldron',[(x,0,top-.111,cap+.023,.159),(x,0,top+.016,cap-.002,.135),
                                      (x,0,top+.055,cap*.48,.089)],6)
        if heavy:
            for a in (-1,1):
                _shaft(arm,'silver','Spike',(x*1.21,a*.075,top-.028),(x*1.69,a*.112,top+.143),.071,.008,5)
    pivots['Weapon']=pivots['ArmR']
    hand=-shoulder*1.47
    if patrol:
        _crossbow(hand,top-.249)
    else:
        _shield(-hand,top-.249,heavy)
        _tool(hand,top-.249,heavy)


def _crossbow(x,z):
    _shaft('Weapon','wood','Stock',(x,-.135,z+.093),(x,-.85,z+.12),.086,.074,6)
    _shaft('Weapon','gold','Trigger',(x,-.4,z),(x,-.44,z+.135),.054)
    for s in (-1,1):
        a=(x+s*.221,-.734,z+.141)
        b=(x+s*.38,-.587,z+.152)
        _shaft('Weapon','gold','Spring',(x,-.74,z+.12),a,.071,.052,5)
        _shaft('Weapon','team','Limb',a,b,.063,.034,5)
        _shaft('Weapon','bone','Bowstring',b,(x,-.219,z+.201),.009,n=4)
    _shaft('Weapon','bone','Quarrel',(x,-.216,z+.205),(x,-.855,z+.205),.024,n=5)
    _shaft('Weapon','gem','Bolt head',(x,-.825,z+.205),(x,-1.036,z+.205),.084,.005,5)
    # Rolled penalty notices tucked under the free arm.
    _shaft('ArmL','bone','Summons',(-x,-.357,z-.158),(-x,-.38,z+.21),.038,.046)
    _shaft('ArmL','gold','Binding',(-x,-.373,z+.105),(-x,-.377,z+.134),.053)


def _shield(x,z,heavy):
    r=.434 if heavy else .334
    _shaft('ArmL','gold','Road sign rim',(x,-.422,z),(x,-.529,z),r,n=10)
    _shaft('ArmL','team','Enamel',(x,-.521,z),(x,-.553,z),r-.041,n=10)
    if heavy:
        _shaft('ArmL','ornate','Boss',(x,-.55,z),(x,-.629,z),.179,.133)
        _shaft('ArmL','gem','Pulse',(x,-.62,z),(x,-.709,z),.106,.018)
        for i in range(6):
            a=tau*i/6
            u,v=x+.282*sin(a),z+.282*cos(a)
            _shaft('ArmL','silver','Stud',(u,-.54,v),(u,-.606,v),.064,.039,4)
    else:
        _box('ArmL','silver','No entry',x,-.559,z,.231,.017,.054)


def _tool(x,z,heavy):
    k='Weapon'
    u=x-.178
    _shaft(k,'wood','Ash haft',(x+.106,-.35,z-.43),(u,-.4,z+.532),.046)
    _shaft(k,'gold','Ferrule',(x-.106,-.382,z+.293),(u,-.401,z+.532),.064,.079)
    if heavy:
        h=z+.512
        _shaft(k,'steel','Demolition ram',(u,.021,h),(u,-.784,h),.217,n=8)
        for s in (-1,1):
            _shaft(k,'gold','Brass hoop',(u,-.38+s*.21,h),(u,-.38+s*.275,h),.231,n=8)
            _shaft(k,'ornate','Hammer head',(u,-.38+s*.345,h),(u,-.38+s*.439,h),.249,n=8)
            _shaft(k,'silver','Striking face',(u,-.38+s*.419,h),(u,-.38+s*.482,h),.22,.206,8)
            _shaft(k,'gem','Power seal',(u,-.38+s*.476,h),(u,-.38+s*.514,h),.136,.096,4)
    else:
        _solid(k,'silver','Spade',[[(cx-w,-.409,h),(cx,-.482,h),(cx+w,-.409,h),(cx,-.369,h)]
                                    for cx,w,h in [(u+.025,.079,z+.396),(u,.168,z+.496),
                                                   (u-.059,.181,z+.733),(u-.075,.151,z+.785)]])
        _shaft(k,'gold','Midrib',(u+.018,-.457,z+.387),(u-.041,-.485,z+.69),.039,.009,4)
        for s in (-1,1):
            _shaft(k,'gold','Y socket',(x+.1,-.35,z-.379),(x+.135+s*.084,-.33,z-.527),.023,n=4)
        _shaft(k,'leather','Grip',(x+.032,-.33,z-.527),(x+.238,-.33,z-.527),.037,n=5)


def _sweeper(pivots):
    pivots.update(Body=(0,0,.52),Head=(0,.207,1.415),Weapon=(0,-.285,.934))
    _shell('Body','steel','Chassis',[(0,.044,.285,.53,.69),(0,.042,.698,.592,.77)],8,pi/8)
    _shell('Body','gold','Bumper',[(0,.042,.581,.63,.8),(0,.042,.674,.631,.811)],8,pi/8)
    _shell('Body','team','Hull',[(0,.04,.673,.624,.809),(0,.125,.918,.578,.641)],8,pi/8)
    _shell('Body','team','Watchman',[(0,.3,.836,.343,.296),(0,.268,1.294,.246,.186)])
    _shell('Body','ornate','Gorget',[(0,.268,1.255,.26,.192),(0,.268,1.348,.18,.155)])
    _shaft('Body','skin','Neck',(0,.268,1.307),(0,.221,1.494),.108,.093)
    _head('Siege',pivots['Head'])
    _shaft('Body','wood','Handlebar',(-.515,-.056,1.068),(.515,-.056,1.068),.052)
    for s,side in ((-1,'R'),(1,'L')):
        joint='Wheel'+side
        pivots[joint]=(s*.599,.148,.479)
        def wheel(finish,label,a,b,r,end=None,n=10):
            _shaft(joint,finish,label,(s*a,.148,.479),(s*b,.148,.479),r,end,n)
        wheel('steel','Iron tyre',.49,.719,.479,n=16)
        wheel('wood','Wheel',.713,.738,.399)
        wheel('gold','Hub',.732,.803,.234,.167,8)
        wheel('team','Hub cap',.798,.854,.128,.106,6)
        for i in range(6):
            a=tau*i/6
            _shaft(joint,'gold','Spoke',(s*.747,.148,.479),
                   (s*.747,.148+.403*sin(a),.479+.403*cos(a)),.037,n=4)
        x=s*.337
        _shaft('Body','team','Sleeve',(s*.213,.25,1.258),(s*.363,.201,.997),.105,.076)
        _shaft('Body','steel','Bracer',(s*.363,.201,.997),(x,-.05,1.055),.088,.065)
        _shaft('Body','leather','Gauntlet',(x,-.019,1.065),(x,-.161,1.059),.076,.062)
        _shaft('Body','gold','Headlight housing',(x,-.501,.757),(x,-.694,.757),.138,.121)
        _shaft('Body','gem','Headlight',(x,-.685,.757),(x,-.741,.757),.093,.057)
    # Broad fan of coarse bristles on the leading edge of the street sweeper.
    for j in range(-4,5):
        _shaft('Body','leather' if j%2 else 'wood','Broom',
               (.102*j,-.634,.435),(.155*j,-.966+.009*j*j,.099),.088,.129,5)
    _shaft('Body','team','Brush clamp',(-.58,-.629,.403),(.58,-.629,.403),.122)
    _shaft('Weapon','steel','Mortar',(0,.019,.924),(0,-.99,1.117),.21,.191,8)
    for y,r in [(-.222,.241),(-.652,.229),(-.912,.269)]:
        _shaft('Weapon','gold','Reinforcement',(0,y,.926-.19*y),(0,y-.093,.944-.19*y),r,n=8)
    _shaft('Weapon','slate','Muzzle',(0,-.983,1.117),(0,-1.028,1.126),.175,.154,8)


def build(role):
    """Add one worker at the origin, returning Blender-space attachment points."""
    if role not in ('Melee','Ranged','Siege','Super'):
        raise ValueError(role)
    pivots={}
    if role=='Siege':
        _sweeper(pivots)
    else:
        _worker(role,pivots)
    return pivots



