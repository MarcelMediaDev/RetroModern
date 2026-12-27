# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/blast_hub.py
#  Description: Cut the flight lettering, rocket and enamel centre of the stationary Blast Off hub.
# ======================================================================================================================

"""The circular face occupies 1,000 drawing units. The wheel scales it to 5.324 metres."""

from math import cos, sin, tau
import numpy as np

# Individual dies, 100 units high. An inner loop cuts a window through the die.
DIES = {
    'B': (
        [(0,0),(62,0),(73,4),(79,14),(79,36),(76,44),(68,49),(77,53),(81,62),
         (81,84),(76,95),(66,100),(0,100)],
        [(27,20),(50,20),(53,23),(53,37),(50,40),(27,40)],
        [(27,59),(51,59),(54,62),(54,77),(51,80),(27,80)]),
    'L': ([(0,0),(28,0),(28,76),(67,76),(67,100),(0,100)],),
    'A': ([(0,100),(25,0),(65,0),(90,100),(62,100),(58,81),(32,81),(28,100)],
          [(36,61),(45,21),(54,61)]),
    'S': ([(79,31),(52,31),(52,24),(48,21),(31,21),(27,24),(27,34),(31,37),(66,44),
           (76,50),(80,60),(80,83),(75,94),(64,100),(16,100),(5,95),(0,85),(0,69),
           (27,69),(27,76),(31,79),(49,79),(53,76),(53,65),(49,62),(14,55),
           (4,49),(0,39),(0,16),(5,5),(16,0),(63,0),(74,5),(79,15)],),
    'T': ([(0,0),(82,0),(82,24),(55,24),(55,100),(27,100),(27,24),(0,24)],),
    'O': ([(0,22),(3,11),(11,3),(22,0),(64,0),(75,3),(83,11),(86,22),
           (86,78),(83,89),(75,97),(64,100),(22,100),(11,97),(3,89),(0,78)],
          [(28,29),(30,24),(36,22),(50,22),(56,24),(58,29),(58,71),(56,76),
           (50,78),(36,78),(30,76),(28,71)]),
    'F': ([(0,0),(76,0),(76,23),(28,23),(28,41),(67,41),(67,64),(28,64),(28,100),(0,100)],),
}


def enamel(rgb, gradient):
    # The type and insignia use a white swatch outside the disc. Only the
    # polished blue backing takes its colour from the radial UV field.
    y,x=(np.mgrid[:1024,:1024].astype('f')-511.5)/512
    r=np.hypot(x,y)
    light=.22*np.clip(-.74*y-.5*x,0,1)+.08*np.cos(np.arctan2(x,-y)*2.0+.8)
    plate=gradient(np.clip(r*.78-light,0,1),
                   [(13,63,112),(7,41,88),(5,29,70),(6,17,48),(2,9,33)])
    plate+=np.exp(-((r-.851)/.057)**2)[...,None]*(1,32,48)
    plate+=np.exp(-((x+.52*y+.65)/.24)**2)[...,None]*(8,12,19)
    plate[:80,:80]=255
    return rgb(plate)


def build(mesh, vertex, quad, disc, ring, ink):
    radius=.242
    disc(mesh,-.096,radius)
    for r,w,c,d in ((.888,.007,'2d91b4','12477c'),(.899,.010,'fff2a0','c8842b')):
        ring(mesh,r*radius,(r+w)*radius,-.0966,-.0968,ink(c),ink(d),(.03,.03))

    def point(x,y,depth,colour):
        return vertex(-.096-depth*.000484,(500-y)*.000484,(x-500)*.000484,colour,.03,.03)

    def plate(loops,depth,thickness,top,base,side='982e12',offset=0):
        # Slice the contour at its corners. Span pairs fill a face with
        # through-holes and keep the same UV and colour on shared edges.
        levels=sorted({y for loop in loops for _,y in loop})
        edges=[(a,b) for loop in loops for a,b in zip(loop,loop[1:]+loop[:1])]
        def face(x,y):
            t=(y-levels[0])/(levels[-1]-levels[0])
            tint=tuple(a+(b-a)*t for a,b in zip(ink(top),ink(base)))
            return point(x,y,depth,tint)
        for low,high in zip(levels,levels[1:]):
            spans=[]
            for (a,b),(c,d) in edges:
                if min(b,d)<=low and max(b,d)>=high:
                    k=(c-a)/(d-b)
                    spans.append((a+(low-b)*k,a+(high-b)*k))
            spans.sort(key=sum)
            assert len(spans)%2==0
            for (x1,x2),(x3,x4) in zip(spans[::2],spans[1::2]):
                quad(mesh,face(x1,low),face(x2,high),face(x4,high),face(x3,low))
        if thickness:
            for (a,b),(c,d) in edges:
                shade=.58+.42*abs(c-a)/(abs(c-a)+abs(d-b))
                def wall(x,y,k):
                    return point(x,y+offset*k,depth-thickness*k,ink(side,shade*(1-.69*k)))
                quad(mesh,wall(a,b,0),wall(c,d,0),wall(c,d,1),wall(a,b,1))

    # Slight ascending baseline with a steeper forward rake. The depth
    # includes a small vertical return so it reads even exactly head-on.
    def title(word,centre,height,shift,scale,space,cream,gold,edge):
        def advance(glyph):
            return scale*max(x for x,y in DIES[glyph][0])+space
        width=sum(advance(g) for g in word)-space
        start=500+shift-width/2
        for glyph in word:
            paths=DIES[glyph]
            def italic(u,v):
                x=start+u*scale+(50-v)*.235*height/100
                return x,centre+height*(v/100-.5)-.103*(x-500)
            loops=[[italic(u,v) for u,v in path] for path in paths]
            plate(loops,14,14,cream,gold,edge,13)
            start+=advance(glyph)
    title('BLAST',429,174,-9,1.69,17,'fffef2','ffefbf','d68430')
    title('OFF',660,206,15,2.24,18,'ffeb73','ff982a','f0481b')

    def detail(points,h,a,b):
        plate((points,),h,1.8,a,b)

    def circle(x,y,r,z,a,b):
        detail([(x+r*cos(i*tau/32),y+r*sin(i*tau/32)) for i in range(32)],z,a,b)

    def glint(x,y,r):
        detail([(x+u*r,y+v*r) for u,v in
                ((0,-1),(.19,-.19),(.84,0),(.19,.19),(0,1),(-.19,.19),(-.84,0),(-.19,-.19))],
               5,'fffad2','ffb730')

    # Curved exhaust and a three-quarter ivory rocket with a swept
    # scarlet tail. Centre the roundel in the cabin, clear of the nose.
    detail([(219,320),(273,262),(339,222),(405,198),(480,189),(501,235),
            (406,231),(333,245),(267,278)],5,'ffca27','f14b23')
    detail([(287,283),(345,250),(411,236),(475,241),(452,252),(364,258)],
           5,'f87817','ffe05c')
    detail([(349,231),(411,207),(479,201),(483,224),(419,222)],7,'fffacd','fff13c')
    def fin(path,z,a,b):
        detail([(516+.94*u+.34*v,195-.34*u+.94*v) for u,v in path],z,a,b)
    fin([(-86,-29),(-111,-82),(-47,-69),(5,-29)],9,'ff602e','ae0b18')
    fin([(-86,29),(-111,82),(-47,69),(5,29)],9,'ff562d','be0b20')
    fin([(-85,-19),(-108,-24),(-108,24),(-85,19)],10,'fada67','ff821a')
    fin([(-90,-25),(-35,-43),(18,-46),(63,-40),(112,-26),(151,0),(112,26),
         (63,40),(18,46),(-35,43),(-90,25)],13,'fffef3','8ddbee')
    fin([(75,-37),(113,-26),(151,0),(113,26),(75,37),(86,18),(89,0),(86,-18)],16,'ff8752','e61827')
    fin([(-111,0),(-48,-10),(-14,0),(-48,10)],16,'ff8235','ec0d2b')
    circle(541,186,31,16,'e9921c','fffbc1')
    circle(541,186,23,19,'081b3b','0084ac')
    circle(536,179,7,22,'ffffff','c1ffff')
    glint(326,174,24)
    glint(720,212,31)
    glint(500,842,46)
    for s in (-1,1):
        detail([(500+s*u,842+v) for u,v in ((42,0),(161,-17),(132,5),(50,9))],
               5,'ffea7f','f59023')
