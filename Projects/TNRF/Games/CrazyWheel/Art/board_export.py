# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/board_export.py
#  Description: Export the Crazy Wheel studio with independent RmlUi screens or the isolated cabinet test.
# ======================================================================================================================

"""Use -- --studio to update the game assets. With no options only the cabinet test under Build changes."""

import argparse
import json
from math import atan, atan2, cos, exp, sin
from pathlib import Path
import runpy
import sys
import uuid

import bpy
from mathutils import Vector
import numpy as np


ART = Path(__file__).resolve().parent
OUTPUT = ART.parents[4]/"Build/CrazyWheelStudioPreview/Models"
sys.path.insert(0,str(ART))
sys.dont_write_bytecode = True

from export import finish_uv, write_finish, y_up
from studio_screens import DISPLAYS
import drum_export


PRINTS = {
    "Floor": ("Set | Porcelain","Sweep","Set | Floor medallions"),
    "Malachite": ("Set | Malachite print","Return print","Set | Malachite and gold"),
    "Fireworks": ("Launch | Fireworks","Fireworks","Blast Off | Firework lacquer"),
}

# The front leaf keeps the original firework mesh and material identifiers.
# Each leaf's print shares its parent's world coordinates and UV projection.
LAUNCH = ("BlastFront", "BlastBack", "BlastBackPrint", "BlastButton", "BlastCove")

# The colour study retains the original screen room. In the game its doors
# open directly onto the glass bridge. Keep the moving leaves, the button
# and the switchable cove as separate meshes with their original IDs.
ANNEX = {
    "Flat | Screen return", "Flat | Screen wing", "Flat | Screen rear", "Return | Skirt.001",
    "Cove | Leg", "Cove | Leg.001", "Cove | Transom", "Launch | Plinth", "Launch | Bezel",
}


def launch_part(obj, part):
    if obj.parent and obj.parent.name in ("Airlock | Front", "Airlock | Back"):
        front = obj.parent.name == "Airlock | Front"
        if part == "Fireworks":
            return "Fireworks" if front else "BlastBackPrint"
        return "BlastFront" if front else "BlastBack"
    if obj.name == "Launch | Push button":
        return "BlastButton"
    if obj.name == "Cove | Sweep":
        return "BlastCove"
    return part


def porcelain(image, material):
    # The packed medallions sit over procedural porcelain in Blender. Flatten
    # both layers in the Sweep UV channel so the runtime needs just one sampler.
    w,h = image.size
    rgba = np.empty((h,w,4),dtype=np.float32)
    image.pixels.foreach_get(rgba.ravel())
    x = (np.arange(w,dtype=np.float32)[None,:]+.5)/w
    y = (np.arange(h,dtype=np.float32)[:,None]+.5)/h
    ramps = {n.label:n.color_ramp for n in material.node_tree.nodes if n.type=='VALTORGB'}
    base = np.array([ramps["Colour"].evaluate(float(t))[:3] for t in y[:,0]],dtype=np.float32)
    wash = np.array([ramps["Spill"].evaluate(float(u))[:3] for u in x[0]],dtype=np.float32)
    tile = base[:,None,:]*(.74+.26*wash[None,:,:])
    # The screen material has no shadow term. Ground the fixed wheel and
    # cabinets with broad pools of shade directly under their feet.
    x,y = x*15.3-7.5,y*9.9-3.7
    for cx,cy,rx,ry,a in [(0,.04,.52,.27,0),(-1.62,4.82,1.29,.40,.454),
                         (1.22,4.54,1.32,.51,-.658),(-3.86,-.72,.64,.50,.285)]:
        dx,dy = x-cx,y-cy
        d = ((dx*cos(a)+dy*sin(a))/rx)**4 + ((dy*cos(a)-dx*sin(a))/ry)**4
        shade = 1-.67*np.exp(-d)-.18*np.exp(-.045*d)
        tile *= shade[:,:,None]
        rgba[:,:,:3] *= np.sqrt(shade)[:,:,None]
    # Generated 8-bit Blender image pixels are already encoded as sRGB.
    tile = np.clip(1.055*tile**(1/2.4)-.055,0,1)
    rgba[:,:,:3] += (1-rgba[:,:,3:])*tile
    surface = bpy.data.images.new("Porcelain and medallions",width=w,height=h,alpha=False)
    surface.pixels.foreach_set(rgba.ravel())
    surface.update()
    surface.pack()
    return surface.packed_file.data


def camera(name, obj):
    # Keep each lens parallel to its own screen. This lets the inspection
    # catch flipped coordinates and a stretched or offset browser image.
    distance,height,span = {
        "Vault": (3.20,1.33,2.98),
        "Payday": (2.85,1.40,2.47),
        "PinkSlip": (3.84,1.61,3.65),
    }[name]
    normal = (obj.matrix_world.to_3x3() @ Vector((0,-1,0))).normalized()
    yaw = atan2(normal.x,-normal.y)
    position = obj.matrix_world.translation+distance*normal
    position.z = height
    return dict(position=y_up(position),rotation=[0,sin(yaw/2),0,cos(yaw/2)],
                verticalFov=2*atan(span/(2*distance)))


def paint(slot):
    mat = slot.material
    if not mat or mat.name.startswith(("01  /","03  /","04  /")):
        raise ValueError("Use the finished studio for the display proof")
    inputs = mat.node_tree.nodes["Principled BSDF"].inputs
    return (mat.diffuse_color[:3],inputs["Metallic"].default_value,
            inputs["Emission Strength"].default_value)


def sweeps(mesh,mat):
    # Sample the actual relief and colour ramps of the two folded walls so
    # the light can cross the junction without a vertical cut.
    nodes = {n.label:n for n in mat.node_tree.nodes}
    emerald,berry = nodes["Colour"].color_ramp,nodes["Crosslight"].color_ramp
    if mat.name not in ("Set | Fir","Set | Emerald"):
        emerald,berry = berry,emerald
    start,end = (nodes["Join"].inputs["From "+key].default_value for key in ("Min","Max"))
    rake = nodes["Rake"].inputs[1].default_value
    rise = mesh.attributes["Rise"].data
    lookup = mesh.uv_layers["Sweep"].uv
    tints = {}
    for i,loop in enumerate(mesh.loops):
        v = loop.vertex_index
        if v in tints:
            continue
        u,t = lookup[i].vector
        val = min(1,max(0,(u+rake*t-start)/(end-start)))
        mix = val*val*(3-2*val)
        a,b = emerald.evaluate(rise[v].value),berry.evaluate(rise[v].value)
        tints[v] = tuple(a[k]+(b[k]-a[k])*mix for k in range(3))
    return tints


def light(p,n,paint,band,name):
    # The proof uses an unlit white display material. Bake the soft-box key,
    # rounded gold highlights and pools of light on the satin into linear RGB.
    colour,metal,emission = paint
    x,h,z = p
    nx,ny,nz = n
    key = max(0,-.38*nx+.69*ny+.61*nz)
    fill = max(0,.82*nx+.21*ny+.53*nz)
    diffuse = .35+.58*key+.27*fill
    if band is not None:
        colour = band
        diffuse *= 1.07+.21*cos(2.67*x+1.22*z)
    elif name.startswith("Vault | THE VAULT Face"):
        gleam = .82+.18*cos(29*h+5*x)
        return (gleam,.57*gleam,.086*gleam)
    elif name.startswith("Vault | THE VAULT Outline"):
        return (.054,.016,.008)
    elif name.startswith("Pink Slip | Riser"):
        diffuse *= .61
    elif name.startswith("Reels | ") and name.endswith(" socket") and nz>.99:
        return (.42,.109,.009)
    if h < .4:
        diffuse *= .72+.7*max(h,0)
    if metal>.45:
        rim = max(0,ny*.59+nz*.807)
        diffuse *= .53+.48*rim+1.22*exp(-((rim-.94)/.065)**2)
    gain = diffuse + .53*emission
    return tuple(min(1,c*gain) for c in colour)


def append(evaluated, mesh, cells, part, bound):
    matrix = evaluated.matrix_world
    inverse = matrix.to_3x3().inverted().transposed()
    points = [y_up(matrix @ v.co) for v in mesh.vertices]
    normals = [y_up((inverse @ n.vector).normalized()) for n in mesh.corner_normals]
    print_key = "Fireworks" if part == "BlastBackPrint" else part
    texture = PRINTS[print_key][1] if print_key in PRINTS else "Screen" if part in DISPLAYS else None
    slots = [] if texture else [paint(s) for s in evaluated.material_slots]
    finish = mesh.uv_layers.get("Finish") if part in bound else None
    if finish is not None and not evaluated.get("finish_tint", False):
        slots = [((1.,1.,1.),metal,glow) for _,metal,glow in slots]
    faces = mesh.loop_triangles
    bands = sweeps(mesh,evaluated.material_slots[0].material) if finish is None and "Rise" in mesh.attributes else {}
    uv = mesh.uv_layers[texture].uv if texture else None
    vertices,indices = cells[part]
    flip = matrix.to_3x3().determinant() < 0
    cache = {}
    for tri in faces:
        a,b,c = (points[i] for i in tri.vertices)
        if a == b or b == c or a == c:
            continue
        order = tri.loops[::-1] if flip else tri.loops
        for j in order:
            if j not in cache:
                v = mesh.loops[j].vertex_index
                p,n = points[v],normals[j]
                if texture:
                    # The importer flips glTF's top-left convention back to
                    # the bottom-left UVs used by the engine's 3D materials.
                    u,t = uv[j].vector
                    gain = 1.
                    if print_key=="Fireworks":
                        # Keep the rolled edges darker than the printed face.
                        gain = .34+.66*max(0,-n[0])
                    elif part=="Floor":
                        gain = .48+.44*max(0,n[1])
                        if evaluated.name=="Apron | Cyclorama" and p[0]>3.04:
                            # End the porcelain at the sill. Keep the Sweep UV
                            # at its authored density of one tile per 15.3 m.
                            u -= (p[0]-3.04)/15.3
                            p = (3.04, p[1], p[2])
                    vertex = p+n+(gain,gain,gain,u,1-t)
                else:
                    rgb = light(p,n,slots[tri.material_index],bands.get(v),evaluated.name)
                    vertex = p+n+rgb+finish_uv(finish,j,part in bound)
                cache[j] = vertices.setdefault(vertex,len(vertices))
            indices.append(cache[j])


def pink_marquee(scene):
    # Keep the colour study editable. Fit the moving parts only in this
    # background export, using the original lamp, lettering and ticket meshes.
    group = scene.collection.children["06   Pink Slip   |   drop"]
    def piece(label):
        return group.objects["Pink Slip | "+label]

    moving = {piece(name) for name in ("Die-cut ticket","PINK SLIP","Postmark","Envelope")}
    moving.update(piece(f"Marquee bulb {i:02d}") for i in range(1,20))

    # Give the skirt another 85 mm on the rear deck. Keep the glass, front
    # bevel, feed mouths and pin centres fixed relative to the broadcast lens.
    back = piece("Back box").data
    for vertex in back.vertices:
        if vertex.co.y > .35:
            vertex.co.y = .303
    back.update()

    # Leave a clear channel over every feed. The 560 mm lift slides a
    # narrower gold rod inside each fixed sleeve, with 40 mm still engaged
    # at full extension. Mount them on the outer edges of the lanterns
    # so the elbow clears the rod at the two extreme chutes.
    ticket = piece("Die-cut ticket")
    for side,sign in (("Left",-1),("Right",1)):
        x = sign*1.044
        sleeve = piece(side+" post")
        rod = sleeve.copy()
        rod.name = "Pink Slip | "+side+" slide"
        group.objects.link(rod)
        sleeve.location = (x,-.125,2.365)
        sleeve.scale.z = .250/.659
        top = ticket.location.z-sign*.84*ticket.rotation_euler.y
        rod.location = (x,-.119,(1.890+top)/2)
        rod.scale = (.64,.68,(top-1.890)/.659)
        moving.add(rod)
        brace = sleeve.copy()
        brace.name = "Pink Slip | "+side+" bracket"
        group.objects.link(brace)
        start, end = Vector((x,-.119,top-.013)), Vector((sign*.84,0,top))
        brace.location = (start+end)/2
        brace.rotation_euler = (end-start).to_track_quat('Z','Y').to_euler()
        brace.scale = (.82,.77,((end-start).length+.014)/.659)
        moving.add(brace)
    bpy.context.view_layer.update()
    return moving


def sidecar_for(output,keys,save,studio):
    importer = "gltf" if keys else "texture"
    settings = {"scale":1} if keys else {"srgb":True}
    sidecar = output.with_suffix(output.suffix+".meta")
    def guid(key):
        prefix = "studio" if studio else "boards"
        return uuid.uuid5(uuid.NAMESPACE_URL,f"tnrf/crazy-wheel/{prefix}/{key}").hex

    original = ART.parent/"Assets/Models/Studio.glb.meta"
    source = original if studio and keys and original.exists() else sidecar
    if source.exists():
        meta = json.loads(source.read_text(encoding="utf-8-sig"))
        assets = meta["data"]["subAssets"]
        added = set(keys)-assets.keys()
        reels = {"mesh/"+key for key in drum_export.PARTS}
        sign = {"mesh/PinkSlipSign"}
        launch = {"mesh/"+key for key in LAUNCH}
        if studio and added and added <= sign|reels|launch:
            assets.update({key:guid(key) for key in sorted(added)})
        if (meta["format"]!="rm.meta" or meta["version"]!=1 or meta["data"]["importer"]!=importer
                or sorted(assets)!=keys):
            raise ValueError(f"Unexpected sidecar for {output}")
        if added or source!=sidecar:
            save(sidecar,meta)
    else:
        if output.exists():
            raise FileExistsError(f"Restore the original sidecar before exporting {output}")

        data = dict(id=guid(output.name),importer=importer,importerVersion=1,
                    settings=settings,subAssets={k:guid(k) for k in keys})
        save(sidecar,dict(format="rm.meta",version=1,data=data))


def write(cells,cameras,studio,stage_reels):
    packed = runpy.run_path(str(ART.parents[1]/"HighStreet/Art/packed.py"))
    output = ART.parent/"Assets/Models/Studio.glb" if studio else OUTPUT/"Cabinets.glb"
    if stage_reels:
        output = OUTPUT.parent/"ReelAssets/Studio.glb"
    output.parent.mkdir(parents=True,exist_ok=True)
    keys = sorted("mesh/"+k for k in cells)
    sidecar_for(output,keys,packed["save"],studio)
    if studio and not stage_reels:
        folder = ART.parent/"Assets/Textures"
        folder.mkdir(exist_ok=True)
        for part,(mat,_,name) in PRINTS.items():
            path = folder/(part+".png")
            image = bpy.data.images[name]
            data = porcelain(image,bpy.data.materials[mat]) if part=="Floor" else image.packed_file.data
            assert data.startswith(b"\x89PNG")
            sidecar_for(path,[],packed["save"],studio)
            packed["save"](path,data)
    elif not studio:
        packed["save"](OUTPUT/"cameras.json",cameras)
    packed["pack"](output,cells)


def main():
    if not bpy.app.background:
        raise RuntimeError("Run the display export in background Blender")
    parser = argparse.ArgumentParser()
    parser.add_argument("--source",type=Path,default=ART/"CrazyWheel-Studio-Colour.blend")
    parser.add_argument("--studio",action="store_true",help="Export the whole studio beside the existing wheel")
    parser.add_argument("--stage-reels",action="store_true",help="Stage just the studio GLB and metadata under Build")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    if args.stage_reels:
        args.studio = True
    bpy.ops.wm.open_mainfile(filepath=str(args.source.resolve()),load_ui=False,use_scripts=False)
    scene = bpy.data.scenes["01   Wheel"]
    bpy.context.window.scene = scene
    scene.frame_set(1)
    # The original colour study lit chute 7 permanently. The cabinet now
    # calls the live feed on its glass, even when exporting that older file.
    scene.objects["Pink Slip | Feed 07"].material_slots[1].material = (
        scene.objects["Pink Slip | Feed 06"].material_slots[1].material)
    marquee = pink_marquee(scene)
    graph = bpy.context.evaluated_depsgraph_get()
    screens = {label:key for key,label in DISPLAYS.items()}
    cameras = {k:camera(k,scene.objects[label]) for label,k in screens.items()}
    cells = {k:({},[]) for k in (*DISPLAYS,"Set")}
    # The wheel has its own animated export. Keep both the rig and ceiling
    # separate for high shots that look down through the top of the set.
    parts = {"08":"Reels","08b":"Loft"} if args.studio else {}
    prints = {value[0]:key for key,value in PRINTS.items()} if args.studio else {}
    for key in (*parts.values(),*prints.values()):
        cells[key] = ({},[])
    if args.studio:
        for key in (*drum_export.PARTS,"PinkSlipSign",*LAUNCH):
            cells[key] = ({},[])
    jobs,bound = [],set()
    for group in scene.collection.children:
        tag = group.name.split()[0]
        if tag not in ("02","03","04","05","06","07","08b") and tag not in parts:
            continue
        for obj in sorted(group.objects,key=lambda o:o.name):
            if obj.type not in ("MESH","FONT","CURVE") or obj.hide_render:
                continue
            if args.studio and obj.name in ANNEX:
                continue
            part = drum_export.part(obj) if tag=="08" else (
                screens.get(obj.name) or prints.get(obj.active_material.name) or parts.get(tag,"Set"))
            if args.studio and obj in marquee:
                part = "PinkSlipSign"
            if args.studio and tag=="07":
                part = launch_part(obj,part)
            if not part:
                continue
            # Screens, foil prints, chase lamps, drums and the moving
            # marquee keep their existing independent material bindings.
            if (args.studio and part in ("Set","Loft","Reels","BlastFront","BlastBack")
                    and obj.type=="MESH" and "Finish" in obj.data.uv_layers):
                bound.add(part)
            jobs.append((obj,part))
    for obj,part in jobs:
        evaluated = obj.evaluated_get(graph)
        mesh = evaluated.to_mesh()
        try:
            append(evaluated,mesh,cells,part,bound)
        finally:
            evaluated.to_mesh_clear()
    if args.studio:
        drum_export.build(scene,cells)
    for name,(vertices,indices) in cells.items():
        print(name,len(vertices),"vertices",len(indices)//3,"triangles",flush=True)
        if name not in DISPLAYS:
            assert len(indices)>0
        else:
            assert len(indices)==6 and {v[9:] for v in vertices}=={(0,0),(0,1),(1,0),(1,1)}
            assert max(v[1] for v in vertices if v[-1]==1)<min(v[1] for v in vertices if v[-1]==0)
    write(cells,cameras,args.studio,args.stage_reels)
    if args.studio and not args.stage_reels:
        write_finish(ART.parent/"Assets/Models/Studio.glb",bound)


if __name__ == "__main__":
    main()
