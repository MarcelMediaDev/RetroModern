# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/orbital_craft.py
#  Description: Build the enamel rocket, relay satellite, tumbling rocks and shooting star for Blast Off.
# ======================================================================================================================

"""The camera looks along +X. The miniature ships travel nose first along +Z."""

from math import cos, sin, tau
from random import Random


def build(parts, rocket, satellite, rocks, shooting):
    vertex, quad, ink = (parts[key] for key in ("vertex", "quad", "ink"))

    def face(mesh, a, b, c, d=None):
        # The flyover sees both sides of the fins, panels and star trails.
        d = c if d is None else d
        quad(mesh, a, b, c, d)
        quad(mesh, a, d, c, b)

    def join(mesh, first, last):
        for i in range(len(first)):
            face(mesh, first[i-1], first[i], last[i], last[i-1])

    def turn(mesh, point, profile, n=20):
        # Paint the key and reflected airlock lights around each lathed surface.
        previous = None
        for z, r, colour in profile:
            row = []
            for i in range(n):
                a = tau*i/n
                k = .59 + .40*sin(a+.51) + .91*max(0, cos(2*a-1.18))**12
                k += .49*max(0, cos(4*a+.43))**16
                row.append(vertex(*point(-r*cos(a), r*sin(a), z), ink(colour, k if r else 1)))
            if previous:
                join(mesh, previous, row)
            previous = row

    # A spun aluminium stern, ivory pressure hull and long red ogive.
    def forward(x, y, z):
        return x, y, z

    turn(rocket, forward, [
        (-1.50, 0, "fbffff"), (-1.50, .213, "99ffff"), (-1.50, .228, "ffa544"),
        (-1.46, .252, "ffdc66"), (-1.40, .245, "8c441b"), (-1.19, .174, "42265e"),
        (-1.18, .189, "ffbe52"), (-1.13, .205, "fff4b6"), (-1.09, .251, "941032"),
        (-.82, .322, "ff3046"), (-.73, .35, "ff5740"), (-.721, .372, "964119"),
        (-.694, .378, "fff6ba"), (-.655, .382, "ffb12e"), (-.646, .369, "8c3f13"),
        (-.628, .371, "e7faff"), (-.32, .42, "fff1d8"), (.07, .43, "fffceb"),
        (.405, .401, "faf4db"), (.414, .416, "c66a27"), (.445, .414, "fff6a1"),
        (.49, .403, "ffc346"), (.497, .39, "a31020"), (.716, .35, "ff303d"),
        (.928, .293, "ff2a2f"), (1.16, .198, "f42144"), (1.39, .073, "be1530"),
        (1.413, .069, "ffdb62"), (1.5, 0, "fff78a")
    ], 24)

    # Convex smoked-glass cabin windows with rolled bezels and a glint.
    for z, r, x in ((-.404, .118, -.419), (.048, .195, -.437)):
        def window(u, v, h):
            return x-h*r, .027+v*r, z+u*r

        turn(rocket, window, [
            (-.40, .96, "5c3645"), (-.06, 1, "723615"), (.01, .98, "fc9935"),
            (.072, .87, "fff39c"), (.06, .805, "d66013"), (.012, .736, "131838"),
            (.042, .687, "005897"), (.119, .572, "00d6ee"), (.197, .42, "2287ee"),
            (.242, 0, "0d2259")
        ])
        face(rocket, *(vertex(*window(u, v, .264), ink("eaffff")) for u, v in
                       ((-.415, .20), (-.23, .482), (.089, .472), (-.21, .286))))

    # Sweep the thick fin roots down to pinched tail tips. The side pair
    # sit a little below the centre line to keep both windows clear.
    for angle in (0, tau/2, .287*tau, -.287*tau):
        last = None
        for h, back, front, w in (
            (.168, -1.156, -.80, .057), (.33, -1.246, -.514, .080),
            (.47, -1.367, -.66, .075), (.637, -1.456, -.879, .060),
            (.764, -1.480, -1.073, .039), (.854, -1.479, -1.239, .024),
            (.903, -1.435, -1.335, .014)
        ):
            row = []
            for side, t, c in ((0, 0, "571831"), (-1, .13, "a70638"), (-1, .77, "fe3b44"),
                               (-.79, .89, "ff9944"), (0, 1, "fff0a3"), (.79, .89, "ff9944"),
                               (1, .77, "fe3b44"), (1, .13, "a70638")):
                row.append(vertex(h*sin(angle)+w*side*cos(angle), h*cos(angle)-w*side*sin(angle),
                                  back+t*(front-back), ink(c)))
            if last:
                join(rocket, last, row)
            last = row
        for i in range(1, len(last)-1):
            face(rocket, last[0], last[i], last[i+1])

    # Exhaust diamonds run out to -2.65 m behind the 3 m hull.
    turn(rocket, forward, [
        (-1.495, .195, "ffffdb"), (-1.566, .22, "ff922a"), (-1.672, .163, "fff35b"),
        (-1.793, .188, "f1ffff"), (-1.941, .113, "2eefff"), (-2.109, .14, "1797ff"),
        (-2.384, .067, "4740fc"), (-2.65, 0, "773bd7")
    ], 14)

    # The relay drum sits on a gold axle between two photovoltaic wings.
    turn(satellite, forward, [
        (-.57, 0, "ffeda1"), (-.57, .064, "ffb827"), (-.32, .071, "c65522"),
        (-.315, .228, "171842"), (-.29, .276, "ffb93e"), (-.24, .288, "fff1ae"),
        (-.23, .259, "9f4015"), (-.212, .257, "f2f9ff"), (.209, .257, "f2f9ff"),
        (.225, .26, "a95714"), (.243, .288, "ffefa9"), (.291, .276, "ffbe33"),
        (.317, .226, "191940"), (.326, .074, "be561b"), (.57, .064, "ffea75"),
        (.57, 0, "714228")
    ], 16)

    for sign in (-1, 1):
        def panel(x, y, z, c):
            return vertex(x+.22*y, y, sign*z, ink(c))

        for side in (-1, 1):
            def pane(z1, z2, y1, y2, x, a, b):
                face(satellite, panel(side*x, y1, z1, a), panel(side*x, y2, z1, b),
                     panel(side*x, y2, z2, b), panel(side*x, y1, z2, a))

            pane(.444, 1.49, -.362, .362, .022, "a84418", "fff395")
            pane(.478, 1.457, -.33, .33, .027, "ffb837", "fff3ac")
            for i in range(6):
                for j in range(4):
                    z, y = .486+i*.161, -.322+j*.162
                    pane(z, z+.149, y, y+.152, .032, "111833",
                         ("5649d6", "228fea", "67f2ff", "3379de")[(i+j)%4])
        def edge(y, z):
            return panel(-.022, y, z, "ffcb53"), panel(.022, y, z, "fff39b")
        corners = [edge(y, z) for y, z in ((-.362, .444), (.362, .444), (.362, 1.49), (-.362, 1.49))]
        for i, (a, b) in enumerate(corners):
            c, d = corners[i-1]
            face(satellite, a, b, d, c)

    def dish(u, v, h):
        return -.6*h+.8*u, .173+.8*h+.6*u, v

    turn(satellite, dish, [
        (0, .105, "1f2955"), (.211, .080, "ffffc3"), (.245, .184, "af6c45"),
        (.29, .286, "fdf4e3"), (.394, .418, "a6daff"), (.419, .438, "ffa620"),
        (.445, .437, "fff69c"), (.425, .396, "d28124"), (.356, .277, "fffaca"),
        (.312, .113, "ffca4b"), (.316, .023, "9a4523"), (.573, .014, "fff2b2"),
        (.591, .050, "e71842"), (.648, .058, "ff7a39"), (.689, 0, "fffee0")
    ], 24)
    turn(satellite, lambda x, z, h: (x, -h, z), [
        (.21, .105, "1f1555"), (.327, .078, "ffca38"), (.366, .049, "fffdc7"),
        (.374, .016, "a9e7ed"), (.68, .011, "ffbf63"), (.706, .046, "26f8ff"),
        (.752, 0, "8fffff")
    ], 12)

    # Rotate the latitude rows independently to give each asteroid an
    # uneven silhouette. Each triangle catches a different painted rim light.
    rng = Random(5773)
    for x, y, z, radius in (
        (-.03, .055, -.116, .67), (.22, .387, .96, .312), (-.454, -.65, .528, .245),
        (.66, -.50, -.818, .216), (.125, .688, -.864, .169), (-.34, .382, 1.21, .111),
        (.46, -.089, -1.239, .093)
    ):
        last = None
        lean = rng.uniform(-.45, .45)
        squash = rng.uniform(.64, .91)
        for j in range(7):
            row = []
            phase = rng.random()*.44
            for i in range(11):
                a = phase+tau*i/11+rng.uniform(-.11, .11)
                latitude = (j-3)*tau/12
                if 0 < j < 6:
                    latitude += rng.uniform(-.16, .16)
                    r = radius*rng.uniform(.78, 1.13)
                    edge = r*cos(latitude)
                else:
                    r, edge = radius, 0
                height = r*sin(latitude)
                row.append((x+edge*cos(a), y+squash*height, z+edge*sin(a)+lean*height))
            if last:
                for i in range(len(row)):
                    for a, b, c in ((row[i-1], row[i], last[i]), (last[i-1], row[i-1], last[i])):
                        if a == b or a == c or b == c:
                            continue
                        light = rng.uniform(.47, 1.63)
                        height = ((a[1]+b[1]+c[1])/3-y)/(radius*squash)
                        edge = ((a[2]+b[2]+c[2])/3-z)/radius
                        if height > .64-.33*edge:
                            colour = "ffb376"
                        elif abs(edge) > .73:
                            colour = "72c4ff"
                        elif height > .44:
                            colour = "ce8eac"
                        elif height > -.07:
                            colour = "9066af"
                        else:
                            colour = "382c69"
                        face(rocks, *(vertex(*point, ink(colour, light)) for point in (a, b, c)))
            last = row

    # Bevel a radiant eight-point head and pull the three tails to fine points.
    for side in (-1, 1):
        centre = vertex(side*.112, 0, 0, ink("fffecd"))
        points = []
        for i in range(16):
            r = (.27, .085, .162, .085)[i%4]
            points.append(vertex(0, r*cos(tau*i/16), r*sin(tau*i/16),
                                 ink("ffdd47" if i%2 else "ff8c15")))
        for i in range(16):
            face(shooting, centre, points[i-1], points[i])
    for trail in (-1, 0, 1):
        last = None
        for t, width, colour in ((0, .077, "fffcd1"), (.17, .065, "9effff"), (.49, .039, "14cfff"),
                                 (.76, .022, "384dfc"), (1, 0, "802aed")):
            z = -.046-t*(1.684-.43*abs(trail))
            y = trail*(.072+.11*t+.134*t*t)
            row = [vertex(0, y+sign*width*(.38 if trail else 1), z, ink(colour)) for sign in (-1, 1)]
            if last:
                face(shooting, last[0], last[1], row[1], row[0])
            last = row
