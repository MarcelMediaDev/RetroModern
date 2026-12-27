# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/presenter_face.py
#  Description: Sculpt and light the Crazy Wheel host's smile, eyes, brushed curls and gold ribbon.
# ======================================================================================================================

from math import cos, sin, pi, tau, exp, sqrt
from mathutils import Vector


def mix(a,b,t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))


def tone(rgb,k):
    return tuple(min(1,max(0,c*k)) for c in rgb)


SKIN = (.58,.235,.113)
HAIR = (.045,.016,.009)
INK = (.009,.002,.002)
GOLD = (1,.524,.023)
CREAM = (1,.934,.666)
# Jaw to crown, in millimetres from the neck pivot. Radius, front and nape.
SECTION = [(77,11,75,54),(81,23,83,26),(90,36,85,1),(101,48,84,-26),
           (114,59,88,-45),(126,65,88,-58),(137,70,86,-66),(146,75,87,-72),
           (158,78,88,-79),(168,79,87,-83),(179,78,84,-86),(189,78,85,-87),
           (200,79,87,-87),(210,79,89,-85),(222,78,88,-82),(242,75,83,-75),
           (259,69,74,-66),(274,59,58,-55),(287,42,41,-40),(296,20,19,-21),
           (298,1,1,-1)]


def profile(y):
    for a,b in zip(SECTION,SECTION[1:]):
        if y<=b[0]:
            return mix(a[1:],b[1:],max(0,(y-a[0])/(b[0]-a[0])))
    return SECTION[-1][1:]


def fall(x,y):
    return exp(-x*x-y*y)


def face(x,y):
    radius,front,back = profile(y)
    u = abs(x)
    z = (front+back)/2+(front-back)/2*sqrt(max(0,1-(u/radius)**2))
    z += 7*fall((u-46)/21,(y-155)/21)-4*fall((u-31)/19,(y-183)/13)
    z += 12*fall(x/10,(y-168)/30)+14*fall(x/13,(y-150)/9)+9*fall((u-13)/6,(y-147)/6)
    return z


def build(parts):
    for name in ('Head','Eyes','Mouth','Pony'):
        parts[name] = ({},[])

    def p(x,y,z,ink):
        return Vector((x,y,z)),ink

    def tri(a,b,c):
        vertices,indices = parts[part]
        normal = (b[0]-a[0]).cross(c[0]-a[0])
        if normal.length_squared<1e-8:
            return
        n = tuple(normal.normalized())
        for v,rgb in (a,b,c):
            item = tuple(v*.001)+n+rgb+(.5,.5)
            indices.append(vertices.setdefault(item,len(vertices)))

    def strip(rows,closed=False):
        for a,b in zip(rows,rows[1:]):
            for i in range(0 if closed else 1,len(a)):
                tri(a[i-1],a[i],b[i])
                tri(a[i-1],b[i],b[i-1])

    def bead(x,y,z,w,h,d,ink,n=10):
        rows = []
        for j in range(7):
            a = (j-3)*pi/6
            row = []
            for i in range(n):
                t = i*tau/n
                nx,ny,nz = cos(a)*sin(t),sin(a),cos(a)*cos(t)
                rgb = tone(ink,.68+.34*ny+.31*nz-.16*nx)
                row.append(p(x+w*nx,y+h*ny,z+d*nz,rgb))
            rows.append(row)
        strip(rows,True)

    def strand(points,ink=HAIR,n=8):
        # Transport the cross-section along each curl to keep the bright
        # streak on a single lock even as it turns away from the camera.
        axis = Vector((0,0,1))
        rows = []
        nodes = [Vector(q) for q in points]
        if ink==HAIR:
            curve = []
            for i,(a,b) in enumerate(zip(nodes,nodes[1:])):
                c,d = nodes[max(0,i-1)],nodes[min(len(nodes)-1,i+2)]
                curve.extend((a,(a+b)*.5625-(c+d)*.0625))
            nodes = curve+[nodes[-1]]
        for i,v in enumerate(nodes):
            t = (nodes[min(i+1,len(nodes)-1)]-nodes[max(0,i-1)]).xyz.normalized()
            if abs(t.dot(axis))>.99:
                axis = t.orthogonal().normalized()
            second = t.cross(axis).normalized()
            axis = second.cross(t)
            row = []
            for j in range(n):
                a = j*tau/n
                normal = axis*cos(a)+second*sin(a)
                pos = v.xyz+normal*v.w
                light = .76+.46*normal.y+.22*normal.z-.27*normal.x
                if ink==HAIR:
                    light *= .46+1.32*(j%3==1)+.85*abs(t.x)
                rgb = tone(ink,light)
                if ink==GOLD and light>1:
                    rgb = mix(rgb,CREAM,min(1,2.2*(light-1)))
                row.append(p(*pos,rgb))
            rows.append(row)
        strip(rows,True)

    part = 'Head'
    rows = []
    for y,r,front,back in SECTION:
        row = []
        for i in range(-20,20):
            t = i*tau/40
            x,u = r*sin(t),abs(r*sin(t))
            z = face(x,y) if cos(t)>0 else .5*(front+back+(front-back)*cos(t))
            light = .66+.34*cos(t)-.13*sin(t)
            light += .18*fall(x/48,(y-222)/23)+.20*fall((u-44)/20,(y-163)/11)
            light -= .42*fall((u-32)/20,(y-186)/12)+.33*fall(x/15,(y-137)/7)
            light -= .23*fall(x/25,(y-104)/6)+.29*fall((u-39)/9,(y-122)/10)
            light += .37*fall(x/9,(y-153)/14)+.15*fall(x/17,(y-92)/9)
            rgb = tone(SKIN,light)
            rgb = mix(rgb,(.77,.116,.08),.41*fall((u-48)/23,(y-151)/17))
            row.append(p(x,y,z,rgb))
        rows.append(row)
    strip(rows,True)

    # The smile follows the jaw arc. Each strip shares a border with the
    # next, so lips and teeth remain together while speaking.
    part = 'Mouth'
    rows = []
    for i in range(21):
        t = (i-10)/10
        x = 35*t
        h = 1-t*t
        mid = 120+10*t*t
        z = 92.4-15*t*t
        line = []
        for dh,dz,ink in ((-18,-3,(.24,.018,.022)),(-14,0,(.86,.075,.086)),
                          (-11,2,(.99,.236,.214)),(-9,1,(.43,.016,.026)),(-8,0,(.65,.068,.108)),
                          (-5,0,(.35,.023,.052)),(-4,0,(.045,.002,.009)),(0,0,(.04,.002,.008)),
                          (.4,1,(.90,.77,.60)),(6,1,(1,.98,.91)),(7,1,(.33,.008,.014)),
                          (10,2,(.55,.021,.063)),(13+2*fall((abs(x)-7)/4,0),-3,(.28,.012,.036))):
            line.append(p(x,mid+h*dh,z+dz*h-5.4*h*max(0,-dh-12)/6,tone(ink,1-.54*t*t)))
        rows.append(line)
    strip(list(reversed(rows)))

    for s in (-1,1):
        part = 'Head'
        bead(s*80,161,6,12,22,10,SKIN)
        bead(s*83,162,14,6,13,4,(.32,.086,.041))
        bead(s*82,141,11,4,5,5,GOLD)
        strand([(s*(82+5*sin(a)),129+10*cos(a),11,1.8) for a in (i*tau/14 for i in range(15))],GOLD,6)
        bead(s*11,148,95,6.5,5.4,7,SKIN)
        bead(s*10,144.4,100.5,4.8,2,2,(.11,.022,.012))
        # Arched brows, upper lash and almond-shaped eye opening.
        brow = [(14,201,2),(23,205,3.8),(34,209,4.1),(43,209,3.1),(54,205,1.8),(60,201,.15)]
        strand([(s*x,y,face(x,y)+2,w) for x,y,w in brow],(.034,.009,.006))
        # The lid line sits under the whites, visible when the eye closes.
        strand([(s*x,y,face(x,y)+1,w) for x,y,w in
                ((14,182,.3),(24,181,.9),(33,181,1.2),(43,182,1.2),(53,185,.4))],INK,5)
        part = 'Eyes'
        rows = []
        lash = []
        for j in range(13):
            t = (j-6)/6
            x = s*(33+20*t)
            mid = 183+t*1.5
            h = 1-t*t
            z = face(x,183)+2
            rows.append([p(x,mid+k*h,z+(q+1)*h,ink) for k,q,ink in (
                (-7,0,(.19,.046,.026)),(-5,1,(.77,.61,.49)),(-2,2,(.98,.89,.80)),
                (5.2,2,(.86,.75,.64)),(6,1,(.13,.021,.01)),(8,1,INK))])
            if j%2==0:
                lash.append((x,mid+6.4*h,z+1.5,1.1+1.1*h))
        strip(rows if s<0 else list(reversed(rows)))
        strand(lash+[(s*59,190,face(s*59,186)+1,.1)],INK,5)
        x = s*31
        z = face(x,183)+6.6
        bead(x,183,z,7.6,7.1,3,(.074,.023,.009))
        bead(x,184,z+2.4,5.1,5.5,2,INK,8)
        bead(x-2,186,z+4.8,2.2,2.1,1,(1,1,1),6)

    part = 'Head'
    # Swept cap. The hairline rises above the forehead and rolls behind
    # the ears to the nape.
    rows = []
    for j in range(-1,9):
        ring = []
        for i in range(48):
            t = i*tau/48
            start = -.75+1.29*max(0,cos(t))**1.02+.26*min(0,cos(t))
            a = start+(pi/2-start)*max(0,j)/8
            r = cos(a)*(1+.021*sin(12*t))*(.63 if j<0 else 1)
            ring.append(p(89*r*sin(t),197+111*sin(a),-5+102*r*cos(t),
                          tone(HAIR,.63+.39*sin(a)+.36*cos(t)+.25*cos(16*t))))
        rows.append(ring)
    strip(rows,True)
    strand([(16,246,82,5),(-3,260,85,12),(-28,257,80,14),(-52,239,69,14),
            (-67,214,56,10),(-77,200,48,7),(-81,187,49,5),(-73,173,55,4),
            (-72,159,55,3),(-85,145,47,3),(-85,133,46,2),(-76,125,49,.1)],n=12)
    strand([(10,247,82,6),(33,251,80,11),(49,241,69,10),(61,221,59,9),
            (72,207,47,8),(78,185,34,3),(73,170,38,2),(76,158,30,.1)],n=12)
    for s in (-1,1):
        strand([(s*82,193,-12,4),(s*83,220,-13,5),(s*76,253,-14,6),
                (s*59,280,-13,7),(s*33,301,-13,7),(0,309,-14,6)],GOLD)
        # Curled ribbon loops with a dark fold just inside each rolled lip.
        strand([(0,313,-8,6),(s*14,326,-6,8),(s*29,331,-6,9),(s*37,323,-5,8),
                (s*31,315,-3,6),(s*15,312,-4,4),(0,313,-8,4)],GOLD)
    bead(0,314,-2,9,10,10,GOLD)
    part = 'Pony'
    for k in range(-2,3):
        curl = []
        for j,(y,z,w) in enumerate(((286,-54,11),(310,-84,21),(309,-112,26),(287,-135,26),
                                     (253,-146,25),(216,-142,23),(183,-157,24),(147,-165,23),
                                     (117,-153,21),(85,-161,20),(59,-173,17),(36,-160,9),(23,-142,.1))):
            x = k*w*min(1.12,.46+.12*j)+sin(j*1.7+k*.47)*j*1.55
            curl.append((x,y+abs(k)*(min(j,9)*2-7),z+abs(k)*6+14*sin(j*1.4+k*2),w))
        strand(curl,n=12)
