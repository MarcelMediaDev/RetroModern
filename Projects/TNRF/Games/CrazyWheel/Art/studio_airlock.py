# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_airlock.py
#  Description: Build the flared Blast Off marquee, split observation port and folded launch gallery in the studio.
# ======================================================================================================================

from math import cos, sin, pi, tau

import bpy

from blast_hub import DIES
from studio_scenery import EAST, GATE, HEIGHT, FRONT
from study import enamel


# Front elevation coordinates. U increases to the viewer's right, depth
# increases towards the studio. The right return folds at the wall corner.
def _wall(u,z,d):
    return EAST-d, GATE-u, z


def _return(u,z,d):
    return EAST-u, FRONT+d, z


def _arc(x,z,r,start=0,end=tau,n=48):
    return [(x+r*cos(start+(end-start)*i/n),z+r*sin(start+(end-start)*i/n)) for i in range(n+1)]


class _Casting:
    def __init__(self, group, name, paint, parent=None, project=_wall):
        self.group, self.name, self.paint = group, name, paint
        self.parent, self.project = parent, project
        self.points, self.faces, self.colours = {}, [], []

    def face(self, colour, *corners):
        face=tuple(dict.fromkeys(self.points.setdefault(self.project(*p),len(self.points)) for p in corners))
        if len(face)<3:
            return
        self.faces.append(face)
        self.colours.append(colour)

    def sheet(self, points, depth, colour, wall=None, back=0):
        # Convex applique, with a rolled-off edge behind the front face.
        if sum(a*d-b*c for (a,b),(c,d) in zip(points,points[1:]+points[:1]))<0:
            points=points[::-1]
        self.face(colour,*[(x,y,depth) for x,y in points])
        if wall:
            for a,b in zip(points,points[1:]+points[:1]):
                self.face(wall,(*a,back),(*b,back),(*b,depth),(*a,depth))

    def rim(self, path, profile):
        # Each station supplies the direction of increasing radius.
        # The turned profile alternates gilded bevels and inset enamel.
        for (x,y,u,v),(a,b,c,d) in zip(path,path[1:]):
            for (r,h,colour),(s,k,_) in zip(profile,profile[1:]):
                self.face(colour,(x+r*u,y+r*v,h),(x+s*u,y+s*v,k),
                          (a+s*c,b+s*d,k),(a+r*c,b+r*d,h))

    def lamp(self,x,z,r,depth):
        ring=_arc(x,z,r,0,tau,10)[:-1]
        core=_arc(x,z,r*.71,0,tau,10)[:-1]
        self.sheet(ring,depth,'bronze')
        self.sheet(core,depth+.007,'lamp','cream',depth)

    def star(self,x,z,r,depth):
        for i in range(4):
            a=i*pi/2
            def p(u,v):
                return x+r*(u*cos(a)-v*sin(a)), z+r*(u*sin(a)+v*cos(a)), depth
            self.face('cream',p(0,0),p(.18,-.18),p(.8 if i%2==0 else 1,0),p(.18,.18))

    def finish(self):
        name="Airlock | "+self.name
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(list(self.points),[],self.faces)
        slots={}
        for poly,key in zip(mesh.polygons,self.colours):
            if key not in slots:
                slots[key]=len(slots)
                mesh.materials.append(self.paint[key])
            poly.material_index=slots[key]
        mesh.update()
        obj=bpy.data.objects.new(name,mesh)
        self.group.objects.link(obj)
        obj.parent=self.parent
        return mesh


def _round(x,z,r,start=0,end=tau,n=48):
    return [(a,b,(a-x)/r,(b-z)/r) for a,b in _arc(x,z,r,start,end,n)]


def _leaf(group,paint,pivot,sign):
    # All hardware travels with the two existing 83 cm sliders. The
    # foremost lip clears the back of the 12 cm studio jamb by 12 mm.
    name=pivot.name.split()[-1]
    def local(u,z,d):
        return -d,-u,z

    edge=.003
    panel=_Casting(group,name+" mirror",paint,pivot,local)
    def slab(out,a,b,low,high,d,colour):
        out.sheet([(a*sign,low),(b*sign,low),(b*sign,high),(a*sign,high)],d,colour)

    slab(panel,edge,.977,.019,2.735,.026,'navy')
    slab(panel,edge,.026,.026,2.689,.045,'gold')
    slab(panel,.027,.035,.03,2.685,.047,'cream')
    slab(panel,.70,.724,.03,2.71,.048,'gold')
    slab(panel,.731,.739,.03,2.71,.049,'cream')
    for z in (.066,.185,2.337):
        slab(panel,.035,.697,z,z+.054,.045,'gold')
        slab(panel,.035,.697,z+.044,z+.054,.046,'cream')

    field=_Casting(group,name+" starburst",paint,pivot,local)
    slab(field,.035,.70,.24,2.337,.036,'ink')
    mesh=field.finish()
    layer=mesh.uv_layers.new(name="Fireworks")
    for i,loop in enumerate(mesh.loops):
        v=mesh.vertices[loop.vertex_index].co
        layer.uv[i].vector=(.5+v.y/2,v.z/2.8)

    # The horizon and bezel meet at the centre seam. Neither half spans
    # the other leaf, even when the controller slides the pair apart.
    z=1.30
    start=-pi/2 if sign==1 else pi/2
    path=_round(sign*edge,z,.485,start,start+pi,40)
    panel.sheet([(x,y) for x,y,_,_ in path],.049,'navy')
    panel.rim(path,[(-.074,.050,'aqua'),(-.061,.052,'royal'),(-.042,.053,'gold'),
                    (-.032,.066,'cream'),(-.023,.072,'bronze'),(.018,.073,'gold'),
                    (.031,.077,'leaf'),(.038,.079,'gold'),(.052,.064,'bronze'),(.063,.038,None)])
    for j in range(12):
        angle=start+pi*(j+.5)/12
        panel.lamp(sign*edge+.482*cos(angle),z+.482*sin(angle),.018,.076)
    for j in range(3):
        radius=.68+.22*j
        x=sign*edge
        centre=z-.147-.044*j-radius
        end=pi/2-sign*.344/radius
        points=_arc(x,centre,radius,min(pi/2,end),max(pi/2,end),16)
        panel.sheet(points+[(sign*.344,z-.304),(x,z-.304)][::-sign],.052+j*.002,
                    ('aqua','royal','navy')[j])
    for x,y,k in ((.213,.148,.039),(.249,-.011,.018),(.309,.090,.014)):
        panel.star(sign*x,z+y,k,.061)
    for half in (-1,1):
        panel.sheet([(sign*edge,z+half*.288),(sign*.064,z+half*.061),
                     (sign*.19,z),(sign*edge,z)],.064,'cream' if sign==half else 'gold')
    for up in (-1,1):
        for i in range(3):
            y=z+up*(.615+.10*i)
            panel.sheet([(sign*.063,y),(sign*.063,y+up*.033),(sign*.56,y+up*.165),
                         (sign*.56,y+up*.148)],.053,'leaf' if i==0 else 'gold')
    panel.finish()


def _arch(out):
    # Back the spandrels all the way into the square opening. The moving
    # leaves are behind this return, even at the crown of the circular port.
    for side in (-1,1):
        out.sheet([(side*.83,2.10),(side*1.13,2.10),(side*1.13,2.77),
                   (side*.45,2.77),(side*.45,2.46)],.006,'royal')
    rail=[(.82,.012,1,0)]+_round(.437,2.068,.383,0,pi/2,20)
    rail+=[(-x,y,-u,v) for x,y,u,v in reversed(rail)]
    out.rim(rail,[(-.026,-.121,'navy'),(-.026,.071,'gold'),(-.021,.103,'leaf'),
                  (.004,.122,'cream'),(.025,.120,'gold'),(.046,.089,'bronze'),(.057,.077,'navy'),
                  (.163,.077,'bronze'),(.176,.091,'gold'),(.19,.12,'leaf'),(.211,.122,'gold'),
                  (.241,.089,'bronze'),(.263,.061,'royal'),(.312,.054,'leaf'),(.324,.077,'gold'),
                  (.347,.063,'bronze'),(.362,.01,None)])
    for s in (-1,1):
        for i in range(16):
            out.lamp(s*.93,.091+.128*i,.043,.086)
        for i in range(6):
            a=(i+.5)*pi/12
            out.lamp(s*(.437+.493*cos(a)),2.068+.493*sin(a),.043,.086)
        for x in (.124,.248,.372):
            out.lamp(x*s,2.561,.043,.086)
    out.lamp(0,2.561,.043,.086)


def _letters(out):
    # Cut the same letterforms as the wheel badge. A single line sits
    # above the doorway so every letter stays clear of the presenter's head.
    def advance(char):
        return 40 if char==' ' else max(x for x,y in DIES[char][0])+12
    text="BLAST OFF"
    cursor=-(sum(map(advance,text))-12)/2
    for char in text:
        if char!=' ':
            paths=DIES[char]
            def point(x,y,d):
                return (cursor+x+(50-y)*.23)*.00291,3.063+(50-y)*.00358,d
            edges=[(a,b) for path in paths for a,b in zip(path,path[1:]+path[:1])]
            levels=sorted({y for path in paths for x,y in path})
            for low,high in zip(levels,levels[1:]):
                spans=[]
                for (a,b),(c,d) in edges:
                    if min(b,d)<=low and max(b,d)>=high:
                        k=(c-a)/(d-b)
                        spans.append((a+(low-b)*k,a+(high-b)*k))
                spans.sort(key=sum)
                for (a,b),(c,d) in zip(spans[::2],spans[1::2]):
                    out.face('cream' if cursor<100 else 'leaf',
                             point(a,low,.249),point(b,high,.249),point(d,high,.249),point(c,low,.249))
            for (a,b),(c,d) in edges:
                out.face('bronze',point(a,b,.249),point(c,d,.249),point(c,d+9,.198),point(a,b+9,.198))
        cursor+=advance(char)


def _badge(out):
    # The retro finned rocket is a turned casting crossing a round star field.
    out.sheet(_arc(0,3.591,.575,0,tau,72)[:-1],.094,'navy')
    out.rim(_round(0,3.591,.575,0,tau,72),
            [(-.056,.098,'aqua'),(-.044,.101,'royal'),(-.022,.101,'gold'),
             (-.012,.12,'cream'),(.004,.124,'gold'),(.036,.083,'bronze'),(.045,.02,None)])
    def local(x,y,d):
        return .932*x-.362*y,3.71+.362*x+.932*y,d
    def fin(path,h,colour):
        out.sheet([local(x,y,0)[:2] for x,y in path],h,colour,'bronze',.116)
    for s in (-1,1):
        fin([(-.231,s*.036),(-.341,s*.208),(-.171,s*.191),(.025,s*.048)],.123,'red')
    fin([(-.315,-.042),(-.65,.067),(-.311,.075)],.138,'leaf')
    fin([(-.325,-.019),(-.465,.039),(-.325,.049)],.141,'lamp')
    profile=[(-.326,.078,'gold'),(-.277,.069,'ivory'),(-.157,.113,'ivory'),
             (.001,.131,'ivory'),(.118,.116,'red'),(.22,.092,'red'),(.315,.049,'red'),(.388,.003,'red')]
    for (x,r,m),(v,w,_) in zip(profile,profile[1:]):
        for i in range(16):
            a,b=pi*i/16,pi*(i+1)/16
            out.face(m,local(x,r*cos(b),.145+r*sin(b)),local(v,w*cos(b),.145+w*sin(b)),
                     local(v,w*cos(a),.145+w*sin(a)),local(x,r*cos(a),.145+r*sin(a)))
    fin([(-.332,0),(-.18,-.04),(-.077,0),(-.19,.028)],.276,'red')
    for radius,depth,col in ((.085,.28,'gold'),(.066,.285,'navy'),(.049,.29,'aqua')):
        out.sheet(_arc(.024,3.72,radius,0,tau,24)[:-1],depth,col,'bronze',depth-.009)
    out.star(-.002,3.741,.019,.295)
    for x,y,r in ((-.24,3.953,.059),(-.35,3.827,.025),(.306,3.571,.069),(.41,3.681,.026)):
        out.star(x,y,r,.117)


def _marquee(out):
    # Nested elongated plaques flare out into the brass flights.
    for h,w,d,col in ((.352,1.509,.146,'bronze'),(.331,1.491,.166,'gold'),
                      (.31,1.465,.173,'leaf'),(.289,1.44,.181,'royal'),
                      (.252,1.39,.193,'gold'),(.242,1.375,.204,'navy')):
        path=_arc(w-h,3.063,h,-pi/2,pi/2,20)+_arc(-w+h,3.063,h,pi/2,3*pi/2,20)
        out.sheet(path,d,col,'bronze',d-.022 if d>.15 else .034)
    for s in (-1,1):
        out.star(1.233*s,3.063,.072,.216)
        for j in range(3):
            z=3.426+.108*j
            out.sheet([(s*.389,z),(s*1.424,z+.176),(s*1.498,z+.251),
                       (s*.401,z+.084)],.081,'leaf' if j==1 else 'gold','bronze',.014)
    _badge(out)
    _letters(out)


def _fins(out,corner):
    # Scalloped channels follow the crown and sweep up on both sides.
    # The front return picks up the illuminated flights around the corner.
    for side in (-1,1):
        for i in range(4):
            x=1.209+.156*i
            c=['claret','berry','claret','berry'][i]
            path=[(side*x,.016,side,0),(side*x,1.21,side,0)]
            for j in range(1,21):
                t=j/20
                path.append((side*(x-.468*t*t),1.21+1.716*t,side,0))
            out.rim(path[::side],[(0,.018,'bronze'),(.016,.043,'leaf'),(.028,.047,'gold'),
                          (.046,.024,c),(.156,.018,None)])
            for j in range(15):
                y=.131+j*.159
                t=max(0,(y-1.21)/1.716)
                out.lamp(side*(x+.023-.468*t*t),y,.015,.048)
        for i in range(8):
            a=.41+i*.149
            start=(side*.60*cos(a),3.591+.57*sin(a))
            reach=min(1.838/cos(a),(HEIGHT-3.591)/sin(a))
            end=(side*reach*cos(a),3.591+reach*sin(a))
            x,z=start
            X,Z=end
            dx,dy=side*sin(a),-cos(a)
            out.sheet([(x,z),(X,Z),(X+.021*dx,Z+.021*dy),(x+.007*dx,z+.007*dy)],.036,'gold')
    for j in range(7):
        path=[]
        for i in range(31):
            t=i/30
            path.append((1.4*t,.37+j*.53+.534*t*t,0,1))
        corner.rim(path[::-1],[(-.014,.014,'gold'),(-.006,.026,'leaf'),(.006,.026,'gold'),
                         (.014,.014,'berry' if j%2 else 'claret'),(.516,.014,None)])
        for p in path[1::4]:
            corner.lamp(*p[:2],.015,.028)


def build(scene):
    group=scene.collection.children['07   Blast Off   |   airlock and screen']
    old=scene.objects['Airlock | Arch']
    for obj in list(group.objects):
        if obj.parent==old and 'Sill track' not in obj.name and 'Raised sill' not in obj.name:
            bpy.data.objects.remove(obj,do_unlink=True)
    names={'ink':'Fireworks','bronze':'Bronze','gold':'Gold','cream':'Ivory','lamp':'Glass',
           'leaf':'Champagne','red':'Button'}
    paint={key:bpy.data.materials['Launch | '+name] for key,name in names.items()}
    paint.update(navy=enamel('Flight | Midnight','081B40',.22,.29,.23),
                 royal=enamel('Flight | Cobalt','194779',.40,.21,.32),
                 aqua=enamel('Flight | Horizon','36CEF9',.15,.23,1.04),
                 ivory=enamel('Flight | Porcelain','FFFAE6',.27,.31,.56),
                 claret=bpy.data.materials['Set | Claret'],
                 berry=bpy.data.materials['Set | Dark raspberry'])
    for sign,name in ((1,'Front'),(-1,'Back')):
        pivot=scene.objects['Airlock | '+name]
        for child in list(pivot.children):
            bpy.data.objects.remove(child,do_unlink=True)
        _leaf(group,paint,pivot,sign)

    arch=_Casting(group,'Headlamp arch',paint)
    _arch(arch)
    arch.finish()
    marquee=_Casting(group,'Raised marquee',paint)
    _marquee(marquee)
    marquee.finish()
    fins=_Casting(group,'Crown flights',paint)
    corner=_Casting(group,'Gallery return',paint,project=_return)
    _fins(fins,corner)
    fins.finish()
    corner.finish()
