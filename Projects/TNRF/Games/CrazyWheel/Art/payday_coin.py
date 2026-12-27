# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/payday_coin.py
#  Description: Strike the Payday daystar and crescent token and turn its velvet-lined launch piston.
# ======================================================================================================================

"""Run with background Blender. Stages two vertex-painted meshes in the preview directory."""

from math import cos, pi, sin, tau
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ART = Path(__file__).resolve().parent
sys.path.insert(0, str(ART))
sys.dont_write_bytecode = True

import export


def mix(a, b, t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))


# Linear colour for the wheel's Display material. The rolled rim reflects
# two broad studio softboxes, with a narrower white kicker on each lip.
BRONZE = (.20,.046,.009)
GOLD = (1,.49,.055)
LIGHT = (1,.96,.67)


def gold(value):
    value = max(0,min(value,1))
    return mix(BRONZE,GOLD,2*value) if value < .5 else mix(GOLD,LIGHT,2*value-1)


def polar(r, a):
    return r*cos(a), r*sin(a)


def tools(cell, side):
    # Work in millimetres looking straight at the die. Rotate the reverse
    # through X so the token can tumble between two upright illustrations.
    vertices, indices = cell

    def point(x, y, height, colour):
        return Vector((x,side*height,-side*y)), colour

    def tri(a, b, c):
        n = (b[0]-a[0]).cross(c[0]-a[0])
        if n.length_squared == 0:
            raise ValueError("Degenerate facet")
        n.normalize()
        for p,rgb in (a,b,c):
            v = tuple(p*.001) + tuple(n) + rgb + (.5,.5)
            indices.append(vertices.setdefault(v,len(vertices)))

    def link(inner, outer, closed=True):
        for i in range(0 if closed else 1, len(inner)):
            tri(inner[i-1], outer[i-1], outer[i])
            tri(inner[i-1], outer[i], inner[i])

    return point, tri, link


def plunger(cell):
    # The pad's top is the stroke reference. Its brass lips are recessed
    # below it, clear of the struck rim even as the token tips up.
    point, tri, link = tools(cell,1)
    angles = [i*tau/96 for i in range(96)]
    centre = point(0,0,0,(.014,.009,.015))
    last = None
    # Radius and elevation in mm. The third column is the burnish of
    # each bead, the fourth is the nap of the black velvet between them.
    for radius,y,tone,nap in (
        (85,0,None,.94),(131,0,None,.65),(137,0,None,.12),(139,-1,None,.32),
        (140,-1,.18,0),(142,-.7,.85,0),(145,-3,.50,0),(145,-6,.22,0),
        (143,-7,.12,0),(145,-9,.78,0),(145,-11,.35,0),(140,-14,.09,0),
        (139,-14,None,.18),(137,-17,None,.75),(137,-65,None,1),(137,-80,None,.24),
        (139,-82,.11,0),(143,-84,.84,0),(143,-88,.28,0),(140,-90,.13,0),
        (143,-92,.68,0),(143,-94,.21,0),(137,-96,.06,0),
        (136,-96,None,.25),(136,-150,None,.08)):
        ring = []
        for a in angles:
            if tone is None:
                sheen = .5+.18*cos(2*a+.5)+.09*sin(4*a)+.23*cos(24*a)*(y<0)
                colour = mix((.002,.001,.003),(.039,.021,.035),nap*sheen)
            else:
                colour = gold(tone+.19*sin(2*a+.4)+.15*cos(5*a))
            ring.append(point(*polar(radius,a),y,colour))
        if last:
            link(last,ring)
        else:
            for i in range(len(ring)):
                tri(centre,ring[i-1],ring[i])
        last = ring
    base = point(0,0,-150,(.002,.001,.003))
    for i in range(len(last)):
        tri(base,last[i],last[i-1])


def die(cell, side):
    point, tri, link = tools(cell,side)
    # A lacquered sunburst under the raised relief. Leave a small dark
    # undercut between the enamel and the first polished ring.
    field = (.87,.012,.017) if side > 0 else (.008,.139,.94)
    glint = (1,.092,.025) if side > 0 else (.008,.49,1)
    angles = [i*tau/96 for i in range(96)]
    centre = point(0,0,6,glint)
    last = None
    for r,light in ((56,1),(94,.85),(104,.36),(108,.08)):
        ring = []
        for a in angles:
            gleam = (.5+.5*sin(a+.5))**3
            shade = light*(.76+.12*cos(24*a)+.12*gleam)
            rgb = mix((.016,.001,.011),mix(field,glint,gleam),shade)
            ring.append(point(*polar(r,a),6,rgb))
        if last:
            link(last,ring)
        else:
            for i in range(len(ring)):
                tri(centre,ring[i-1],ring[i])
        last = ring

    for r,h,t in ((109,8,.25),(111,9.5,.91),(113,9.5,.60),(114,7.5,.10),
                  (126,7.5,.24),(128,9,.78),(129,9,.24),(130,10.5,.64),
                  (133,10.5,.85),(136,8.5,.49),(136,6,.13)):
        ring = [point(*polar(r,a),h,gold(t+.22*sin(2*a+.4)+.12*cos(5*a))) for a in angles]
        link(last,ring)
        last = ring

    # Pairs of milled facets run continuously round the equator. Make
    # these real ridges so they also read during the edge-on frames.
    ridges = [i*tau/192 for i in range(192)]
    def milling(h):
        return [point(*polar(136 if i%2 else 137,a),h,gold(.08 if i%2 else .76+.17*sin(3*a)))
                for i,a in enumerate(ridges)]

    ring = milling(5)
    for i in range(len(last)):
        j = 2*i
        tri(last[i-1],ring[j-2],ring[j-1])
        tri(last[i-1],ring[j-1],last[i])
        tri(last[i],ring[j-1],ring[j])
    link(ring,milling(0))

    for i in range(48):
        x,y = polar(120,i*tau/48)
        apex = point(x-.7,y+.8,10.5,LIGHT)
        bead = [point(x+4*cos(a), y+4*sin(a), 7.5,gold(.36+.34*sin(a-.7))) for a in angles[::12]]
        for j in range(len(bead)):
            tri(apex,bead[j-1],bead[j])

    def jewel(outline, x, y):
        centre = point(x,y,10.4,LIGHT)
        outer = [point(u,v,6,BRONZE) for u,v in outline]
        inner = [point(.92*u+.08*x,.92*v+.08*y,8.3,GOLD) for u,v in outline]
        link(inner,outer)
        for j,(u,v) in enumerate(outline):
            # Change hue across the ridge of each branch of the star.
            shine = .97 if j%2 else .43
            p,q = outline[j-1]
            tri(centre, point(.92*p+.08*x,.92*q+.08*y,8.3,gold(shine)),
                point(.92*u+.08*x,.92*v+.08*y,8.3,gold(shine-.16)))

    def star(x, y, r):
        jewel([(x+size*cos(a),y+size*sin(a)) for a,size in zip(angles[::12],(r,r*.36)*4)],x,y)

    if side > 0:
        star(0,0,96)
        for i in range(16):
            if i%4:
                a = i*tau/16
                long = i%2 == 0
                jewel([polar(96 if long else 87,a), polar(65,a+.117), polar(42 if long else 50,a),
                       polar(65,a-.117)], *polar(67,a))
    else:
        # A convex rolled bevel on both curves. Join at a common point
        # at either horn, keeping the dark keyline off the face.
        top = point(34,70,6,GOLD)
        bottom = point(34,-70,6,GOLD)
        rows = []
        for i in range(1,40):
            t = i/40
            a = pi/3 + t*4*pi/3
            left = (-6+80*cos(a),70*sin(a)/sin(pi/3))
            right = (34-60*sin(pi*t),70*cos(pi*t))
            rows.append([point(*mix(left,right,u),6+(h-6)*min(1,10*t,10*(1-t)),gold(tone))
                         for u,h,tone in ((0,6,.09),(.06,8.5,.91),(.22,10,.73),(.67,10.3,.99),
                                          (.93,9,.58),(1,6,.18))])
        for prev,row in zip(rows,rows[1:]):
            link(prev,row,False)
        for j in range(1,len(rows[0])):
            tri(top,rows[0][j-1],rows[0][j])
            tri(bottom,rows[-1][j],rows[-1][j-1])
        for x,y,r in ((43,8,38),(63,58,13),(24,-42,14)):
            star(x,y,r)


if __name__ == "__main__":
    if not bpy.app.background:
        raise RuntimeError("Use background Blender for this export")
    token = ({},[])
    for side in (1,-1):
        die(token,side)
    lift = ({},[])
    plunger(lift)
    cells = {"Token":token,"Plunger":lift}
    export.MODEL = ART.parents[4]/"Build/CrazyWheelStudioPreview/PaydayAssets/Payday.glb"
    export.write_model(cells,None)
    for part,(vertices,indices) in cells.items():
        print(part,len(vertices),"vertices,",len(indices)//3,"triangles")
