# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/camp_sculpt.py
#  Description: Sculpt the High Street drain crab, fly agaric and kiln ogre for the wildlife bake.
# ======================================================================================================================

import bpy
from math import sin, cos, tau
from mathutils import Vector


class Sculpt:
    def __init__(self, role, head, jaw, arms, legs):
        self.role=role
        self.pivots={'Body':(0,0,0),'Head':head,'Jaw':jaw}
        for side,s in [('L',-1),('R',1)]:
            for label,p in [('Arm',arms),('Leg',legs)]:
                self.pivots[label+side]=(s*p[0],p[1],p[2])

    def rings(self, joint, finish, name, rings):
        n=len(rings[0])
        vertices=sum(rings,[])
        faces=[tuple(reversed(range(n))),tuple(range(len(vertices)-n,len(vertices)))]
        for i in range(n,len(vertices),n):
            for k in range(n):
                a,b=i+k,i+(k+1)%n
                faces.append((a-n,b-n,b,a))
        mesh=bpy.data.meshes.new(self.role+' '+name)
        mesh.from_pydata(vertices,[],faces)
        mesh.update()
        ob=bpy.data.objects.new(mesh.name,mesh)
        ob['joint'],ob['finish']=joint,finish
        bpy.context.scene.collection.objects.link(ob)

    def loft(self, joint, finish, name, rows, n=8):
        angles=[tau*(i+.5)/n for i in range(n)]
        self.rings(joint,finish,name,[[(x+w*cos(t),y+d*sin(t),z) for t in angles] for x,y,z,w,d in rows])

    def bulb(self, joint, finish, name, centre, size, n=7):
        x,y,z=centre
        w,d,h=size
        self.loft(joint,finish,name,[(x,y,z+h*a,w*b,d*b) for a,b in
                                     [(-1,.45),(-.25,1),(.42,.93),(1,.38)]],n)

    def rod(self, joint, finish, name, a,b,r,t,n=6):
        a,b=Vector(a),Vector(b)
        axis=(b-a).normalized()
        u=axis.orthogonal().normalized()
        v=axis.cross(u)
        radial=[u*cos(tau*i/n)+v*sin(tau*i/n) for i in range(n)]
        self.rings(joint,finish,name,[[p+d*radius for d in radial] for p,radius in [(a,r),(b,t)]])


def crab():
    m=Sculpt('Spring',(0,-.56,1.22),(0,-.92,1.05),(.81,-.33,1.13),(.65,0,.89))
    m.loft('Body','shell','Drowned carapace',[(0,.02,.52,.62,.65),(0,0,.92,1.16,1.03),
            (0,.09,1.48,1.24,1.08),(0,.22,1.91,.86,.86),(0,.24,2.01,.64,.63)],10)
    m.loft('Body','team','Turquoise lip',[(0,.07,1.29,1.24,1.12),(0,.07,1.42,1.33,1.18),
            (0,.07,1.49,1.27,1.14)],10)
    # A stolen municipal drain cover doubles as a breathing grate.
    for finish,z,r in [('steel',2.01,.73),('gold',2.06,.67),('black',2.09,.57)]:
        m.rod('Body',finish,'Drain cover',(0,.22,z-.09),(0,.22,z),r,r,10)
    for i in range(-2,3):
        d=(.58**2-(i*.19)**2)**.5
        m.rod('Body','steel','Slat',(i*.19,.22-d,2.093),(i*.19,.22+d,2.093),.057,.057,5)
    m.bulb('Head','team','Brow shield',(0,-.77,1.35),(.77,.45,.48))
    m.bulb('Jaw','black','Maw',(0,-1.08,1.05),(.55,.23,.23))
    m.bulb('Jaw','shell','Chin',(0,-1.09,.9),(.53,.25,.16))
    for side,s in [('L',-1),('R',1)]:
        leg='Leg'+side
        arm='Arm'+side
        for j in range(3):
            y=j*.57-.45
            x=1.41-.14*abs(j-1)
            m.rod(leg,'shell','Scuttle',(.53*s,y*.66,.78),(s*x,y,.91),.15,.18)
            m.rod(leg,'team','Carpus',(s*x,y,.94),(s*(x+.17),y*1.21,.48),.21,.115)
            m.loft(leg,'bone','Barb',[(s*(x+.09),y*1.33,0,.035,.044),
                (s*(x+.18),y*1.22,.53,.139,.14)],5)
            m.rod('Body','bone','Reef spike',(s*.84,y,1.54),(s*(1.21-.1*j),y+.21,1.88+.21*j),.19,.021)
        m.rod('Head','shell','Eyestalk',(s*.36,-.77,1.45),(s*.57,-.87,2.04),.14,.115)
        m.bulb('Head','black','Socket',(s*.58,-.88,2.06),(.25,.225,.24))
        m.bulb('Head','eye','Lamp',(s*.58,-1.023,2.09),(.183,.14,.159))
        m.rod('Head','gold','Brow',(s*.34,-1.1,2.19),(s*.81,-.98,2.38),.078,.105)
        m.rod('Head','shell','Cheek plate',(s*.21,-1.206,1.305),(s*.529,-1.046,1.521),.077,.134)
        m.rod('Head','gem','Dewlap',(s*.256,-1.268,1.32),(s*.482,-1.161,1.475),.043,.052)
        m.rod('Jaw','bone','Mandible',(s*.32,-1.25,.92),(s*.16,-1.39,1.31),.114,.022)
        m.rod(arm,'steel','Elbow',(.78*s,-.33,1.14),(1.33*s,-.71,1.19),.18,.265)
        m.rod(arm,'gold','Brace',(1.24*s,-.66,1.18),(1.36*s,-.81,1.22),.29,.29,8)
        m.bulb(arm,'team','Pincer',(1.4*s,-1.01,1.39),(.461,.43,.46),8)
        m.loft(arm,'shell','Hook',[(1.5*s,-1.05,1.36,.37,.405),(1.65*s,-1.21,1.86,.26,.29),
            (1.6*s,-1.38,2.26,.171,.172),(1.31*s,-1.51,2.54,.02,.035)],7)
        m.loft(arm,'team','Thumb',[(1.31*s,-1.23,1.34,.28,.23),(1.11*s,-1.39,1.71,.21,.19),
            (1.17*s,-1.55,2.14,.027,.021)],7)
        for j in range(2):
            m.rod(arm,'bone','Serration',(1.614*s,(-1.268-.091*j),1.92+j*.24),(1.285*s,-1.397,1.971+j*.23),.102,.02,6)
    return m.pivots


def agaric():
    m=Sculpt('Cap',(0,-.06,1.47),(0,-.52,1.09),(.51,-.03,1.1),(.29,.04,.6))
    m.loft('Body','bone','Stipe',[(0,0,.31,.4,.32),(0,.09,.52,.7,.59),(0,.08,.83,.61,.52),
            (0,0,1.22,.51,.4),(0,0,1.5,.58,.5)],10)
    m.bulb('Head','bone','Mask',(0,-.07,1.37),(.68,.62,.48),10)
    m.bulb('Jaw','black','Mouth',(0,-.576,1.117),(.36,.135,.186))
    m.bulb('Jaw','team','Chin tuft',(0,-.59,.977),(.329,.15,.1))
    # Scalloped rim, sloping crown and a ring of raised white remnants of the veil.
    m.loft('Head','team','Gills',[(0,0,1.39,.55,.5),(0,.03,1.59,1.4,1.27),
                                   (0,.03,1.68,1.43,1.31)],14)
    m.loft('Head','cap','Parasol',[(0,.03,1.6,1.43,1.32),(0,.03,1.72,1.51,1.4),
            (0,.06,2.08,1.18,1.07),(.07,.08,2.47,.69,.65),(.13,.12,2.63,.25,.25)],14)
    for i in range(14):
        a=tau*i/14
        x,y=cos(a),sin(a)
        m.rod('Head','bone','Pleat',(.51*x,.49*y,1.396),(1.38*x,1.27*y+.03,1.61),.055,.023,4)
    for j,n in enumerate([10,6]):
        for i in range(n):
            a=tau*(i+.33*j)/n
            x,y=cos(a),sin(a)
            r=1.25-.42*j+.06*cos(i*3)
            z=1.93+.4*j-.06*cos(i*3)
            p=Vector((x*r+.06*j,y*(r-.114)+.054,z))
            v=Vector((x,y,1)).normalized()
            w=.159+.053*cos(2*i)
            m.rod('Head','bone','Spot',p-v*.15,p+v*.062,w*1.1,w*.84,7)
    m.bulb('Head','bone','Crown',(.12,.11,2.605),(.31,.27,.094),8)
    for side,s in [('L',-1),('R',1)]:
        leg='Leg'+side
        arm='Arm'+side
        m.bulb(leg,'wood','Foot',(.36*s,-.09,.205),(.325,.433,.205))
        m.rod(leg,'bone','Root',(.35*s,-.03,.21),(.29*s,.04,.57),.17,.21)
        for i in range(3):
            x=(.2+i*.142)*s
            m.rod(leg,'bone','Toenail',(x,-.34,.161),(x,-.61,.051),.093,.026,5)
        m.rod('Head','black','Eye well',(s*.116,-.671,1.31),(s*.516,-.497,1.49),.167,.15,7)
        m.bulb('Head','eye','Spore fire',(s*.305,-.728,1.392),(.119,.109,.103),6)
        m.rod('Jaw','bone','Fang',(s*.19,-.71,1.22),(s*.174,-.726,1.054),.079,.014,5)
        m.rod(arm,'wood','Branch',(.48*s,.02,1.14),(s*.94,-.12,.825),.15,.122)
        m.rod(arm,'leaf','Flared cuff',(.85*s,-.11,.88),(1.15*s,-.37,.754),.14,.297,7)
        m.bulb(arm,'team','Palm',(s*1.15,-.39,.696),(.258,.213,.25))
        for i in range(3):
            x=1+i*.163
            m.loft(arm,'wood','Twisted root',[(s*(x-.1),-.7,.17+.052*i,.035,.031),
                (s*(x+.035),-.547,.35+.054*i,.083,.076),(s*x,-.422,.677,.089,.092)],5)
        for i in range(3):
            m.rod('Body','leaf','Ruff',(s*.21,.12-i*.16,.99),(s*(.98-.21*i),.25-i*.42,.53),.205,.022,5)
    return m.pivots


def ogre():
    m=Sculpt('Furnace',(0,-.35,1.68),(0,-.72,1.54),(.76,-.03,1.52),(.37,.12,.72))
    m.loft('Body','slate','Boiler',[(0,.1,.49,.54,.46),(0,.13,.78,.795,.657),
            (0,.077,1.34,.94,.714),(0,.2,1.77,.936,.71),(0,.25,1.91,.62,.48)],9)
    m.loft('Body','steel','Band',[(0,.12,.65,.816,.67),(0,.113,.83,.849,.682)],10)
    m.rod('Body','steel','Fire door',(0,-.53,1.131),(0,-.667,1.131),.49,.481,10)
    m.rod('Body','lava','Firebox',(0,-.652,1.131),(0,-.702,1.131),.407,.412,10)
    for i in range(-2,3):
        h=(.418**2-(.147*i)**2)**.5
        m.rod('Body','black','Grille',(.147*i,-.714,1.131-h),(.147*i,-.714,1.131+h),.04,.048,5)
    m.loft('Head','stone','Skull',[(0,-.55,1.559,.46,.45),(0,-.57,1.778,.609,.529),
            (0,-.487,2.12,.674,.55),(0,-.421,2.373,.465,.451),(0,-.42,2.44,.287,.313)])
    m.bulb('Jaw','black','Maw',(0,-.886,1.612),(.483,.244,.162))
    m.loft('Jaw','steel','Chin',[(0,-.911,1.342,.242,.2),(0,-.923,1.447,.48,.27),
           (0,-.928,1.596,.518,.322)],8)
    m.loft('Head','steel','Face guard',[(0,-1.07,1.744,.21,.165),(0,-1,1.866,.18,.17),
           (0,-.969,2.157,.111,.133)],5)
    m.rod('Head','gem','Keystone',(0,-.978,2.161),(0,-.928,2.359),.121,.04)
    for side,s in [('L',-1),('R',1)]:
        leg='Leg'+side
        arm='Arm'+side
        m.loft('Body','steel','Chimney',[(s*.48,.457,1.626,.269,.255),(s*.584,.557,2.325,.238,.238),
               (s*.594,.606,2.498,.264,.264)],7)
        m.loft('Body','gold','Stack rim',[(s*.593,.606,2.416,.319,.319),(s*.603,.611,2.537,.319,.319)],7)
        m.loft('Body','lava','Embers',[(s*.603,.611,2.53,.219,.219),(s*.603,.611,2.554,.219,.219)],7)
        m.rod('Head','black','Socket',(s*.122,-1,1.879),(s*.52,-.872,2.005),.152,.14)
        m.rod('Head','eye','Flare',(s*.143,-1.098,1.886),(s*.463,-.979,1.979),.067,.09)
        m.rod('Head','slate','Brow',(s*.062,-1.066,1.98),(s*.61,-.86,2.174),.1,.148,5)
        m.loft('Head','bone','Horn',[(s*.394,-.411,1.99,.19,.172),(s*.747,-.387,2.196,.172,.148),
             (s*.939,-.432,2.466,.09,.078),(s*.937,-.539,2.717,.018,.014)],7)
        m.rod('Jaw','bone','Tusk',(s*.33,-1.135,1.443),(s*.459,-1.222,1.884),.112,.019)
        m.loft(leg,'slate','Shin',[(s*.45,0,.13,.283,.331),(s*.479,0,.54,.365,.397),
             (s*.372,.11,.882,.357,.383)])
        m.loft(leg,'stone','Heel',[(s*.489,-.125,0,.403,.524),(s*.489,-.155,.192,.429,.573),
             (s*.492,-.064,.337,.341,.448)],7)
        m.rod(leg,'team','Cinder seam',(s*.479,0,.387),(s*.479,0,.449),.42,.424,8)
        m.bulb(arm,'lava','Shoulder',(s*.95,0,1.658),(.46,.49,.467))
        m.loft(arm,'stone','Mantle',[(s*.95,.01,1.528,.49,.56),(s*1.03,.02,1.741,.566,.629),
               (s*1.02,.05,2.009,.463,.493),(s*.964,.04,2.149,.194,.265)],7)
        m.rod(arm,'slate','Upper arm',(s*.94,0,1.549),(s*1.312,-.069,1.016),.36,.31,7)
        m.rod(arm,'team','Elbow',(s*1.268,-.064,1.078),(s*1.35,-.23,.95),.371,.357)
        m.rod(arm,'steel','Brace',(s*1.32,-.168,1),(s*1.366,-.56,.857),.376,.486,8)
        m.rod(arm,'gold','Collar',(s*1.367,-.476,.888),(s*1.367,-.58,.85),.518,.495,8)
        m.bulb(arm,'slate','Hammer fist',(s*1.375,-.704,.783),(.518,.39,.423))
        for i in range(3):
            x=s*(1.091+i*.27)
            m.rod(arm,'stone','Knuckle',(x,-1.01,.557),(x,-1.025,1.004),.138,.154)
        m.bulb(arm,'stone','Thumb',(s*.997,-.813,.82),(.141,.225,.229),5)
    return m.pivots


def build(role):
    return {'Spring':crab,'Cap':agaric,'Furnace':ogre}[role]()

