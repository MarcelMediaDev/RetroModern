# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_floor.py
#  Description: Lay out the two sweeping stage inlays and their rolled brass borders as a continuous floor.
# ======================================================================================================================

from math import cos, pi, sin

import bpy


def build(collection, clay, bounds, *, span=1):
    # Follow both crescents from the front join to the rear. The tight foreshortening
    # of the broadcast lens brings their tips together below the wheel's foot.
    steps = 128
    angles = [pi*i/steps for i in range(steps+1)]
    angles[1], angles[-2] = .005, pi-.005

    def piece(label, vertices, faces):
        name = "Stage | " + label
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(vertices, [], faces)
        mesh.materials.append(clay)
        mesh.update()
        collection.objects.link(bpy.data.objects.new(name, mesh))

    for side, finish in ((-1, "Emerald"), (1, "Raspberry")):
        def course(width, depth, z=0):
            # A slight diagonal through the two joins keeps the arcs flowing into
            # the wall. Both ends share coordinates down to the last vertex.
            return [(.06*cos(a) + side*width*span*sin(a), .65-depth*cos(a), z)
                    for a in angles]

        def strip(label, rows):
            vertices = [v for row in rows for v in row]
            faces = []
            stride = steps + 1
            for j in range(len(rows)-1):
                for i in range(j*stride, j*stride + steps):
                    quad = (i, i+stride, i+stride+1, i+1)
                    faces.append(quad if side > 0 else quad[::-1])
            piece(finish + " " + label, vertices, faces)

        def border(label, width, depth):
            # Cut a fine shadow line either side of the polished metal. The
            # entire profile fits below z=0, including the crown of each lip.
            profile = ((0, 0), (.006, -.009), (.010, -.009), (.013, -.003),
                       (.017, 0), (.044, 0), (.048, -.003), (.051, -.009),
                       (.055, -.009), (.061, 0))
            rows = [course(width+d, depth+d, z) for d, z in profile]
            strip("brass " + label, rows)
            return rows[0], rows[-1]

        centre, inner = border("inner", 1.53, 1.17)
        outer, apron = border("outer", 2.39, 1.264)
        edge, surround = border("perimeter", 2.98, 1.40)
        fan = [(0, i+1, i+2) if side > 0 else (0, i+2, i+1) for i in range(steps)]
        piece(finish + " centre porcelain", [(0, .65, 0)] + centre, fan)

        def joint(row):
            return [(x, y, -.006 if i in (0, steps) else z)
                    for i, (x, y, z) in enumerate(row)]

        strip("crescent", [inner, joint(course(1.61, 1.237)),
                           joint(course(2.37, 1.258)), outer])
        strip("porcelain apron", [apron, edge])

        # The wheel is forward of the centre. Keep the two inlays on their
        # original mark while running the surrounding tile to all four walls.
        west, east, front, rear = bounds
        boundary = []
        for a in angles:
            r = 1/max(sin(a), abs(cos(a)))
            boundary.append(((east if side > 0 else west)*r*sin(a),
                             (front+rear)/2 - (rear-front)/2*r*cos(a), 0))
        strip("surround", [surround, boundary])
