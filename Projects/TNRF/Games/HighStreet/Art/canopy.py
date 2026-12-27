# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/canopy.py
#  Description: Sculpt layered conifers, broadleaf copses and the river hedges on the existing bank and vision anchors.
# ======================================================================================================================

from math import atan2, cos, sin, hypot, tau
from random import Random
import runpy


def anchors(root):
    # Reuse the original seeded layout, including both irregular banks and
    # the exact hedge footprint sampled by Vision.lua. Ignore the old faces.
    trees, hedges, shelves = [], [], set()

    def cylinder(label, p, base, tip, height, color, sides):
        if label == 'heartwood':
            trees.append((*p[:2], (height-.3)/.38, base/.17))

    def mesh(label, verts, faces, color):
        if label == 'Boughs' and verts[0][2] < 0:
            # Lowest two rings are concentric at .69 and 1 times the radius.
            a, b = verts[0], verts[7]
            x, y = ((a[i]-.69*b[i])/.31 for i in (0, 1))
            hedges.append((x, y, b[2]/.48, verts[7:]))
        elif label == 'Brush' and color in ('#5d8047','#708d4c','#568049','#81974c'):
            shelves.add(verts[2])

    grove = runpy.run_path(str(root/'groves.py'), init_globals=dict(root=root, mesh=mesh, cyl=cylinder))
    return trees, hedges, sorted(shelves), grove


def point(x, y, z, radius, angle):
    return (x+radius*cos(angle), y+radius*sin(angle), z)


def tone(color, gain):
    return tuple(min(1., channel*gain) for channel in color)


def build(root, emit):
    trees, hedges, shelves, grove = anchors(root)
    clearance, ledge = grove['clearance'], grove['ledge']
    rng = Random(23171)
    rand = rng.uniform

    def ring(tile, base, upper, color):
        n = len(base)
        emit(tile, base+upper, [(i, (i+1)%n, (i+1)%n+n, n+i) for i in range(n)], color)

    def spray(x, y, z, a, length, rise, tile, tint):
        # Broad folded leaves with a peaked midrib and drooping edge.
        w = length*rand(.23,.36)
        m, n, h = point(x, y, z+rise*.72, length*.5, a)
        top = point(x, y, z+rise, length, a+.12)
        verts = [(x, y, z), point(m,n,h,w,a-tau/4), top,
                 point(m,n,h,w,a+tau/4), (m,n,h+w*.64)]
        emit(tile, verts, [(0,1,4),(1,2,4),(2,3,4),(3,0,4)], tint)

    def flower(x, y, z, r):
        a = rand(0,tau)
        stem = [point(x,y,z-.69,r*.12,a+i*tau/3) for i in range(3)]
        emit(6,stem+[(x,y,z)],[(0,1,3),(1,2,3),(2,0,3)],(.58,.72,.34))
        pts = [point(x,y,z+(.08 if i%2 else .18)*r,r*(.5 if i%2 else 1),a+i*tau/10)
               for i in range(10)]
        emit(8, [(x,y,z)]+pts, [(0,1+i,1+(i+1)%10) for i in range(10)],
             rng.choice([(1,.74,.22),(.74,.62,1),(.98,.93,.7)]))

    def fir(x, y, z, h, r):
        phase = rand(0,tau)
        cool = sin(x*.14+y*.11)+rand(-.5,.5)
        tint = (.67,.91,1.) if cool<-.3 else ((.98,.96,.62) if cool>.64 else (.76,1.,.86))
        lean = rand(.05,.18)*r
        rings = [[point(x,y,z+q*h,r*w,phase+j*tau/5) for j in range(5)]
                 for q,w in [(-.06,.22),(.64,.08)]]
        ring(4, *rings, (.79,.73,.68))
        # Broad sweeping fans overlap staggered notches in the whorl above.
        # Two planes per needle catch light along the central ridge.
        for k, (level, width, height, count) in enumerate([
                (.135,1,.44,6),(.335,.83,.45,5),(.55,.62,.39,5),(.74,.39,.31,4)]):
            angle = phase+k*2.4
            cx, cy, _ = point(x,y,z,lean*level,phase)
            apex = point(cx,cy,z+(level+height)*h,lean*.41,phase)
            for j in range(count):
                a = angle+j*tau/count
                def pt(turn, radius, up):
                    return point(cx,cy,z+h*(level+up),r*width*radius,a+turn)
                v = [pt(-tau/(2*count),.52,.105), pt(0,rand(.81,1.),rand(-.036,.048)),
                     pt(tau/(2*count),.52,.105), pt(.07,.55,height*.49), apex]
                gain = (.54,.76,.91,1.15)[k]*(.94+.14*cos(a-.5))
                emit(5,v,[(0,1,3),(1,2,3),(0,3,4),(3,2,4)],tone(tint,gain))

    def crown(x,y,z,r,h,tint):
        phase = rand(0,tau)
        n = 6
        low, high = [], []
        for i in range(n):
            a = phase+i*tau/n
            low.append(point(x,y,z-.38,r*.71,a))
            high.append(point(x,y,z+h*rand(.25,.6),r*rand(.76,1.),a+.18))
        ring(7,low,high,tone(tint,.57))
        tip = point(x,y,z+h,r*.14,phase)
        emit(6,high+[tip],[(i,(i+1)%n,n) for i in range(n)],tint)
        for i in range(4):
            a = phase+i*2.4
            spray(*point(x,y,z+h*.66,r*.28,a),a,r*.68,h*rand(.21,.57),6,tone(tint,1.24))

    def ground(x,y,gap):
        d = min(gap-.44,100-abs(x)-abs(y))
        return ledge(x,y)+min(.96,d*.45) if d>0 else 0

    def room(x,y):
        # Leave one bank sample plus a margin for the diagonal chamfer.
        return min(float(clearance(x,y))*.94-.26,(128-abs(x)-abs(y))*.7)

    for x,y,height,radius in trees:
        gap = float(clearance(x,y))
        z = ground(x,y,gap)
        size = min(radius,room(x,y)*.92)
        if size>.42:
            fir(x,y,z-.32,min(height-.51*z,3.85*size),size)

    # Small wind-shaped broadleaf trees replace the angular filler shelves.
    for x,y,h in shelves:
        r = min(h*.76+.47,room(x,y))
        if r>.43:
            crown(x,y,ground(x,y,float(clearance(x,y))),r,max(.73,h*.91),(.92,.93,.79))

    for x,y,d in grove['grid'].values():
        if not .11<d<5 or abs(x)+abs(y)>94:
            continue
        z = ledge(x,y)+min(.96,d*.45)
        r = min(rand(.64,1.18),room(x,y))
        if r<.36:
            continue
        # Banks alternate between low fern pockets and raised crowns.
        if rng.random()<.52+.19*sin(.64*x+.32*y):
            tint = rng.choice([(.74,.9,.94),(.99,.91,.66),(.75,.99,.75)])
            crown(x,y,z,r,r*rand(.81,1.43),tint)
            if d>1.32 and rng.random()<.22:
                fir(x,y,z,r*rand(2.6,3.87),r*.8)
        else:
            phase = rand(0,tau)
            for i in range(7):
                spray(x,y,z-.22,phase+i*2.4,r*rand(.61,1),rand(.49,1.06),6,
                      (.83,.98,.67) if i%2 else (.49,.81,.66))
            if rng.random()<.22:
                flower(x,y,z+.45,r*.31)

    # Keep the skirt at the original gameplay radius. Pack paired leaves
    # over the shoulder and centre so the brush reads as dense soft cover.
    for x,y,h,outline in hedges:
        def section(height,scale):
            return [(x+(a-x)*scale,y+(b-y)*scale,height*h) for a,b,_ in outline]
        upper = section(.79,.84)
        cap = section(.98,.49)
        ring(7,section(-.21,.72),outline,(.39,.49,.52))
        ring(7,outline,upper,(.61,.77,.67))
        ring(7,upper,cap,(.85,.93,.79))
        emit(7,cap,[tuple(range(7))],(.92,1.,.84))
        for i,(u,v,_) in enumerate(outline):
            a = atan2(v-y,u-x)
            for radius,level,turn in [(.59,.78,.36),(.31,.94,-.46)]:
                p = point(x,y,h*level,radius*hypot(u-x,v-y),a)
                spray(*p,a+turn,rand(.34,.48),rand(.18,.36),7,
                      (.93,1.,.81) if i%2 else (.67,.89,.76))

