# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/councils.py
#  Description: Shape the two elemental wells from layered stone petals, floating rings and a carved spiral terrace.
# ======================================================================================================================

from math import cos, sin, tau
from random import Random


import runpy
plan=runpy.run_path(str(root/'towers.py'))

def well(side,emit=mesh,drum=cyl,rod=beam):
    # Keep the ornament proportions while shrinking the council footprint.
    def scale(p):
        return x+(p[0]-x)*.43,p[1]*.43,p[2]*.56
    def mesh(name,verts,faces,c):
        emit(name,[scale(p) for p in verts],faces,c)
    def cyl(name,p,r,t,h,c,n=12):
        drum(name,scale(p),r*.43,t*.43,h*.56,c,n)
    def beam(name,p,q,r,c,n=8):
        rod(name,scale(p),scale(q),r*.48,c,n)
    tide = side < 0
    rng = Random(305 + side)
    night, deep, base, light, energy, gleam = (
        ("#182f44", "#285569", "#427587", "#8aa7a4", "#13c8cf", "#adffeb") if tide else
        ("#362237", "#60323e", "#87504a", "#c98258", "#ff4e26", "#ffe888"))
    brass = "#c69351"
    pale = "#fada87"
    x = plan['CORE'] * side

    def polar(r, a, z):
        return x + r*cos(a), r*sin(a), z

    def block(section, cap, edge):
        n = len(section)
        verts = section + [(a,b,c-.38) for a,b,c in section]
        mesh("Crown", section, [tuple(range(n))], cap)
        mesh("Face", verts, [(i, i+n, (i+1)%n+n, (i+1)%n) for i in range(n)], edge)

    # Concentric courses leave narrow shadow gaps and bright veins in the outer ring.
    cyl("Terrace", (x,0,-.11), 10.9,10.66,.48,night,48)
    for ring, (r, outer, count) in enumerate([(2,4,16),(4.06,5.9,20),(6,8.5,25),(8.62,10.57,32)]):
        step = tau/count
        for i in range(count):
            a = step*i + ring*.19
            b = a + step - .008
            z = rng.uniform(.2,.31) + .135*(3-ring)
            block([polar(r,a,z),polar(outer,a,z),polar(outer,b,z),polar(r,b,z)],rng.choice([deep,base,base,light]),night)
            if ring == 3 and i % 2 == 0:
                beam("Runnel", polar(9,a+.09,z),polar(10.35,a+.09,z),.063,energy,5)
                beam("Tick",polar(8.9,a+.04,z),polar(8.9,b-.04,z),.055,brass,5)

    # Tiered bowl with metal reveals. The last course holds the water or embers.
    for z, h, r, t, colour in [
            (.56,.42,4.2,3.95,night),(.968,.19,4.03,4.03,brass),(1.15,.87,3.85,2.8,deep),
            (1.99,.22,2.84,2.84,energy),(2.19,.28,2.98,3.24,brass),(2.45,.72,3.12,3.72,base),
            (3.15,.21,3.84,3.8,night),(3.34,.12,3.78,3.72,pale),(3.45,.06,3.45,3.4,energy)]:
        cyl("Well",(x,0,z+h*.5),r,t,h,colour,20)

    # Six vaulted flying buttresses cradle a single cut stone. Keep
    # the front lower to expose its faces from the normal play angle.
    for i in range(6):
        a=tau*i/6+.26
        h=6.4+1.65*(sin(a)+cos(a))
        last=None
        for radius,width,depth,z,c in [(7.2,1.48,1.88,.55,night),
                (7.05,1.4,1.72,1.6,base),(6.96,1.43,1.74,1.95,brass),
                (6.22,1.04,1.2,h*.57,deep),(5.42,1.17,.89,h*.8,light),
                (5.12,1.15,.83,h*.84,brass),(4.61,.68,.61,h,base),
                (4.34,.04,.04,h+.92,pale)]:
            ring=[(x+(radius+depth*u)*cos(a)-width*v*sin(a),
                   (radius+depth*u)*sin(a)+width*v*cos(a),z)
                  for u,v in [(1,0),(.66,.95),(-.66,.95),(-1,0),(-.66,-.95),(.66,-.95)]]
            if last:
                mesh('Rib',last+ring,[(k,(k+1)%6,(k+1)%6+6,k+6) for k in range(6)],c)
                beam('Vein',last[0],ring[0],.13,energy,5)
            last=ring
    for j in range(12):
        a,b=j*tau/12,(j+1)*tau/12
        l,r=polar(3.75,a,7.19),polar(3.75,b,7.19)
        p,q=polar(3.18,a,10.12),polar(3.18,b,10.12)
        tip=polar(2.01,(a+b)/2,11.44)
        mesh('Lower',[r,l,(x,0,3.78)],[(0,1,2)],base if j%3==0 else energy)
        mesh('Crown',[l,r,q,p,tip],[(0,1,2),(0,2,3),(3,2,4)],energy if j%2 else gleam)
        mesh('Table',[p,tip,(x,0,12.87),q],[(0,1,2),(1,3,2)],pale if j%4==0 else gleam)
        beam('Setting',l,r,.115,brass,6)
        if j%2==0:
            beam('Clasp',l,polar(3.55,a,8.23),.14,brass,6)
    for j in range(36):
        a,b=j*tau/36,(j+1)*tau/36
        beam('Well lip',polar(3.86,a,3.56),polar(3.86,b,3.56),.1,pale,5)
# Segmented ward walls leave three open gates at lane width.
from math import radians
for side in (-1,1):
    if not globals().get('architecture_only'):
        well(side)
    colour='#0ddde1' if side<0 else '#ff5736'
    face='#386176' if side<0 else '#813f42'
    x=plan['SPAWN']*side
    for r,z,c in [(4.25,-.044,'#253948'),(4,-.033,'#c0944b'),(3.84,-.022,face),
                  (3.06,-.011,colour),(2.94,0,'#40505a')]:
        cyl('Arrival',(x,0,z-.1),r,r,.2,c,40)
    for bank in (-1,1):
        def arc(i,z):
            t=radians(plan['WALL_START']+i*(plan['WALL_END']-plan['WALL_START'])/12)
            return (side*(92-plan['WALL']*cos(t)),bank*plan['WALL']*sin(t),z)
        for i in range(12):
            a,b,_=arc(i+.5,0)
            theta=radians(plan['WALL_START']+(i+.5)*(plan['WALL_END']-plan['WALL_START'])/12)
            for z,h,r,c in [(.22,.8,1.85,'#213540'),(1.36,1.84,1.38,face),
                            (2.25,.16,1.52,'#bd9150'),(2.52,.38,1.75,'#788587'),
                            (2.91,.48,1.34,'#495866')]:
                box('Curtain',(a,b,z),(r,1.48 if z<2.9 else .83,h),c,-bank*side*theta)
        for i in (0,6,12):
            for z,r,h,c in [(.32,1.33,1.1,'#213540'),(1.98,1.06,2.4,face),
                            (3.18,1.23,.25,'#b89054'),(3.46,1.29,.34,'#677b80'),
                            (3.85,.67,.52,'#263c49'),(4.24,.54,.43,colour)]:
                cyl('Gatepost',arc(i,z),r,r,h,c,8)
            if i!=6:cyl('Beacon',arc(i,4.85),.53,.02,.84,colour,6)

    # The rear arcade wraps the arrival disc. Clear sightline towards mid.
    gold,slate,cap='#d29c53','#203244','#98a8ab'
    silk='#17608a' if side<0 else '#902b43'
    def back(t,r,z):
        return x+side*r*cos(t),r*sin(t),z
    for j in range(-4,5):
        t=j*tau/16
        h=3.25+2.2*cos(t)
        for z,r,k,c in [(.19,.86,.77,slate),(.67,.75,.21,gold),
                        (h*.5+.38,.58,h-.77,face),(h,.72,.31,cap),
                        (h+.24,.66,.15,gold),(h+.44,.48,.27,slate)]:
            cyl('Pillar',back(t,5.55,z),r,r,k,c,8)
        cyl('Light',back(t,5.55,h+1),.34,.02,.96,colour,6)
        if j==4:continue
        b=t+tau/16
        for z,r,c in [(.5,.57,slate),(1.14,.23,cap),(1.45,.11,gold)]:
            beam('Balcony',back(t,5.55,z),back(b,5.55,z),r,c,6)
        for k in range(8):
            def arch(u):
                return back(t+u*tau/16,5.55,2.25+2.2*cos(t+u*tau/16)+1.07*sin(u*tau/2))
            beam('Arch',arch(k/8),arch((k+1)/8),.21,cap,6)
    for j in range(16):
        t=j*tau/16
        a,b=back(t-.12,3.5,.009),back(t+.12,3.5,.009)
        mesh('Sunburst',[a,b,back(t,1.36 if j%4==0 else 2.62,.009)],[(0,1,2)],gold)
        beam('Inscription',back(t-.115,3.67,.013),back(t+.115,3.67,.013),.042,colour,5)
    # High standards and stepped masonry break up the silhouette of each gate.
    for bank in (-1,1):
        for i in (0,6,12):
            x0,y0,_=arc(i,0)
            # One seam-free hanging standard. Its rod, sleeve and woven
            # motif all use the same local basis and folded cloth surface.
            if i!=6:continue
            def cloth(u,v):
                fold=v*(.31+.16*sin(8*u+v)+.09*sin(4*u-3*v))
                z=7.96-v*(2.95+.74*abs(u))+.085*v*sin(u*6)
                return (x0+.7071*(1.64*u-fold),y0-.7071*(1.64*u+fold),z)
            beam('Socket',(x0,y0,3.9),(x0,y0,8.48),.112,'#936335',8)
            beam('Crossbar',cloth(-1.13,0),cloth(1.13,0),.096,gold,8)
            cyl('Pike',(x0,y0,8.61),.25,.01,.74,gold,6)
            for s in (-1,1):
                cyl('Knob',cloth(s*1.13,0),.156,.156,.32,gold,8)
            # Stylised double feather woven into the mesh, no floating decal.
            for col in range(24):
                for row in range(21):
                    u,v=col/12-1,row/21
                    w,t=u+1/12,v+1/21
                    c=silk
                    if col in (0,23) or row in (0,19,20):c=gold
                    elif col in (1,22) or row in (1,18):c=slate
                    elif abs(col-11.5)<1 and 4<=row<16:c=gold
                    elif abs(col-11.5)<8 and row+int(abs(col-11.5)*.65) in (9,10,13,14):c='#ffe3a0'
                    mesh('Standard',[cloth(u,v),cloth(w,v),cloth(w,t),cloth(u,t)],
                         [(0,1,2),(0,2,3)],c)
        for i in range(1,12):
            if i==6:continue
            t=radians(plan['WALL_START']+i*(plan['WALL_END']-plan['WALL_START'])/12)
            a,b,_=arc(i,0)
            for k in range(4):
                box('Ashlar',(a,b,.45+.48*k),(1.58,.96,.43),cap if k==3 else face,-bank*side*t)
            if i%2:
                beam('Sconce',(a,b,2.55),(a,b,3.6),.15,slate,6)
                cyl('Lantern',(a,b,3.84),.28,.16,.58,colour,6)
