# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/epic_sculpt.py
#  Description: Author the Severn Drake, Toll Collector and Lord Dredge as separate articulated river guardians.
# ======================================================================================================================

from math import sin, cos, tau

import bpy
from mathutils import Vector


class Sculpt:
    """All authored coordinates and rigid pivots are in Blender world space."""

    def __init__(self, role):
        self.role = role
        self.pivots = {}

    def joint(self, name, p):
        self.current = name
        self.pivots[name] = p

    def mesh(self, name, finish, points, faces):
        name = self.role + " " + name
        data = bpy.data.meshes.new(name)
        data.from_pydata(points, [], faces)
        data.update()
        obj = bpy.data.objects.new(name, data)
        obj["finish"] = finish
        obj["joint"] = self.current
        bpy.context.scene.collection.objects.link(obj)

    def sweep(self, name, finish, rows, n=6, axis=None):
        """Parallel-transport a polygonal cross section along an articulated contour."""
        points, faces = [], []
        path = [Vector(r[:3]) for r in rows]
        for i, (p, r) in enumerate(zip(path, rows)):
            t = (path[min(len(path)-1, i+1)] - path[max(0, i-1)]).normalized()
            if i == 0:
                a = Vector(axis or ((1,0,0) if abs(t.x)<.8 else (0,1,0)))
            b = t.cross(a).normalized()
            a = b.cross(t)
            for k in range(n):
                theta = tau*(k+.5)/n
                points.append(p + a*(r[3]*cos(theta)) + b*(r[-1]*sin(theta)))
                if i:
                    u, v = (i-1)*n+k, (i-1)*n+(k+1)%n
                    faces.append((u,v,v+n,u+n))
        faces.extend((list(reversed(range(n))),list(range(len(points)-n,len(points)))))
        self.mesh(name, finish, points, faces)

    def oval(self, name, finish, p, radii, n=7):
        x,y,z = p
        w,d,h = radii
        self.sweep(name,finish,[(x,y,z+h*t,w*k,d*k) for t,k in
                               ((-1,.4),(-.4,.95),(.36,1),(1,.44))],n)

    def fang(self, name, finish, p, q, r, n=5):
        self.sweep(name,finish,[(*p,r),(*q,.012)],n)

    def eye(self, s, x, y, z, w):
        self.oval("Orbit","black",(s*x,y,z),(w*1.25,w*.74,w*.91),6)
        self.oval("Gaze","eye",(s*(x+w*.16),y-w*.36,z+.012),(w,w*.65,w*.6),6)
        self.oval("Slit","black",(s*(x+w*.24),y-w*.94,z+.02),(w*.17,.032,w*.48),5)


def drake(m):
    m.joint("Body",(0,0,0))
    m.sweep("Keel","scale",[(0,1.28,1.08,.33,.32),(0,.72,1.21,.68,.66),
            (0,.05,1.3,.89,.81),(0,-.44,1.44,.78,.75),(0,-.89,1.85,.49,.46),
            (0,-1.18,2,.41,.37)],10)
    for i in range(4):
        h=1.08+.197*i
        y=-.89-.115*i
        m.oval("Breast scale","gold",(0,y,h),(.54-i*.068,.14,.174),7)
    for i in range(4):
        y=-.46+.42*i
        z=2.05-.105*i
        m.fang("Dorsal barb","team",(0,y,z-.19),(0,y+.25,z+.42-.073*i),.22)

    m.joint("Tail",(0,.89,1.1))
    m.sweep("Rudder","scale",[(0,.83,1.15,.455),(.14,1.46,.9,.36),(.45,2.08,.72,.28),
            (.52,2.66,.71,.18),(.26,3.22,.91,.083),(-.08,3.44,1.13,.033)],8)
    for s in (-1,1):
        m.fang("Tail fin","team",(.36,3.01,.82),(.04+s*.42,3.56,1.22),.14)
    m.joint("Head",(0,-1.05,2))
    m.sweep("Snout","team",[(0,-.85,2.05,.34,.29),(0,-1.28,2.1,.63,.5),
            (0,-1.63,2.08,.52,.38),(0,-1.98,1.95,.34,.2),(0,-2.27,1.98,.37,.175),
            (0,-2.38,1.98,.27,.12)],8)
    m.oval("Palate","black",(0,-1.84,1.8),(.36,.51,.088),7)
    for s in (-1,1):
        m.eye(s,.395,-1.68,2.14,.14)
        m.sweep("Brow","gold",[(s*.17,-1.89,2.18,.065),(s*.44,-1.61,2.36,.145),
                (s*.74,-1.26,2.43,.036)])
        m.sweep("Antler","bone",[(s*.36,-1.32,2.29,.21),(s*.61,-.91,2.52,.156),
                (s*.68,-.58,2.52,.088),(s*.85,-.27,2.74,.014)])
        m.fang("Gill","team",(s*.36,-1.4,1.97),(s*.87,-.76,1.72),.175)
        m.oval("Nostril","black",(s*.174,-2.23,2.12),(.081,.092,.053),5)
        for j in range(3):
            x,y=s*(.32-.023*j),-1.78-.193*j
            m.fang("Fang","bone",(x,y,1.865),(x*.98,y-.03,1.62-.043*j),.075)
    m.joint("Jaw",(0,-1.34,1.82))
    m.sweep("Chin","scale",[(0,-1.29,1.84,.41,.24),(0,-1.73,1.59,.354,.155),
            (0,-2.19,1.48,.282,.11),(0,-2.33,1.51,.22,.09)],8)
    for s in (-1,1):
        m.fang("Tusk","bone",(s*.19,-2.21,1.55),(s*.205,-2.29,1.75),.076)
    for s in (-1,1):
        side='L' if s<0 else 'R'
        m.joint("Leg"+side,(s*.5,.51,1.22))
        m.sweep("Haunch","scale",[(s*.49,.52,1.32,.36),(s*.76,.17,.86,.322),
                (s*.72,.57,.37,.171),(s*.74,.33,.14,.164)],7)
        m.oval("Heel","team",(s*.74,.25,.14),(.316,.36,.14),6)
        for j in (-1,0,1):
            m.fang("Talon","bone",(s*.74+j*.155,.1,.12),(s*.74+j*.25,-.31,.036),.105)
        m.joint("Wing"+side,(s*.58,-.28,1.63))
        def pt(x,y,z):
            return (s*x,y,z)
        wrist=pt(1.91,-.89,2.42)
        m.sweep("Wing spar","team",[(*pt(.51,-.28,1.64),.27),(*pt(1.17,.12,1.79),.185),
                (*wrist,.176),(*pt(2.78,-.41,2.24),.12),(*pt(3.58,.6,1.58),.026)],7)
        m.fang("Thumb","bone",wrist,pt(2,-1.26,2.7),.135)
        rim=[pt(2.78,-.41,2.24),pt(3.58,.6,1.58),pt(2.97,.68,1.55),pt(2.8,1.79,1.21),
             pt(2.05,1.36,1.25),pt(1.51,2.04,.91),pt(1.07,1.25,1.09),pt(.55,.91,1.03),
             pt(.51,-.28,1.64),pt(1.17,.12,1.79)]
        for i in (3,5,7):
            m.sweep("Finger","gold",[(*wrist,.099),(*rim[i],.033)],5)
        # Fold each bay under the spar and return along its underside.
        for i in range(len(rim)-1):
            pts=[wrist,rim[i],rim[i+1]]
            a,b,c=map(Vector,pts)
            if (b-a).cross(c-a).z<0: pts[1],pts[2]=pts[2],pts[1]
            underside=[(x,y,z-.044) for x,y,z in pts]
            m.mesh("Sail","team" if i not in (2,4,6) else "leather",pts+underside,
                   [(0,1,2),(5,4,3),(0,3,4,1),(1,4,5,2),(2,5,3,0)])

def collector(m):
    m.joint("Body",(0,0,0))
    m.oval("Undershell","slate",(0,.12,1.08),(1.31,1.31,.85),10)
    m.sweep("Bastion","team",[(0,.19,1.21,1.24,1.36),(0,.21,1.53,1.42,1.44),
            (0,.27,1.99,1.18,1.19),(0,.33,2.33,.84,.91),(0,.38,2.47,.34,.51)],10)
    m.sweep("Gunwale","gold",[(0,.19,1.32,1.38,1.45),(0,.19,1.44,1.45,1.49),
            (0,.19,1.52,1.42,1.46)],10)
    m.sweep("Bridge arch","ornate",[(0,1.55,1.42,.17),(0,1.29,1.99,.175),
            (0,.92,2.32,.165),(0,.39,2.49,.15),(0,-.3,2.29,.16),(0,-.71,1.99,.18)],6)
    for s in (-1,1):
        for i in range(3):
            y=-.45+i*.68
            m.sweep("Crenellation","steel",[(s*.95,y,1.65,.19,.26),
                    (s*.93,y,1.98,.258,.315),(s*.96,y,2.18,.21,.27)],5)
            m.fang("Roof rivet","gold",(s*.96,y,2.16),(s*1.04,y,2.31),.135)
        m.sweep("Belfry","team",[(s*.61,.57,2.04,.224),(s*.61,.58,2.46,.235),
                (s*.61,.58,2.61,.294)],7)
        m.sweep("Bell rim","gold",[(s*.61,.58,2.56,.32),(s*.61,.58,2.66,.32)],7)
        m.oval("Beacon","gem",(s*.61,.58,2.66),(.216,.216,.135),6)
    m.joint("Head",(0,-.83,1.32))
    m.oval("Gatehouse","steel",(0,-1.07,1.37),(.78,.55,.72),8)
    m.oval("Portcullis","black",(0,-1.5,1.26),(.59,.225,.392),7)
    m.sweep("Keystone","ornate",[(0,-1.63,1.27,.044),(0,-1.65,1.72,.17),
            (0,-1.38,1.995,.18),(0,-.93,2.06,.135)],6)
    for s in (-1,1):
        m.eye(s,.344,-1.53,1.55,.182)
        m.sweep("Lintel","gold",[(s*.045,-1.63,1.61,.088),(s*.42,-1.54,1.779,.164),
                (s*.72,-1.25,1.89,.109)],5)
        m.sweep("Tusk","bone",[(s*.546,-1.31,1.24,.15),(s*.675,-1.59,1.017,.125),
                (s*.748,-1.84,1.19,.068),(s*.724,-1.9,1.41,.016)],6)
    for j in range(-2,3):
        m.fang("Grille","silver",(j*.154,-1.68,1.386),(j*.154,-1.734,1.007),.082)
    m.joint("Jaw",(0,-1.2,1.12))
    m.sweep("Drawbridge","team",[(0,-1.18,.963,.55,.199),(0,-1.46,.841,.59,.155),
            (0,-1.77,.831,.422,.097)],6)
    for s in (-1,1):
        m.fang("Hinge pin","gold",(s*.38,-1.676,.836),(s*.464,-1.74,1.122),.116)
    for s in (-1,1):
        side='L' if s<0 else 'R'
        m.joint("Leg"+side,(s*.875,.33,1.11))
        for i in range(3):
            y=-.445+i*.747
            x=1.31 if i!=1 else 1.62
            m.sweep("Skitter","steel",[(s*.79,y,1.06,.255),(s*x,y,.839,.249),
                    (s*(x+.21),y+(i-1)*.14,.253,.145)],6)
            m.oval("Knee plate","team",(s*x,y,.86),(.322,.292,.261),6)
            m.sweep("Hoof","gold",[(s*(x+.199),y+(i-1)*.14,.383,.182),
                    (s*(x+.27),y+(i-1)*.27,.098,.12),(s*(x+.27),y+(i-1)*.27,0,.083)],5)
        m.joint("Arm"+side,(s*.984,-.586,1.32))
        m.sweep("Shackle","slate",[(s*.832,-.484,1.29,.354),(s*1.51,-.692,1.033,.345),
                (s*1.54,-1.36,1.12,.318)],7)
        m.sweep("Manacle","gold",[(s*1.54,-.88,1.053,.416),(s*1.54,-1.04,1.08,.442)],8)
        m.oval("Claw","team",(s*1.5,-1.417,1.104),(.614,.594,.534),8)
        m.sweep("Toll seal","ornate",[(s*1.5,-1.476,1.51,.322),(s*1.5,-1.476,1.637,.343)],8)
        m.oval("Seal jewel","gem",(s*1.5,-1.476,1.634),(.207,.207,.083),6)
        for d in (-1,1):
            m.sweep("Shear","silver",[(s*1.5+d*.22,-1.652,1.14,.287),
                    (s*1.5+d*.323,-2.035,1.214,.218),(s*1.5+d*.163,-2.37,1.337,.129),
                    (s*1.5+d*.063,-2.45,1.481,.019)],6)


def dredge(m):
    m.joint("Body",(0,0,0))
    m.sweep("Leviathan","scale",[(0,.33,.0,1.15,.91),(0,.33,.42,1.29,1.09),
            (-.19,.45,.96,1.04,.86),(-.266,.44,1.52,.874,.692),(-.106,.26,2.02,.731,.737),
            (0,-.09,2.45,.717,.689),(0,-.56,2.83,.672,.713)],10)
    for i in range(5):
        h=.484+.317*i
        m.oval("Ventral plate","team",(-.162*sin(i*.72),-.664+.31*sin(i*.8),h),
               (.838-i*.079,.205,.257),7)
    for i in range(4):
        m.fang("Crest spine","team",(-.16,1.02-i*.103,.876+.32*i),
               (-.176,1.81-i*.113,1.32+.376*i),.229)
    for s in (-1,1):
        for j in (0,1):
            m.sweep("Barbel","team",[(s*.689,-.173,.34,.241),(s*(1.14+j*.23),-.726,.29,.219),
                (s*(1.57-j*.314),-1.207-j*.367,.206,.136),(s*(1.39-j*.521),-1.61-j*.352,.361,.072),
                (s*(1.29-j*.539),-1.55-j*.37,.667,.021)],6)

    m.joint("Tail",(0,.89,.543))
    m.sweep("Coil","team",[(0,.72,.624,.632),(.451,1.241,.566,.514),(.457,1.927,.459,.41),
            (-.384,2.351,.364,.294),(-1.316,2.151,.353,.23),(-1.706,1.51,.507,.132),
            (-1.588,1.357,.872,.041)],7)
    m.fang("Stinger","bone",(-1.667,1.42,.662),(-1.52,1.431,1.209),.149)
    m.joint("Head",(0,-.399,2.575))
    m.oval("Skull","team",(0,-.674,2.715),(1.028,.855,.723),9)
    m.sweep("Upper lip","scale",[(0,-.968,2.635,.922,.354),(0,-1.452,2.615,.817,.287),
            (0,-1.75,2.558,.53,.163)],8)
    m.oval("Chasm","black",(0,-1.285,2.256),(.819,.479,.45),8)
    m.oval("Gullet","lava",(0,-1.663,2.196),(.468,.14,.171),7)
    for s in (-1,1):
        m.eye(s,.621,-1.322,2.873,.191)
        m.sweep("Hood","ornate",[(s*.285,-1.535,2.948,.094),(s*.734,-1.212,3.091,.165),
                (s*1.132,-.753,3.19,.055)],5)
        for i in range(3):
            m.fang("Gill raker","team",(s*.71,-.77,2.969-i*.292),
                   (s*(1.468-.109*i),-.163,3.349-i*.467),.245)
        m.sweep("Whisker","gold",[(s*.716,-1.343,2.39,.084),(s*1.193,-1.548,2.104,.059),
                (s*1.322,-1.721,1.766,.034),(s*1.176,-1.728,1.582,.018)],5)
    for j in range(-3,4):
        i=abs(j)
        m.fang("Hook tooth","bone",(j*.206,-1.746+i*i*.021,2.495),
               (j*.191,-1.891+i*i*.023,2.212-.071*(i==2)),.099)
    m.sweep("Coronet","ornate",[(0,-.647,3.129,.697,.683),(0,-.647,3.336,.784,.746),
            (0,-.647,3.399,.834,.798)],10)
    for i in range(9):
        t=tau*i/9
        p,q=sin(t),-cos(t)
        m.sweep("Crown tine","gold",[(.632*p,-.647+.601*q,3.304,.198),
            (.766*p,-.647+.727*q,3.603,.129),(.88*p,-.647+.813*q,3.777+.073*cos(3*t),.025)],5)
    m.oval("Crown jewel","gem",(0,-1.411,3.437),(.172,.149,.213),6)
    m.joint("Jaw",(0,-.99,2.263))
    m.sweep("Mandible","team",[(0,-.96,2.1,.777,.314),(0,-1.477,1.894,.796,.23),
            (0,-1.832,1.864,.555,.125)],8)
    for j in range(-2,3):
        m.fang("Pike tooth","bone",(j*.245,-1.764,1.96),
               (j*.216,-1.825,2.159+.036*abs(j)),.095)
    for s in (-1,1):
        m.joint("Arm"+('L' if s<0 else 'R'),(s*.79,.231,.874))
        m.sweep("Scourge","team",[(s*.593,.183,.816,.441),(s*1.317,.464,1.047,.381),
                (s*1.941,.273,1.277,.333),(s*2.169,-.136,1.868,.264),
                (s*2.047,-.264,2.564,.226),(s*1.821,-.083,2.809,.165),
                (s*1.613,-.115,2.754,.117)],8)
        m.sweep("Band","gold",[(s*2.142,-.024,1.735,.316),(s*2.177,-.157,1.92,.306)],7)
        for j in range(3):
            m.fang("Saw","bone",(s*(1.942+.18*sin(j*1.7)),.18-.184*j,1.42+.45*j),
                   (s*(2.566+.076*sin(j*1.7)),.173-.214*j,1.633+.52*j),.163)
        m.oval("Lantern","black",(s*1.705,-.202,2.713),(.285,.286,.281),7)
        m.oval("Lure","eye",(s*1.705,-.352,2.725),(.221,.202,.201),7)


def build(role):
    model = Sculpt(role)
    {"Kite":drake,"Toll":collector,"Crown":dredge}[role](model)
    return model.pivots

