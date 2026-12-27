# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/market.py
#  Description: Dress the banks with luminous reed shrines and water flowers.
# ======================================================================================================================

from math import sin, cos, tau
from random import Random


def banks():
    rand=Random(580)
    greens=("#4a7639","#527935","#658e37","#779441")
    def brush(x,y,z,r,count):
        for i in range(count):
            a=rand.uniform(0,tau)
            dx,dy=r*cos(a),r*sin(a)
            t=rand.uniform(.42,.98)
            verts=[(x+u*dx-v*dy,y+u*dy+v*dx,z+h*r*t) for u,v,h in
                   ((0,0,0),(.48,-.13,.7),(.51,0,.82),(.48,.13,.7),(.95,0,1))]
            mesh("iris",verts,[(0,1,2),(1,4,2)],rand.choice(greens))
            mesh("rim",verts,[(2,3,0),(2,4,3)],rand.choice(("#9db844","#91b245","#6ca653")))

    def shrine(x,y):
        for z,r,s,h,c in ((.28,1.03,.83,.65,"#32414a"),(.64,.84,.84,.1,"#b59250"),
                           (.77,.78,.61,.18,"#5e7879"),(1.05,.62,.41,.46,"#36515e"),
                           (1.28,.48,.53,.09,"#66edda"),(1.4,.54,.73,.16,"#846441"),
                           (1.51,.74,.74,.1,"#d1ad5c"),(1.58,.66,.43,.09,"#3da9aa"),
                           (1.85,.08,.32,.48,"#20c7cc"),(2.14,.32,.26,.1,"#b5fff8"),
                           (2.46,.26,0,.54,"#58edeb")):
            cyl("spring",(x,y,z),r,s,h,c,8)
        for k in range(4):
            a=k*tau/4+.25
            u,v=cos(a),sin(a)
            def pt(r,z):return (x+r*u,y+r*v,z)
            beam("brace",pt(.54,1.43),pt(.75,1.92),.075,"#ad8341",5)
            beam("fin",pt(.75,1.92),pt(.46,2.26),.059,"#efc56c",5)
            cyl("bud",pt(.46,2.29),.094,.01,.28,"#8df5ea",6)
        for k in range(12):
            a=rand.random()*tau
            cyl("mote",(x+.76*cos(a),y+.76*sin(a),rand.uniform(1.9,3.15)),.037,.005,.107,"#adefdc",4)

    for x,y in [(-14,-8),(-11,11),(11,-12),(15,7)]:
        shrine(x,y)
        for sign in (-1,1):
            brush(x+sign*.92,y,-.04,.75,12)

banks()
