# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/drum_export.py
#  Description: Cast the pre-spin symbols around both axles and group the marquee lamps by chase height.
# ======================================================================================================================

from math import cos, hypot, sin, tau

import bpy
from mathutils import Vector

from export import y_up


# Facing the presenter at index 0. Positive local X advances the chosen
# symbol down the glass. The nonuniform housing scale lives on the parent.
OUTCOMES = ("Payday",10,"The Vault",5,"Pink Slip",2,"Blast Off",1)
MULTIPLIERS = (2,3,5,4,8,12,15,20,25,10)
AXLES = ("Outcome","Multiplier")
LAMPS = tuple(f"ReelLight{wing}{row}" for wing in "LR" for row in range(3))
PARTS = tuple(label+"Drum" for label in AXLES)+LAMPS
RADIUS = .326


def part(obj):
    if obj.parent and obj.parent.name in ("Reels | Outcome axle","Reels | Multiplier axle"):
        return None
    if obj.name.endswith(" lamp"):
        # Three columns of bulbs have staggered starting heights.
        row = round((obj.location.z+.218)/.11)
        return "ReelLight"+obj.name.split()[-3][0]+str(row%3)
    return "Reels"


def tone(rgb, gain):
    return tuple(max(0,min(1,c*gain)) for c in rgb)


def append(cell,p,n,rgb):
    vertices,indices = cell
    v = tuple(p)+tuple(n)+tuple(rgb)+(.5,.5)
    indices.append(vertices.setdefault(v,len(vertices)))


def drum(cell,source):
    # Keep the study's lathed porcelain, pinstripes and rounded brass shoulders.
    mesh = source.data
    for tri in mesh.loop_triangles:
        mat = source.material_slots[tri.material_index].material
        rgb = mat.diffuse_color[:3]
        for i in tri.loops:
            p = y_up(mesh.vertices[mesh.loops[i].vertex_index].co)
            n = y_up(mesh.corner_normals[i].vector)
            gain = .99-.12*(p[0]/.228)**4 if mat.name=="Marquee | Porcelain" else .97
            append(cell,p,n,tone(rgb,gain))


def wrap(x,y,r,angle,n=(0,0,1)):
    a = angle+y/RADIUS
    s,c = sin(a),cos(a)
    nx,ny,nz = n
    return (x,s*r,c*r),(nx,c*ny+s*nz,c*nz-s*ny)


def ticket(cell,label,angle):
    # Build the domed field in short bands. A flat chord spanning the whole
    # ticket would disappear into the barrel at the centre of the window.
    numeric = isinstance(label,int)
    half = .112 if numeric else .199
    bg = bpy.data.materials[f"{label} inset"].diffuse_color[:3]
    wash = bpy.data.materials[f"{label} paint"].diffuse_color[:3]
    border = (.98,.61,.17)

    def row(h):
        y = h*.101
        if numeric:
            width = half*(1-.52*max(0,abs(h)-.69)-.62*max(0,abs(h)-.87))
        else:
            width = half-.021*max(0,(abs(h)-.72)/.28)**2
        ink = tuple(.95*b+(.06 if numeric else .28)*v*(1+h) for b,v in zip(bg,wash))
        return [(x,y,colour,abs(x)==width) for x,colour in ((-width,border),(-width+.0055,border),
                (-width+.0064,ink),(0,ink),(width-.0064,ink),(width-.0055,border),(width,border))]

    def corner(vertex):
        x,y,rgb,edge = vertex
        if abs(y)>.096:
            rgb = border
        r = .325 if abs(y)>.100 or edge else .331
        p,n = wrap(x,y,r,angle)
        append(cell,p,n,tone(rgb,.92+.08*cos(28*x+9*y)))

    prior = row(-1)
    for h in (-.98,-.953,-.94,-.87,-.69,-.5,-.25,0,.25,.5,.69,.87,.94,.953,.98,1):
        current = row(h)
        for j in range(len(prior)-1):
            for vertex in (prior[j],prior[j+1],current[j+1],prior[j],current[j+1],current[j]):
                corner(vertex)
        prior = current


def relief(cell,obj,graph,angle,kind):
    # Wheel geometry is already in the XZ face plane. The marquee's font
    # outlines are XY curves. Keep the original bevels and per-cast inlays.
    text = obj.type=='FONT'
    def local(v):
        return tuple(v) if text else y_up(v)

    source = obj.evaluated_get(graph)
    mesh = source.to_mesh()
    try:
        points = [local(v.co) for v in mesh.vertices]
        axes = list(zip(*points))
        w,h,d = (max(a)-min(a) for a in axes)
        cx,cy,base = ((max(a)+min(a))/2 for a in axes)
        if kind=="multiplier":
            height,width,offset,lower,upper = .134,.361,0,.324,.341
        elif kind=="title":
            height,width,offset,lower,upper = .047,.343,-.054,.330,.341
        elif kind=="icon":
            # A wide triangular face can sag almost 4 mm into a curved
            # ticket. Keep the first layer on the exposed side of its field.
            height,width,offset,lower,upper = .098,.16,.032,.3335,.3425
        else:
            height,width,offset,lower,upper = .134,.165,0,.329,.342
        sx,sy = min(width/w,height/h),height/h
        for tri in mesh.loop_triangles:
            mat = source.material_slots[tri.material_index].material
            # Omit buried backs and zero-area bevels where the tips of the
            # stamped wheel icons meet at a single position.
            if local(tri.normal)[2]<-.99 or len({points[j] for j in tri.vertices})<3:
                continue
            for i in tri.loops:
                x,y,z = points[mesh.loops[i].vertex_index]
                nx,ny,nz = local(mesh.corner_normals[i].vector.normalized())
                top = (z-base)/d+.5
                r = lower+(upper-lower)*top
                p,n = wrap((x-cx)*sx,(y-cy)*sy+offset,r,angle,(nx,ny,nz))
                if kind=="icon":
                    colour = mat.diffuse_color[:3]
                    if obj.name=="Blast Off" and mat.name=="Ruby":
                        colour = (1,.38,.025)
                    gain = .58+.48*max(0,nz)+.1*ny
                elif kind=="multiplier":
                    colour = (.69,.032,.008) if nz>.93 else (1,.58,.09) if nz>.45 else (.19,.013,.011)
                    gain = .92+.20*(y-cy)/h+.14*ny
                else:
                    colour = (1,.95,.74) if nz>.65 else (.98,.51,.11)
                    gain = .62+.38*max(0,nz)+.13*ny
                append(cell,p,n,tone(colour,gain))
    finally:
        source.to_mesh_clear()


def build(scene,cells):
    # Temporary copies of the two approved type treatments are evaluated in
    # memory, then discarded. The saved studio remains the art master.
    letters = {}
    for label in tuple(x for x in OUTCOMES if isinstance(x,str))+MULTIPLIERS:
        number = isinstance(label,int)
        template = "2x" if number else "PAYDAY"
        font = scene.objects["Reels | "+template].data.copy()
        font.body = str(label)+"x" if number else label.upper()
        font.space_character = 1.035
        font.resolution_u = 4
        font.bevel_resolution = 1
        item = bpy.data.objects.new("Drum lettering",font)
        scene.collection.objects.link(item)
        letters[label] = item
    try:
        bpy.context.view_layer.update()
        graph = bpy.context.evaluated_depsgraph_get()
        for axis,labels in zip(AXLES,(OUTCOMES,MULTIPLIERS)):
            cell = cells[axis+"Drum"]
            axle = scene.objects[f"Reels | {axis} axle"]
            expected = -.26 if axis=="Outcome" else .26
            assert (axle.location-Vector((expected,0,0))).length<.0001
            drum(cell,scene.objects[f"Reels | {axis} drum"])
            for i,label in enumerate(labels):
                a = i*tau/len(labels)
                if axis=="Multiplier":
                    relief(cell,letters[label],graph,a,"multiplier")
                else:
                    ticket(cell,label,a)
                    if isinstance(label,int):
                        relief(cell,scene.objects["Numeral "+str(label)],graph,a,"number")
                    else:
                        relief(cell,scene.objects[label],graph,a,"icon")
                        relief(cell,letters[label],graph,a,"title")
            # Keep clear of the central divider and the inside of the case
            # at every possible angle, including the tops of the raised letters.
            assert all(abs(v[0])<.246 and hypot(v[1],v[2])<.344 for v in cell[0])
    finally:
        for obj in letters.values():
            font = obj.data
            bpy.data.objects.remove(obj,do_unlink=True)
            bpy.data.curves.remove(font)
