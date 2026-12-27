# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_access.py
#  Description: Fit the Pink Slip stair into the actual aisle and check access to every feed position.
# ======================================================================================================================

from math import cos, sin, tau

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


GROUP = "06   Pink Slip   |   drop"
LEFT, RIGHT = -.403,.16
TURN, REAR = 5.13,5.884
RISE, RUN, COUNT = .162,.285,6
HEIGHT = COUNT*RISE


def replace(scene):
    group = scene.collection.children[GROUP]
    pivot = next(o for o in group.objects if o.type == 'EMPTY')
    clay = group.objects["Pink Slip | Back box"].data.materials[0]
    for obj in list(group.objects):
        if obj.name.startswith(("Pink Slip | Riser","Pink Slip | Tread","Pink Slip | Landing")):
            bpy.data.objects.remove(obj,do_unlink=True)

    # Climb parallel to the aisle. A stair aligned with the cabinet would
    # run into the rear wall before reaching the left-hand feed position.
    to_local = pivot.matrix_world.inverted()
    def panel(name,outline,bottom,top,bevel=.006):
        name = "Pink Slip | "+name
        mesh = bpy.data.meshes.new(name)
        n = len(outline)
        vertices = [(x,y,z) for z in (bottom,top) for x,y in outline]
        faces = [tuple(reversed(range(n))),tuple(range(n,2*n))]
        for i in range(n):
            j = (i+1)%n
            faces.append((i,j,j+n,i+n))
        mesh.from_pydata(vertices,[],faces)
        mesh.materials.append(clay)
        mesh.update()
        obj = bpy.data.objects.new(name,mesh)
        obj.parent = pivot
        # Keep the bounds aligned with the aisle and still follow the
        # machine as a unit if the whole assembly is repositioned.
        obj.matrix_parent_inverse = to_local
        group.objects.link(obj)
        bevel_mod = obj.modifiers.new("Rolled edge",'BEVEL')
        bevel_mod.width,bevel_mod.segments = bevel,3
        obj.modifiers.new("Panel normals",'WEIGHTED_NORMAL')

    for i in range(1,COUNT):
        y = TURN-(COUNT-i)*RUN
        h = i*RISE
        def rect(margin,front,end):
            return [(LEFT+margin,front),(RIGHT-margin,front),(RIGHT-margin,end),(LEFT+margin,end)]
        panel(f"Riser {i}",rect(.006,y,y+RUN),0,h-.023)
        panel(f"Tread {i}",rect(0,y-.009,y+RUN-.009),h-.023,h)
        panel(f"Riser {i} grip",rect(.016,y+.028,y+RUN-.032),h,h+.002,.0008)

    # A single level deck wraps around the rear of the machine. Trim its
    # outside corner to the wall while retaining the full width of the turn.
    def board(x,y):
        return (pivot.matrix_world @ Vector((x,y,0))).xy

    a,b = board(-1.1,.992),board(1.03,.992)
    cut = a.lerp(b,(REAR-a.y)/(b.y-a.y))
    outline = [(LEFT,TURN),(RIGHT,TURN),board(-.965,.071),board(-.965,.301),
               board(1.03,.301),b,cut,(LEFT,REAR)]
    # Recess the supporting plinth around the back edge of the foot rail.
    base = outline.copy()
    base[2:5] = [board(-.99,.071),board(-.99,.373),board(1.03,.373)]
    panel("Riser landing",base,0,HEIGHT-.027)
    panel("Landing",outline,HEIGHT-.027,HEIGHT)
    bpy.context.view_layer.update()


def verify(scene):
    # Probe the installed geometry, including the actual positions of the
    # angled neighbouring cabinet, the bent wall channels and sign supports.
    group = scene.collection.children[GROUP]
    pivot = next(o for o in group.objects if o.type == 'EMPTY')
    matrix = pivot.matrix_world
    obstacles = []
    deck = []
    for collection in scene.collection.children:
        if collection.name.split()[0] not in ("03","04","06","08b"):
            continue
        for obj in collection.objects:
            if obj.type == 'MESH':
                if obj.name.startswith(("Pink Slip | Riser","Pink Slip | Tread","Pink Slip | Landing")):
                    deck.append(obj)
                else:
                    obstacles.append(obj)

    def tree(objects):
        vertices,faces = [],[]
        for obj in objects:
            offset = len(vertices)
            transform = obj.matrix_world
            vertices.extend(transform @ v.co for v in obj.data.vertices)
            faces.extend(tuple(offset+i for i in t.vertices) for t in obj.data.loop_triangles)
        return BVHTree.FromPolygons(vertices,faces,all_triangles=True)

    wall,stairs = tree(obstacles),tree(deck)
    assert not stairs.overlap(wall), "Landing or steps intersect the set"

    def clear(pos,radius):
        point,_,_,distance = wall.find_nearest(pos,radius)
        assert point is None, (pos,radius,point,distance)

    def presenter(x,y,ground):
        # 1.75 m standing height and a 46 cm shoulder envelope.
        for h,r in ((.16,.15),(.4,.17),(.66,.16),(.92,.185),(1.19,.20),(1.405,.23),(1.63,.12)):
            clear(Vector((x,y,ground+h)),r)

    def station(x,y,ground):
        presenter(x,y,ground)
        for i in range(12):
            p = Vector((x+.114*cos(i*tau/12),y+.126*sin(i*tau/12),ground+.04))
            hit = stairs.ray_cast(p,(0,0,-1),.06)[0]
            assert hit and abs(hit.z-ground)<.003,(p,hit)

    halfway = (LEFT+RIGHT)*.5
    for i in range(COUNT):
        station(halfway,TURN+(i-COUNT+1.5)*RUN,(i+1)*RISE)
        for j in range(8):
            step = i+j/8
            presenter(halfway,TURN+(step-COUNT+1)*RUN,step*RISE)
    start = Vector((halfway,TURN+.5*RUN))
    turn = Vector((halfway,5.615))
    entry = (matrix @ Vector((-1.045,.551,0))).xy
    end = (matrix @ Vector((.78,.551,0))).xy
    for a,b in ((start,turn),(turn,entry),(entry,end)):
        for i in range(33):
            p = a.lerp(b,i/32)
            station(p.x,p.y,HEIGHT)

    for i in range(13):
        feed = group.objects[f"Pink Slip | Feed {i+1:02d}"]
        x = feed.location.x
        foot = matrix @ Vector((x,.551,0))
        station(foot.x,foot.y,HEIGHT)
        # At full extension the lean brings the shoulder 32 cm ahead
        # of the standing mark. Include the length to the fingertip grip.
        shoulder = Vector((x,.271,HEIGHT+1.435))
        hand = Vector((x,-.343,2.490))
        assert (hand-shoulder).length < .282+.253+.132
        for j in range(45):
            clear(matrix @ shoulder.lerp(hand,j/44),.038)
        for j in range(16):
            clear(matrix @ Vector((x,hand.y,hand.z-.022*j)),.025)
    print("Access checked",COUNT,"rises",HEIGHT,"m deck, 13 hand and ball paths")
