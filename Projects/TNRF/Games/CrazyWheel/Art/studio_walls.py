# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_walls.py
#  Description: Form the two banks of bowed studio panels, rolled light channels and individual lamp caps.
# ======================================================================================================================

from math import ceil, cos, pi, sin, tau

import bmesh
import bpy
from mathutils import Vector


WEST, EAST, FRONT, REAR = BOUNDS = (-5.9,6.1,-4.2,7.8)
HEIGHT = 5.0
HALF = 5.7


def shell(collection, clay):
    # The returns share the full wall thickness at the four external corners. The east
    # wall stops at the reveal on both sides, leaving a real opening into the annex.
    def wall(name,x0,x1,y0,y1,z=0):
        v = [(x,y,h) for h in (z,HEIGHT) for x,y in ((x0,y0),(x1,y0),(x1,y1),(x0,y1))]
        faces = [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
        data = bpy.data.meshes.new("Shell | "+name)
        data.from_pydata(v, [], faces)
        data.materials.append(clay)
        data.update()
        collection.objects.link(bpy.data.objects.new(data.name, data))

    wall("North",WEST-.15,EAST+.15,REAR,REAR+.15)
    wall("South",WEST-.15,EAST+.15,FRONT-.15,FRONT)
    wall("West",WEST-.15,WEST,FRONT,REAR)
    wall("East return",EAST,EAST+.15,FRONT,1.20)
    wall("East header",EAST,EAST+.15,1.20,4.90,3.45)
    wall("East wing",EAST,EAST+.15,4.90,REAR)


def cubic(p, a, b, q, n):
    p, a, b, q = map(Vector, (p, a, b, q))
    for i in range(n):
        t = i/n
        yield p.lerp(a,t).lerp(a.lerp(b,t),t).lerp(a.lerp(b,t).lerp(b.lerp(q,t),t),t)


def scrolls(joins):
    # A tight, folded return above the star cabinet opens into broad low sweeps at stage left.
    # Pair each outgoing light channel with a higher one on the same joint behind the wheel.
    for i,(foot, bend, rise, tip_x) in enumerate((
        (1.52, -2.12, 2.18, -2.38), (1.37,-2.30, 2.10,-2.61),
        (1.24, -2.56, 1.98, -2.89), (1.11,-2.86, 1.73,-3.21),
        (.99,  -3.15, 1.39, -3.56), (.86, -3.54, 1.07,-3.95),
        (.73,  -3.95,  .74, -4.42), (.58, -4.40,  .29,-4.92),
        (.41,  -4.86, -.16, -5.34), (.20, -5.47, -.46,-5.68),
    )):
        heel = (-1.81,foot)
        top = 2.73+.185*i+.006*i*i
        tip = Vector((tip_x, top))
        # Round the inside of the hairpin far enough to carry both edges of its metal lip.
        before = tip + (Vector((bend,rise))-tip).normalized()*.105
        after = tip + Vector((.102,.020))
        crown = (-2.11+.201*i, top-.15-.012*i)
        end = joins[10+i]
        points = list(cubic(joins[9-i], (-.45,joins[9-i].y),
                            (-1.52,foot+.04*i-.09), heel, 30))
        points += cubic(heel, (-2.11,foot+.09-.04*i), (bend,rise), before, 76)
        points += cubic(before, before.lerp(tip,.63), after.lerp(tip,.63), after, 10)
        points += cubic(after, (tip_x+.19+.13*i,top+.038+.024*i),
                        (crown[0]+.10+.008*i,top-.014), crown, 46)
        throat = (-2.16+.193*i, 2.39+.17*i+.004*i*i)
        points += cubic(crown, (crown[0]-.037,crown[1]-.082), (throat[0]-.022,throat[1]+.067), throat, 16)
        points += cubic(throat, (throat[0]+.075,throat[1]-.26+.008*i),
                        (-.13,end.y), end, 44)
        points.append(Vector(end))
        yield points


def waves():
    # Each row describes one springing arc, with a progressively later crest towards the ceiling.
    # The low ribs disappear into the floor. The high ones run over the camera's top crop.
    for base, a, b, end in (
        (.05, .05, -1.3, -3.8), (.37, .52, -1.1, -3.0),
        (.54, .94, -.78, -2.6), (.63, 1.29, -.32, -2.4),
        (.69, 1.63, .18, -2.2), (.75, 1.82, .90, -1.9),
        (.80, 1.94, 1.62, -1.6), (.87, 2.02, 2.38, -1.2),
        (.95, 2.13, 2.99, -.59), (1.09, 2.32, 3.32, .31),
        (1.31, 2.51, 3.57, 1.26), (1.58, 2.76, 3.78, 2.17),
        (1.89, 3.04, 3.97, 2.97), (2.18, 3.38, 4.16, 3.64),
        (2.48, 3.70, 4.39, 4.14), (2.79, 4.05, 4.62, 4.60),
        (3.12, 4.38, 4.83, 5.1), (3.48, 4.74, 5.06, 5.6),
        (3.87, 5.10, 5.30, 6.1), (4.27, 5.50, 5.67, 6.6),
    ):
        points = list(cubic((0, base), (1.89, a), (3.32, b), (HALF, end), 100))
        # Ease the initial slope to meet the other bank with a common horizontal tangent.
        # This seam can be seen immediately over the pointer on the tight lens.
        for p in points:
            t = max(0, min(1, (p.x-.066)/.55))
            p.y = base + (p.y-base)*t*t*(3-2*t)
        points.append(Vector((HALF, end)))
        yield points


def build(collection, clay, *, alcove=False):
    if not alcove:
        shell(collection,clay)

    def fold(v):
        # Work on a continuous strip 24 m long. The perimeter is its reflection in
        # the centre of the side walls. At a mitre both planes reach exactly the
        # same depth, including at the crest of the rolled bead.
        s, d, z = v
        a = abs(s)
        mitre = max(0,1-abs(a-6)/.35)
        if a <= 6:
            return (.1+s-(d*mitre if s>0 else -d*mitre),REAR-d,z)
        return (EAST-d if s>0 else WEST+d, REAR-(a-6)-mitre*d,z)

    def patch(name, vertices, faces, lamps=False):
        # Slice every profile on the two fold lines BEFORE bending the sheet.
        # The jambs and lintel also cut through the relief, so the opening stays
        # clear even if a rail is moved on the flat drawing.
        data = bpy.data.meshes.new(name)
        data.from_pydata(vertices, [], faces)
        bm = bmesh.new()
        bm.from_mesh(data)

        def split(axis,value,sign=1,clear=False):
            pos,normal = [0]*3,[0]*3
            pos[axis],normal[axis] = value,sign
            bmesh.ops.bisect_plane(bm, geom=[*bm.verts,*bm.edges,*bm.faces], dist=1e-6,
                                   plane_co=pos,plane_no=normal,clear_inner=clear)

        lo,hi = min(v[0] for v in vertices),max(v[0] for v in vertices)
        if not lamps:
            for x in (-6.35,-6,-5.65,5.65,6,6.35):
                if lo < x < hi:
                    split(0,x)
            split(2,.0002,1,True)
            split(2,HEIGHT,-1,True)
        if not bm.faces:
            bm.free()
            bpy.data.meshes.remove(data)
            return
        for v in bm.verts:
            v.co = fold(v.co)
        # Preserve a sharp line down the backing at each 90 degree corner.
        for edge in bm.edges:
            if all(abs(abs(v.co.x-.1) - (v.co.y-1.8)) < .0001 for v in edge.verts):
                edge.smooth = False
        for face in bm.faces:
            face.smooth = True
        if not alcove:
            reflected = bmesh.ops.duplicate(bm, geom=[*bm.verts,*bm.edges,*bm.faces])['geom']
            for g in reflected:
                if isinstance(g,bmesh.types.BMVert):
                    g.co.y = 3.6-g.co.y
                elif isinstance(g,bmesh.types.BMFace):
                    g.normal_flip()
            if hi>=8.89 and not lamps:
                for y in (1.20,4.90):
                    split(1,y)
                split(2,3.45)
                def doorway(p):
                    return p.x>5.8 and 1.20<p.y<4.90 and p.z<3.45
                bmesh.ops.delete(bm,geom=[f for f in bm.faces if doorway(f.calc_center_median())],
                                 context='FACES')
        # Join each channel to its other half in the centre of the side wall.
        if not lamps:
            seam = [v for v in bm.verts if abs(v.co.y-1.8)<1e-5]
            if seam:
                bmesh.ops.remove_doubles(bm,verts=seam,dist=.00001)
            bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=1e-6)
        bm.to_mesh(data)
        bm.free()
        data.materials.append(clay)
        data.update()
        collection.objects.link(bpy.data.objects.new(name,data))

    def ribbon(name, rows):
        width = len(rows[0])
        faces = [(i, i+1, i+width+1, i+width)
                 for j in range(len(rows)-1) for i in range(j*width, j*width+width-1)]
        patch(name, [point for row in rows for point in row], faces)

    def rail(name, points):
        profile = ((-.036,.001),(-.036,.059),(-.033,.069),(-.026,.074),
                   (.026,.074),(.033,.069),(.036,.059),(.036,.001))
        normals = []
        for j,p in enumerate(points):
            v = points[min(len(points)-1,j+1)]-points[max(0,j-1)]
            normals.append(Vector((0,1 if v.x>0 else -1)) if p.x==0 or abs(p.x)>=11.999
                           else Vector((-v.y,v.x)).normalized())
        ribbon(name+" lip", [[(p.x+w*n.x,d,p.y+w*n.y) for p,n in zip(points,normals)]
                             for w,d in profile])
        # Use true arc length after unfolding. No socket straddles a mitre or
        # protrudes through either edge of the portal casting.
        lengths = [(q-p).length for p,q in zip(points,points[1:])]
        span = sum(lengths)
        spacing = span/ceil(span/(.39 if alcove else .254))
        station = spacing*.5
        vertices, faces = [], []
        for p, q, distance in zip(points,points[1:],lengths):
            while station < distance:
                u,h = p.lerp(q,station/distance)
                station += spacing
                if not .135<h<HEIGHT-.045 or abs(abs(u)-6)<.12 or abs(u)>11.97:
                    continue
                if not alcove and u>8.60 and h<3.74:
                    continue
                start = len(vertices)
                for j,(r,d) in enumerate(((.023,.072),(.023,.080),(.018,.093),(.010,.099))):
                    for k in range(8):
                        t = tau*k/8
                        vertices.append((u+r*cos(t),d,h+r*sin(t)))
                        if j:
                            i = start+(j-1)*8
                            m = (k+1)%8
                            faces.append((i+k,i+m,i+8+m,i+8+k))
                faces.append(tuple(range(start+24,start+32)))
            station -= distance
        if vertices:
            patch(name+" lamps",vertices,faces,True)

    right = list(waves())
    left = list(scrolls([p[0] for p in right]))
    for side, curves in (("Emerald",left),("Raspberry",right)):
        for path in curves:
            for p in path:
                p.x *= 12/HALF
                p.y *= 1.15
            if side == "Raspberry":
                # Meet the reflected continuation at the middle of the east wall
                # with a flat tangent instead of a crease through the high rails.
                for p in path:
                    t = min(1.0, (12-p.x)/1.18)
                    p.y = path[-1].y+(p.y-path[-1].y)*(2-t)*t
        for i,path in enumerate(curves):
            name = f"{side} | {i+1:02d}"
            rail(name,path)
            if i==0:
                continue
            previous = curves[i-1]
            rows = []
            for j in range(9):
                t = j/8
                bulge = (.055 if i%2 else .033)*sin(pi*t)
                rows.append([(v.x,.006+bulge,v.y) for v in
                             (p.lerp(q,t) for p,q in zip(previous,path))])
            ribbon(name+" panel",rows)
    profile = ((0,.118),(.028,.118),(.043,.109),(.045,.090),
               (.070,.090),(.075,.100),(.102,.100),(.109,.095),(.109,0))
    ribbon("Studio | Foot rail", [[(u,d,h) for u in (-12,0,12)] for h,d in reversed(profile)])
