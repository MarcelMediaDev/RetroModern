# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/host_grips.py
#  Description: Sculpt the presenter's hands around the actual pin, microphone and wired switch.
# ======================================================================================================================

"""Model in wrist-relative millimetres. The rig exports in metres, +Y up and +Z towards the lens."""

from math import cos, sin, radians, tau
from mathutils import Vector
from host_swatches import uv

WHITE = (1., 1., 1.)
SCARLET = (1., .022, .018)


class Mesh:
    def __init__(self, parts, name):
        self.verts, self.faces = parts[name] = ({}, [])

    def smooth_skin(self):
        # Keep the low-poly contour, smoothing across all the palm and finger UV seams.
        normals = {}
        for vertex in self.verts:
            normal = normals.setdefault(vertex[:3],Vector())
            normal += Vector(vertex[3:6])
        keys = list(self.verts)
        self.verts.clear()
        remap = []
        for key in keys:
            point = key[:3]
            vertex = point+tuple(normals[point].normalized())+key[6:]
            remap.append(self.verts.setdefault(vertex,len(self.verts)))
        self.faces[:] = [remap[index] for index in self.faces]

    def surface(self, rows, fabric, tint=WHITE, closed=True, ends=True, patch=(0, 0, 1, 1),
                mirror=False, skip=()):
        """Unroll a loft along a seam. Give its two end caps their own planar patches."""
        n = len(rows[0])
        x, y, w, h = patch
        last = len(rows)-1

        def face(a, b, c):
            if mirror:
                b, c = c, b
            normal = (b[0]-a[0]).cross(c[0]-a[0]).normalized()
            if normal.length_squared < .1:
                return
            for p, u, v in (a,b,c):
                xyz = tuple(q*.001 for q in p)
                key = xyz+tuple(normal)+tint+uv(fabric, x+u*w, y+v*h)
                self.faces.append(self.verts.setdefault(key, len(self.verts)))

        def point(i,j):
            t = j/last
            return rows[j][i%n], i/(n if closed else n-1), .08+.84*t if ends else t

        for j in range(last):
            for i in range(n if closed else n-1):
                if (i,j) in skip:
                    continue
                a,b,c,d = point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1)
                face(a,b,c)
                face(c,d,a)
        if ends:
            for j in (0,last):
                if j==0 and ends=='tip' or j==last and ends=='base':
                    continue
                cap = [(p,.5+.34*cos(tau*i/n),(.96 if j else .04)+.036*sin(tau*i/n))
                       for i,p in enumerate(rows[j])]
                if j==0:
                    cap.reverse()
                for i in range(1,n-1):
                    face(cap[0],cap[i],cap[i+1])

    def turned(self, axis, rings, fabric, tint=WHITE, n=12, box=1):
        """Rings give centre and two radii across a milled part."""
        def contour(t):
            return abs(t)**box*(1 if t>=0 else -1)

        rows = []
        for x,y,z,w,d in rings:
            row = []
            for i in range(n):
                a,b = w*contour(cos(i*tau/n)), d*contour(sin(i*tau/n))
                row.append(Vector((x+a,y,z-b) if axis=='Y' else (x+a,y+b,z)))
            rows.append(row)
        self.surface(rows,fabric,tint)

    def dial(self, x,y, sections, fabric, tint=WHITE, n=12):
        self.turned('Z',[(x,y,z,r,r) for z,r in sections],fabric,tint,n)


def hand(mesh, gesture, side, pearl=None):
    # +D runs down the metacarpals, +N points out of the palm and +U towards the index.
    def pt(n,d,u):
        return Vector((side*n,-d,u))

    def skin(rows, patch, ends=True, skip=()):
        mesh.surface(rows,'skin',patch=patch,mirror=side>0,ends=ends,skip=skip)

    peg, mic, remote = gesture=='peg', gesture=='mic', gesture=='remote'
    open_hand = gesture=='open'
    # Open the fingertips clear of the ball first, then relax to Free. This
    # peaks a third of the way through release, including on the end feeds.
    splay = 6.75*pearl*(1-pearl)**2 if pearl is not None else 0
    knuckle = -27.2 if peg else -8 if mic else -13 if remote else 0
    depth = 96 if peg else 80 if mic else 77 if remote else 91
    rows = []
    for d, w, h, shift in [(-22,28,20,0),(10,27,18,0),(35,34,20,.30),(depth-20,39,18,.82)]:
        strip = []
        for sign in (-1,1):
            for i in range(-4,5):
                t = i*.25* -sign
                palm = 5*max(t,0) if d==35 and sign==1 else 0
                strip.append(pt(sign*h*(1-.45*t*t)+shift*knuckle+4*t*t+palm,d-4*t*t,t*w))
        rows.append(strip)
    # The dorsal and palmar landmarks set the height of each knuckle and web.
    skin(rows,(.01,.01,.98,.33),'base',() if remote else ((8,1),(8,2)))
    edge = [-36,-20,-2,17,36]
    root = [depth-11,depth-3,depth+1,depth,depth-4]
    back,front = [],[]
    for j in range(9):
        i,k = j//2, (j+1)//2
        u = (edge[i]+edge[k])*.5
        d = (root[i]+root[k])*.5
        n = knuckle+(3 if open_hand else 1)*(u/36)**2
        back.append(pt(n-(10 if j%2 else 7),d,u))
        front.append(pt(n+(10 if j%2 else 6),d,u))
    skin([rows[-1],back+front[::-1]],(.01,.35,.98,.08),False)

    for i in range(4):
        k=2*i
        first = back[k:k+3]+front[k:k+3][::-1]
        width = (7.6,8.4,9.,9.)[i]
        u = (edge[i]+edge[i+1])*.5
        d = (root[i]+root[i+1])*.5
        n = knuckle+(3 if open_hand else 1)*(u/36)**2
        poses = []
        if open_hand:
            length = (56,72,79,72)[i]
            spread = (-.105,-.041,.012,.105)[i]
            for frac,angle,bend in ((.44,24-5*i,38-6*i),(.32,56-10*i,70-11*i),
                                    (.19,77-12*i,78-12*i),(.05,77-12*i,78-12*i)):
                n+=sin(radians(angle))*length*frac
                d+=cos(radians(angle))*length*frac
                u+=spread*length*frac
                poses.append((n,d,u,radians(bend)))
            if pearl is not None:
                # Pink Slip. Oppose the thumb with the pads of the two long
                # fingers, leaving a window onto the pearl between their tips.
                pinch = (
                    ((13,105,-31,48),(30,111,-32,85),(40,109,-32,112),(43,108,-32,112)),
                    ((10,120,-17,36),(29,133,-21,72),(43,134,-21,98),(46,133,-21,98)),
                    ((-1,126,4,10),(9,149,1,44),(23,157,1,73),(27,158,1,73)),
                    ((3.1,120,31,10),(9.4,142,34,40),(21,151,33,64),(25,153,32,64)),
                )[i]
                lift = (5,11,8,5)[i]*splay
                fan = (-4,-6,0,4)[i]*splay
                poses = [(x+pearl*(n-x)-lift,y+pearl*(d-y),z+pearl*(u-z)+fan,radians(a)+pearl*(bend-radians(a)))
                         for (x,y,z,a),(n,d,u,bend) in zip(pinch,poses)]
        else:
            x,y,r = (0,103,25.6) if peg else (21,84,23.0 if mic else 27.9)
            for angle in (48,106,159,(181,198,206,200)[i]):
                theta = radians(angle-(3-i)*2)
                poses.append((x-r*cos(theta),y+r*sin(theta),u,theta))
        tube = [first]
        for (n,d,u,bend),scale in zip(poses,(1,.91,.78,.46)):
            a,b = width*scale*cos(bend), width*scale*sin(bend)
            tube.append([pt(n+f*a,d-f*b,u+g*scale*width)
                         for f,g in ((-.51,-.89),(-1,0),(-.51,.89),(.55,.89),(1,0),(.55,-.89))])
        skin(tube,(.01+.198*i,.44,.189,.54),'tip')
    if remote:
        mesh.smooth_skin()
        return

    # The thumb leaves the palm at the thenar pad, crosses the shaft and opposes the index.
    base = [row[8] for row in rows[1:]]+[row[9] for row in reversed(rows[1:])]
    if open_hand:
        thumb = [(12,34,46,15),(23,68,57,12),(28,91,54,10),(28,99,53,6)]
        if pearl is not None:
            pinch = ((19,40,45),(38,71,43),(43,96,28),(46,106,24))
            thumb = [(x+pearl*(n-x),y+pearl*(d-y)-5*splay,z+pearl*(u-z),r)
                     for (x,y,z),(n,d,u,r) in zip(pinch,thumb)]
    elif mic:
        thumb = [(16,40,39,16),(35,56,42,12),(48,67,36,10),(49,74,31,6)]
    else:
        thumb = [(-4,42,51,15),(12,69,49,12),(30,82,38,10),(36,89,32,6)]
    tube = [base[::-1]]
    tangent = Vector((0,1,0))
    for i,(n,d,u,r) in enumerate(thumb):
        start = pt(*thumb[i-1][:3]) if i else pt(0,36,32)
        end = pt(*thumb[min(3,i+1)][:3])
        axis = (end-start).normalized()
        tangent = (tangent-axis*axis.dot(tangent)).normalized()
        other = tangent.cross(axis)*side
        tube.append([pt(n,d,u)+r*(tangent*cos(j*tau/6+.30)+other*sin(j*tau/6+.30))
                     for j in range(6)])
    skin(tube,(.81,.44,.18,.54),'tip')
    mesh.smooth_skin()


def microphone(mesh, side):
    # Preserve the centre of the grip in both hands. The narrower grille
    # and short tail leave her face and the cuff clear in the floor camera.
    x,y = 21*side,-84
    mesh.dial(x,y,[(-70,11),(-66,12),(65,14),(76,16),(82,16)],'gold')
    mesh.dial(x,y,[(-78,10),(-75,13),(-66,13),(-64,12)],'black')
    mesh.dial(x,y,[(62,14),(64,15),(68,15),(70,14.8)],'dark')
    mesh.dial(x,y,[(79,16),(81,18),(86,18)],'gold')
    mesh.dial(x,y,[(85,17),(91,22),(100,25),(114,25),(123,21),(130,13),(132,5)],'black')
    mesh.dial(x,y,[(101,25),(103,26),(107,26),(109,25)],'gold')


def handset(mesh):
    mesh.dial(21,-84,[(-53,16),(-49,17),(40,17)],'dark')
    mesh.dial(21,-84,[(-56,16),(-53,21),(-48,21),(-45,17)],'gold')
    mesh.turned('Z',[(21,-116,z,w,d) for z,w,d in
                     [(36,28,54),(40,34,60),(48,34,60),(51,31,56)]],'gold',box=.42)
    mesh.turned('Y',[(21,y,z,w,d) for y,z,w,d in
                     [(-184,0,24,20),(-178,0,31,25),(-155,10,31,34),(-143,25,25,17)]],'gold',box=.50)
    mesh.turned('Y',[(21,y,0,w,w) for y,w in
                     [(-209,7),(-198,9),(-193,12),(-185,12),(-183,30),(-177,33)]],'black',box=.52)
    mesh.dial(20,-132,[(49,31),(51,33),(54,33)],'black')
    mesh.dial(20,-132,[(53,31),(55,32),(57,30)],'gold')


def switch(mesh):
    mesh.dial(20,-132,[(43,26),(65,26),(70,24),(74,16),(75,6)],'white',SCARLET)


def build(parts):
    for name,side in [('Free',-1),('FreeR',1),('Grip',-1),('MicL',-1),('MicR',1),('Remote',1)]:
        mesh = Mesh(parts,name)
        if name.startswith('Mic'):
            hand(mesh,'mic',side)
            microphone(mesh,side)
        elif name=='Remote':
            hand(mesh,'remote',side)
            handset(mesh)
        else:
            hand(mesh,'peg' if name=='Grip' else 'open',side)
    rest = Mesh(parts,'Dock')
    handset(rest)
    switch(rest)
    switch(Mesh(parts,'Switch'))
    Mesh(parts,'Signal').dial(21,-78,[(50,9),(54,10),(56,8)],'white',(1,.82,.11),8)
    thumb = Mesh(parts,'Thumb')
    thumb.turned('Y',[(20,-141,84,6,6),(16,-133,84,10,10),(8,-110,83,11,11),
                      (-6,-78,65,13,14),(-11,-50,42,15,18),(0,-23,20,12,12)],'skin',n=8)
    thumb.smooth_skin()
    thumb.turned('Z',[(17,-132,91,6,7),(17,-132,95,4.5,6)],'pink',n=6)
    Mesh(parts,'Lead').turned('Y',[(0,-10,0,4,4),(0,1010,0,4,4)],'black',n=6)
