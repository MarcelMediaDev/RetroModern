# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/districts.py
#  Description: Build the warders, lens inhibitors and six jungle courts around their navigation anchors.
# ======================================================================================================================

from math import cos, sin, tau, radians
from random import Random

rng = Random(811)
shadow, slate, stone, rim, brass = "#203342","#425461","#718075","#9aa796","#c79b50"
moss = ("#4b723c","#68903d","#8ca642")


import runpy
layout=runpy.run_path(str(root/'towers.py'))
gold,bronze,bone,ink='#d7a95d','#835533','#d8ceac','#192737'

# Tapered cross-sections for cast and carved parts, with bevels at the ends.
def loft(rings,colours):
    n=len(rings[0])
    for j,(bottom,top) in enumerate(zip(rings,rings[1:])):
        colour=colours[j%len(colours)]
        mesh('Casting',bottom+top,[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)],colour)
    mesh('Cap',rings[-1],[tuple(range(n))],colours[-1])

def defence(x,y,tower):
    enamel,glass,lit=(('#155984','#00c9ef','#b6fffe') if x<0 else
                      ('#9e263e','#ff5125','#ffde89'))
    # Local +v runs out through the visor and sword. Keep the lens orientation.
    angle=radians(layout['HEADINGS'][x,y] if tower else -135)
    fx,fy=cos(angle),sin(angle)
    def at(u,v,z):
        return x-fy*u+fx*v,y+fx*u+fy*v,z
    def form(profile,tones,n=8):
        loft([[at(u+w*cos(tau*(i+.5)/n),v-d*sin(tau*(i+.5)/n),z)
               for i in range(n)] for u,v,z,w,d in profile],tones)
    # Paired limestone courses, dark recessed joints and brass sill.
    cyl('Foundation',(x,y,-.02),2.06,1.92,.32,ink,16)
    for i in range(12):
        a=tau*i/12
        loft([[(x+r*cos(t),y+r*sin(t),z) for r,t in
               [(1.22,a),(outer,a),(outer,a+.502),(1.22,a+.502)]]
              for z,outer in [(.1,1.98),(.29,1.98),(.37,1.89)]],[slate,stone,rim])
    cyl('Sill',(x,y,.36),1.46,1.42,.24,bronze,12)
    if not tower:
        # Split astrolabe. Low sloping petals hold a brilliant cut lens.
        cyl('Well',(x,y,.52),1.38,1.26,.22,ink,16)
        cyl('Glass',(x,y,.64),1.17,1.16,.05,glass,20)
        for j in range(6):
            a=j*tau/6
            loft([[(x+r*cos(a)-u*sin(a),y+r*sin(a)+u*cos(a),z)
                   for r,u in [(radius-w,0),(radius,-d),(radius+w,0),(radius,d)]]
                  for radius,w,d,z in [(1.25,.32,.52,.4),(1.54,.31,.43,.79),
                                       (1.53,.24,.33,1.01),(1.19,.13,.19,1.64),
                                       (1.1,.02,.03,1.79)]],[slate,gold,enamel,bone])
        form([(0,0,z,w,w) for z,w in [(.74,.09),(1.64,1.03),(1.84,1.08),
             (2.47,.76),(2.82,.32)]],[enamel,lit,glass,lit],10)
        return
    # A stone warder, visor under a crested helm, gauntlets on a greatsword.
    form([(0,0,z,w,d) for z,w,d in [(.45,1.52,1.3),(.76,1.43,1.22),(.88,1.32,1.14),
          (2.27,.93,.79),(2.48,1,.83),(3.55,1.33,.88),(4.02,.86,.71)]],
          [stone,gold,slate,bronze,enamel,rim])
    for s in (-1,1):
        form([(s*u,v,z,w,d) for u,v,z,w,d in [
             (.87,.08,.48,.52,.77),(.87,.12,1,.46,.63),(.71,.23,2.38,.29,.46),
             (1.08,.06,3.39,.57,.68),(1.2,.07,3.76,.64,.78),
             (1.2,.07,3.91,.64,.78),(1.12,.03,4.25,.4,.53),
             (.99,0,4.38,.22,.32)]],[rim,stone,slate,enamel,gold,stone,bone],6)
        for j in range(3):
            u=1.62-.27*j
            form([(s*.91,-.38,3.6,.34,.31),(s*u,-.52,4.18,.29,.19),
                  (s*(u+.4),-.61,4.71+.45*j,.16,.13),
                  (s*(u+.46),-.63,4.89+.45*j,.01,.01)],[bronze,bone,gold],4)
        beam('Arm',at(s*1.12,.33,3.44),at(s*.91,.82,2.91),.39,slate,6)
        beam('Bracer',at(s*.91,.82,2.91),at(s*.37,1.04,3.16),.33,rim,6)
        beam('Cuff',at(s*.51,.98,3.11),at(s*.39,1.04,3.16),.38,gold,6)
        for j in range(3):
            beam('Fingers',at(s*.29,1.25,2.99+j*.16),at(s*.09,1.36,2.99+j*.16),.097,bone,5)
    form([(0,0,z,w,d) for z,w,d in [(3.91,.68,.61),(4.27,.79,.74),
         (4.75,.86,.79),(4.96,.92,.86),(5.11,.95,.92),(5.56,.62,.61),
         (5.77,.26,.24)]],[slate,ink,glass,gold,stone,rim])
    form([(0,v,z,w,d) for v,z,w,d in [(.76,4.25,.06,.08),(.86,5.12,.21,.12),
          (.14,5.82,.14,.59),(-.27,6.13,.07,.38)]],[gold,bronze,glass],4)
    form([(0,1.29,z,w,d) for z,w,d in [(.53,.01,.02),(2.39,.39,.14),
         (2.67,.34,.13)]],[lit,glass],4)
    beam('Guard',at(-.77,1.29,2.75),at(.77,1.29,2.75),.127,gold,6)
    beam('Hilt',at(0,1.29,2.74),at(0,1.29,3.62),.109,bronze,6)
    form([(0,1.29,z,w,w) for z,w in [(3.45,.08),(3.73,.31),(4.12,.01)]],[glass,lit],6)

for x,y in layout['TOWERS']:
    defence(x,y,True)
for x,y in layout['INHIBITORS']:
    defence(x,y,False)

# All coordinates use the chamber centre and the open throat as local axes.
for x,y,dx,dy,kind in layout['CAMPS']:
    rng=Random(61+kind)
    tint,hot={0:('#188a83','#86ffed'),1:('#8652ac','#ecaaff'),3:('#e25a21','#ffd251')}[kind]
    def polar(r,t,z):
        return x+r*(dx*cos(t)-dy*sin(t)),y+r*(dy*cos(t)+dx*sin(t)),z
    # Flush stone floor with a broken border around the walkable centre.
    cyl('Dais',(x,y,-.104),3.53,3.51,.14,'#35444a',32)
    for j in range(24):
        a=j*tau/24
        for r,w,z,c in [(2.29,.12,-.021,tint),(2.52,.89,-.015,rng.choice((stone,slate,'#68716d')))]:
            mesh('Paver',[polar(r,a,z),polar(r+w,a,z),polar(r+w,a+.247,z),
                          polar(r,a+.247,z)],[(0,1,2,3)],c)
    cyl('Basin',(x,y,-.095),2.22,2.22,.16,'#25333a',24)
    for j in range(8):
        a=j*tau/8
        mesh('Rose',[polar(.23,a,-.004),polar(.92,a-.27,-.004),
             polar(2 if j%2 else 1.43,a,-.004),polar(.92,a+.27,-.004)],[(0,1,2,3)],tint)
    # Broken stone, lichen and three distinct resources around the back wall.
    for j in range(15):
        a=.97+j*(tau-1.94)/14
        h=rng.uniform(.75,1.43)+1.42*sin(j*tau/28)
        for z,r,w,c in [(.31,4.34,.94,ink),(.62,4.32,.86,slate),
                         (.86,4.37,.81,stone),(.98,4.37,.78,rng.choice(moss))]:
            cyl('Outcrop',polar(r,a,z*h-.27),w,w*.94,.51*h,c,6)
        if kind==0 and j in (5,6,7,8,9):
            # A spring spills down five basalt pipes into the pool.
            top=3.9-abs(j-7)*.53
            cyl('Flume',polar(4.1,a,top/2),.68,.58,top,slate,7)
            cyl('Spring',polar(4.1,a,top+.015),.49,.49,.04,hot,7)
            beam('Lip',polar(4.1,a,top),polar(3.37,a,top-.13),.19,tint,6)
            for r,z,c in [(3.37,top-.13,tint),(3.22,top-.26,hot)]:
                beam('Fall',polar(r,a,z),polar(3.26,a,.06),.15,c,6)
            for n in range(4):
                cyl('Foam',polar(rng.uniform(3,3.47),a+rng.uniform(-.11,.11),.09),.23,.11,.19,hot,6)
        if kind==1:
            for k in range(2):
                r=3.52+.58*k
                z=h*(1+.32*k)+rng.uniform(-.22,.58)
                size=.5+.48*k
                cyl('Stipe',polar(r,a,z*.5),.19,.095,z,bone,6)
                cyl('Gills',polar(r,a,z),.32*size,.66*size,.18,hot,8)
                cyl('Cap',polar(r,a,z+.29),.71*size,.27*size,.46,tint,8)
                if k:
                    for offset in (-.06,.04):
                        cyl('Spots',polar(r-.13,a+offset,z+.5),.093,.06,.084,hot,5)
        if kind==3:
            for k in range(3):
                t=a+.105*k
                z=h+rng.uniform(0,1.7)
                beam('Scoria',polar(4,t,.12),polar(3.89,t,z),.27,ink,5)
                cyl('Ember',polar(3.89,t,z+.29),.27,.018,.62,hot if k==1 else tint,5)
