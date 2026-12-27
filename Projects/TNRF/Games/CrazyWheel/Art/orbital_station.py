# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/orbital_station.py
#  Description: Model the orbital railway, tracking dish and observation dome behind the Blast Off wheel.
# ======================================================================================================================

"""Wheel-local metres, Y up. The bridge and the presenter occupy the foreground."""

from math import cos, sin, tau

import numpy as np


NAVY, SHADE, PEARL, WHITE = "151738", "525589", "c2d4f3", "fff9ef"
BRONZE, GOLD, LEMON = "803523", "ffad41", "fff3a9"
GLASS, OCEAN, ICE, LAMP = "101641", "137ccb", "39ecf9", "d6ffff"
CORAL, RUBY = "ff493a", "981539"
UP = (0, 1, 0)
CENTRE = 1.56


def unit(v):
    return v / np.linalg.norm(v)


def build(parts, solid):
    vertex, ink, quad = (parts[name] for name in ("vertex", "ink", "quad"))

    def join(a, b):
        for i in range(len(a)):
            quad(solid, a[i-1], a[i], b[i], b[i-1])

    def frame(axis):
        n = unit(np.array(axis, dtype=float))
        u = unit(np.cross(n, (0, 0, -1) if abs(n[2]) < .95 else (-1, 0, 0)))
        return n, u, np.cross(n, u)

    def turn(origin, profile, count=24, axis=UP):
        # Revolve from the underside to the crown. Profiles with matching
        # first and final sections form open-centred docking collars.
        n, u, v = frame(axis)
        directions = []
        for i in range(count):
            a = tau * i / count
            gloss = .72 + .25*cos(a-.4) + .59*max(0, cos(4*a+.3))**12
            directions.append((u*cos(a) + v*sin(a), gloss))
        last = None
        for h, r, colour in profile:
            hub = origin + n*h
            row = [vertex(*(hub + ray*r), ink(colour, 1 if r==0 or colour in (LAMP, ICE) else k))
                   for ray, k in directions]
            if last:
                join(last, row)
            last = row

    def shaft(p, q, width, colour, count=8):
        d = np.subtract(q, p)
        h = np.linalg.norm(d)
        turn(p, [(0,0,colour), (0,width,colour), (h,width,colour), (h,0,colour)], count, d)

    def pipe(path, radius, colour, count=8):
        points = np.asarray(path)
        for j,p in enumerate(points):
            axis = points[min(j+1,len(path)-1)]-points[max(0,j-1)]
            n = unit(axis)
            if j==0:
                _,u,v = frame(n)
            else:
                u = unit(u-n*np.dot(n,u))
                v = np.cross(n,u)
            row = [vertex(*(p+radius*(u*cos(t)+v*sin(t))),ink(colour,.75+.35*cos(t)))
                   for t in (i*tau/count for i in range(count))]
            if j==0:
                join([vertex(*p,ink(colour))]*count,row)
            else:
                join(last,row)
            last = row
        join(last,[vertex(*points[-1],ink(colour))]*count)

    def bead(p, radius, colour):
        turn(p, [(-radius,0,colour), (-.46*radius,.89*radius,colour),
                 (.46*radius,.89*radius,colour), (radius,0,colour)], 10)

    def annulus(p, axis, r, width, count=48):
        # Rolled brass lips on a cyan edge-lit docking hoop.
        section = [(-1,0,BRONZE), (-1,.7,GOLD), (-.7,1,LEMON), (-.45,1,GOLD),
                   (-.38,.94,ICE), (.38,.94,ICE), (.45,1,LEMON), (.8,1,GOLD),
                   (1,.7,BRONZE), (1,-.6,NAVY), (.7,-1,OCEAN), (-.7,-1,ICE),
                   (-1,-.7,GOLD), (-1,0,BRONZE)]
        turn(p, [(x*width,r+y*width,c) for x,y,c in section], count, axis)

    # One continuous elevated railway passes beneath the wheel. Its ends
    # curve forward into the bays so the camera can see the parallax.
    def rail(z, x=0, y=0):
        bend = .0022*max(0,abs(z)-18)**3
        return (10.92-.0128*z*z+bend+x, -1.46+.009*z*z+y, CENTRE+z)

    section = [(-.69,-.24,BRONZE), (-.47,-.54,NAVY), (.46,-.54,SHADE),
               (.68,-.24,PEARL), (.68,.28,WHITE), (.44,.47,GOLD),
               (-.44,.47,LEMON), (-.69,.28,PEARL), (-.69,.20,SHADE),
               (-.71,.16,ICE), (-.71,.07,LAMP), (-.69,.03,GLASS),
               (-.69,-.16,NAVY)]
    previous = None
    for z in range(-28,29):
        ring = [vertex(*rail(z,x,y),ink(c)) for x,y,c in section]
        if previous:
            join(previous,ring)
        else:
            first = ring
        previous = ring
    for ring,z in ((first[::-1],-28),(previous,28)):
        centre = vertex(*rail(z),ink(NAVY))
        for i in range(len(ring)):
            quad(solid,centre,ring[i-1],ring[i],centre)
    pipe([rail(z,-.28,-1.23) for z in range(-28,29,2)],.092,GOLD)
    for z in range(-28,28,2):
        for end in (z,z+2):
            shaft(rail(end+.045*(z+1-end),-.28,-1.21),rail(z+1,-.28,-.45),.088,PEARL)
        shaft(rail(z,-.73,-.1),rail(z+.48,-.73,-.1),.046,LEMON)

    def pier(side):
        # Mount the drive on rear clevises. Nothing passes through the
        # open wheel spokes or through the footprint of the launch pad.
        axle = (10.60, 5.24, CENTRE+7.4*side)
        for z in (8, 12):
            foot = rail(side*z)
            shaft(foot, axle, .39, SHADE, 14)
            a, b = np.array(foot), np.array(axle)
            for dz,c in ((-.20,GOLD), (0,ICE), (.20,WHITE)):
                shift = (-.367,0,dz)
                shaft(a+shift,b+shift,.083,c)
            turn(foot, [(-1.5,0,GOLD), (-1.24,.44,GLASS), (-.91,.65,OCEAN),
                        (-.83,.66,ICE), (-.70,.7,NAVY), (-.50,.87,GOLD),
                        (.38,.87,PEARL), (.47,.84,WHITE), (.61,.59,SHADE), (.61,0,NAVY)])
        turn(axle, [(-.33,0,NAVY), (-.33,.86,GLASS), (-.26,1,GOLD),
                    (.13,1,LEMON), (.18,.87,CORAL), (.86,.87,RUBY),
                    (.98,.79,PEARL), (1.09,.58,WHITE), (1.09,0,SHADE)], axis=(-1,0,0))

    def windows(x, y, z, radius, height, count):
        # A dark strip of glass interrupted by narrow vertical mullions.
        for i in range(count):
            t = tau*i/count
            a = x-radius*cos(t)
            b = z+radius*sin(t)
            shaft((a,y,b), (a,y+height,b), .049, GOLD if i%4==0 else PEARL, 6)

    def tower(side, height):
        z = 19.5 * side
        x, floor, z = rail(z)
        base = (x, floor, z)
        turn(base, [(-4.01,0,GLASS), (-3.8,.60,OCEAN), (-3.67,.85,ICE),
                    (-3.30,.89,GLASS), (-3.26,1.15,GOLD), (-2.86,1.19,RUBY),
                    (-2,1.72,CORAL), (-1.62,1.78,GOLD), (-1.53,1.89,LEMON),
                    (-1.24,1.91,NAVY), (-.63,2.46,PEARL), (-.51,2.72,WHITE),
                    (-.35,2.78,SHADE), (-.29,2.78,ICE), (.09,2.78,ICE),
                    (.15,2.76,GLASS), (.31,2.76,GOLD), (.42,2.61,LEMON),
                    (.57,1.97,WHITE), (.68,1.22,SHADE), (1.13,.94,NAVY),
                    (height-.92,.72,PEARL), (height-.34,1.62,SHADE),
                    (height,1.67,GOLD), (height,0,LEMON)], 36)
        for i in range(8):
            a = tau*i/8
            def post(r,h):
                return x-r*cos(a),floor+h,z+r*sin(a)
            shaft(post(1.81,.45),post(.92,height*.55),.13,WHITE)
            shaft(post(.92,height*.55),post(1.55,height-.10),.11,GOLD)
        windows(x,floor-.45,z,2.78,.61,24)
        return np.array([x,floor+height,z])

    for side in (-1,1):
        pier(side)

    # Port tracking dish, tilted towards the stars above the dial.
    base = tower(-1, 5.4)
    turn(base, [(-.32,0,NAVY), (-.32,1.8,BRONZE), (-.04,2.3,PEARL),
                (.14,2.3,GOLD), (.25,2.1,LEMON), (.32,.88,SHADE),
                (1.2,.69,NAVY), (1.2,0,ICE)], 32)
    pivot = base + (0,1.04,0)
    axis, u, v = frame((-.62,.77,.50))
    turn(pivot, [(-.51,0,GLASS), (-.39,.84,RUBY), (.32,1.71,CORAL),
                 (.41,1.72,GOLD), (.50,2.05,SHADE), (.86,2.80,PEARL),
                 (1.51,3.62,WHITE), (1.68,3.69,GOLD), (1.81,3.62,LEMON),
                 (1.81,3.42,WHITE), (1.71,3.32,ICE), (1.58,3.26,OCEAN),
                 (1.13,2.62,GLASS), (.92,2.11,OCEAN), (.79,1.51,GLASS),
                 (.73,1.18,ICE), (.63,.52,SHADE), (.60,0,NAVY)], 40, axis)
    focus = pivot+axis*4.32
    for i in range(6):
        a = tau*i/6
        spoke = u*cos(a)+v*sin(a)
        shaft(pivot+axis*1.78+3.51*spoke, focus, .043, GOLD)
    shaft(pivot,focus,.11,LEMON)
    bead(focus,.39,CORAL)
    bead(focus+axis*.27,.19,LAMP)

    # Starboard glass observation deck, its ring tilted like Saturn.
    deck = tower(1,8.35)
    x,y,z = deck
    turn(deck, [(-1.2,0,GLASS), (-1.2,1.35,NAVY), (-.60,2.69,SHADE),
                (-.24,3.51,PEARL), (-.15,3.65,WHITE), (.01,3.72,GOLD),
                (.10,3.72,LEMON), (.22,3.54,BRONZE), (.32,3.01,NAVY),
                (.49,2.81,OCEAN), (1.18,2.73,GLASS), (1.26,2.92,ICE),
                (1.37,3.12,WHITE), (1.53,3.09,PEARL), (1.8,2.36,SHADE),
                (1.83,2.13,GOLD), (2.09,2.1,LEMON), (2.22,1.93,GLASS),
                (2.37,1.86,OCEAN), (2.85,1.72,ICE), (3.31,1.39,GLASS),
                (3.67,.89,OCEAN), (3.81,.29,LAMP), (3.81,0,WHITE)], 40)
    windows(x,y+.29,z,2.80,1.05,32)
    for i in range(12):
        angle = i*tau/12
        rib = [deck + (-1.91*cos(angle),2.10,1.91*sin(angle))]
        for j in range(1,5):
            a = j*tau/20
            rib.append(deck + (-1.91*cos(angle)*cos(a),2.1+1.79*sin(a),1.91*sin(angle)*cos(a)))
        rib.append(deck + (-.21*cos(angle),3.88,.21*sin(angle)))
        pipe(rib,.048,GOLD,6)
    annulus(deck+(0,.36,0),(.80,1,.45),4.63,.118)
    turn(deck, [(3.68,0,SHADE), (3.70,.42,RUBY), (3.95,.48,CORAL),
                (4.27,.25,GOLD), (8.36,.045,LEMON), (8.36,0,ICE)], 14)
    for h,r,c in ((5.2,.39,CORAL), (5.83,.20,LEMON), (8.4,.14,LAMP)):
        bead(deck+(0,h,0),r,c)
