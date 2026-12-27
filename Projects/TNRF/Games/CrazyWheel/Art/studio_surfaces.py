# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_surfaces.py
#  Description: Unfold the studio's two wall sweeps and carry the porcelain and jewel finishes across the stage floor.
# ======================================================================================================================

from math import copysign

import bpy
import numpy as np

import study


def _sweep(mesh, depth=None):
    # Keep the packed layout available for paint. The second channel spans the
    # whole set so a pool of light or a minute fleck crosses the joins intact.
    active = mesh.uv_layers.active_index
    mesh.uv_layers.new(name="Sweep", do_init=False)
    if depth:
        lift = mesh.attributes.new("Rise", 'FLOAT', 'POINT')
    layer = mesh.uv_layers["Sweep"]
    coords = []
    for v in mesh.vertices:
        x,y,z = v.co
        if depth:
            # Invert the folded profile from studio_walls. The relief meets
            # itself along a diagonal where both distances are identical.
            lateral,back = 6-abs(x-.1),7.8-y
            d = min(back,lateral)
            if max(lateral,back) < .35:
                run = 6+(back-lateral)/(1-d/.35)
            else:
                run = 6-lateral if back <= lateral else 6+back
            coords.append((.5+copysign(run,x-.1)/24.1,(z+.01)/5.02))
            lift.data[v.index].value = min(1,max(0,(d-.006)/depth))
        else:
            coords.append(((x+7.5)/15.3,(y+3.7)/9.9))
    for loop in mesh.loops:
        layer.uv[loop.index].vector = coords[loop.vertex_index]
    if mesh.name.startswith("Apron |"):
        # Turn the four ends of each solid wing into the clear margin. Its
        # underside fits in the empty area either side of the rear stage.
        for face in mesh.polygons:
            for i in face.loop_indices:
                v = mesh.vertices[mesh.loops[i].vertex_index]
                if v.co.z < 0:
                    u,t = coords[v.index]
                    n = face.normal
                    layer.uv[i].vector = (u-n.x*v.co.z/15.3,t-n.y*v.co.z/9.9-n.z*.50)
    if active >= 0:
        mesh.uv_layers.active_index = active
        mesh.uv_layers.active.active_render = True


def _colour(hexcode):
    def linear(c):
        v = c/255
        return v/12.92 if v <= .04045 else ((v+.055)/1.055)**2.4
    return tuple(linear(c) for c in bytes.fromhex(hexcode))+(1,)


def _return_print(mesh):
    # Continue the curved mouldings as flat gilt rules under the last raised
    # channel. These sit beneath the beam from the end of the left apron.
    active = mesh.uv_layers.active_index
    uv = mesh.uv_layers.new(name="Return print",do_init=True)
    # Park the back and the thickness of the flat on a dark unprinted strip.
    w,h = 1536,1152
    margin = 96
    for face in mesh.polygons:
        for i in face.loop_indices:
            if face.normal.x > .99:
                p = mesh.vertices[mesh.loops[i].vertex_index].co
                uv.uv[i].vector = ((p.y-.34)/5.67*(w-1)/(w+margin),p.z/4.45)
            else:
                u,t = uv.uv[i].vector
                uv.uv[i].vector = ((w+3+(margin-6)*u)/(w+margin),t)
    if active >= 0:
        mesh.uv_layers.active_index = active
        mesh.uv_layers.active.active_render = True

    v,u = np.mgrid[:h,:w].astype(np.float32)
    u,v = (u+.5)/w, (v+.5)/h
    phase = u+np.cbrt(v)
    wash = .39+.61*np.exp(-42*(u-.21)**2)
    rgba = np.ones((h,w,4),dtype=np.float32)
    satin = .67+.33*np.sin(phase*16.7+.1)
    rgba[:,:,:3] = ((wash*satin)[:,:,None]*(1,121,84)+(0,15,8))/255
    for stop in (.48,.67,.86):
        z = np.maximum(0,stop-u)
        dist = (v-z**3)/np.sqrt(1+5.54*z**4)
        edge = np.clip((.004-abs(dist))*1024,0,1)
        foil = .36+.54*np.exp(-((dist-.001)/.0024)**2)
        rgba[:,:,:3] *= 1-edge[:,:,None]
        rgba[:,:,:3] += ((edge*foil)[:,:,None]*(1,.75,.41))
    rgba = np.pad(rgba,((0,0),(0,margin),(0,0)),mode="edge")
    image = bpy.data.images.new("Set | Malachite and gold",width=w+margin,height=h,alpha=False)
    image.pixels.foreach_set(rgba.ravel())
    image.update()
    image.pack()
    mat = study.enamel("Set | Malachite print","006145",.30,.40,.16)
    tree = mat.node_tree
    coords = tree.nodes.new("ShaderNodeUVMap")
    coords.uv_map = "Return print"
    coords.location = (-785,170)
    ink = tree.nodes.new("ShaderNodeTexImage")
    ink.location = (-560,170)
    ink.image = image
    ink.extension = 'EXTEND'
    tree.links.new(coords.outputs[0],ink.inputs[0])
    bsdf = tree.nodes.get("Principled BSDF")
    bsdf.inputs["Specular IOR Level"].default_value = .14
    for field in ("Base Color","Emission Color"):
        tree.links.new(ink.outputs["Color"],bsdf.inputs[field])
    return mat


def _lacquer(title, colours, metal, rough, glow, alternate=None):
    fabric = alternate is not None
    material = study.enamel("Set | "+title,colours[-2],metal,rough,glow)
    tree = material.node_tree
    link = tree.links.new
    bsdf = tree.nodes.get("Principled BSDF")
    bsdf.inputs["Coat Weight"].default_value = .07 if fabric else .31
    bsdf.inputs["Specular IOR Level"].default_value = .20 if fabric else .42
    bsdf.inputs["Coat Roughness"].default_value = .33 if fabric else .21
    bsdf.location = (645,400)
    tree.nodes.get('Material Output').location = (980,400)

    def node(kind, label, x, y):
        n = tree.nodes.new("ShaderNode"+kind)
        n.label = label
        n.location = (x,y)
        return n

    def ramp(name, y, driver, stops):
        n = node("ValToRGB",name,-515,y)
        link(driver,n.inputs[0])
        cr = n.color_ramp
        cr.interpolation = 'EASE'
        cr.elements.remove(cr.elements[-1])
        for i,(p,c) in enumerate(stops):
            stop = cr.elements.new(p) if i else cr.elements[0]
            stop.position = p
            stop.color = _colour(c)
        return n.outputs[0]

    uv = node("UVMap","Continuous set",-1180,125)
    uv.uv_map = "Sweep"
    axis = node("SeparateXYZ","Wash across stage",-920,130)
    link(uv.outputs[0],axis.inputs[0])
    noise = node("TexNoise","Silk" if fabric else "Mineral",-835,-250)
    noise.noise_dimensions = '2D'
    noise.inputs["Scale"].default_value = 610 if fabric else 410
    noise.inputs["Detail"].default_value = 2
    link(uv.outputs[0],noise.inputs["Vector"])
    if fabric:
        attr = node("Attribute","Crown of the sweep",-850,510)
        attr.attribute_name = "Rise"
        driver = attr.outputs["Fac"]
        spill = [(.0,"AD9592"),(.09,"FFF8E5"),(.20,"D2ABA2"),(.32,"FFF9DD"),
                 (.46,"C3948C"),(.54,"B99492"),(.68,"FFE3EE"),(.77,"D08DAC"),
                 (.89,"FFE3E3"),(1,"C891A1")]
    else:
        driver = axis.outputs["Y"]
        spill = [(.0,"D0BCA5"),(.31,"FFEBD3"),(.47,"FFFAF6"),(.68,"FFDFEC"),(1,"D7B5BE")]
    heights = (0,.29,.76,1)
    base = ramp("Colour",485,driver,zip(heights,colours))
    if alternate:
        # Crosslight the joint along a diagonal to avoid a conspicuous
        # vertical colour cut in the insert looking up the Pink Slip steps.
        second = ramp("Crosslight",820,driver,zip(heights,alternate))
        diagonal = node("Math","Rake",-850,1215)
        diagonal.operation = 'MULTIPLY_ADD'
        link(axis.outputs["Y"],diagonal.inputs[0])
        diagonal.inputs[1].default_value = .146
        link(axis.outputs["X"],diagonal.inputs[2])
        fade = node("MapRange","Join",-515,1215)
        fade.interpolation_type = 'SMOOTHSTEP'
        link(diagonal.outputs[0],fade.inputs["Value"])
        fade.inputs["From Min"].default_value = .545
        fade.inputs["From Max"].default_value = .624
        blend = node("MixRGB","Two sweeps",-125,765)
        link(fade.outputs[0],blend.inputs[0])
        left,right = (base,second) if title in ("Fir","Emerald") else (second,base)
        link(left,blend.inputs[1])
        link(right,blend.inputs[2])
        base = blend.outputs[0]
    wash = ramp("Spill",155,axis.outputs["X"],spill)
    mix = node("MixRGB","Glaze",215,435)
    mix.blend_type = 'MULTIPLY'
    mix.inputs[0].default_value = .71 if fabric else .26
    link(base,mix.inputs[1])
    link(wash,mix.inputs[2])
    link(mix.outputs[0],bsdf.inputs["Base Color"])
    link(mix.outputs[0],bsdf.inputs["Emission Color"])
    finish = node("MapRange","Satin roughness",-220,-165)
    link(noise.outputs["Fac"],finish.inputs[0])
    finish.inputs["To Min"].default_value = rough-.025
    finish.inputs["To Max"].default_value = rough+.025
    link(finish.outputs[0],bsdf.inputs["Roughness"])
    return material


def _inlay(material):
    # The three station mats share a single continuous floor print. Draw the
    # elliptical edges in metres so the stripes cross mesh seams at full width.
    w,h = 3072,1984
    image = bpy.data.images.new("Set | Floor medallions",width=w,height=h,alpha=True)
    rgb = np.zeros((h,w,4),dtype=np.float32)
    x = (np.arange(w,dtype=np.float32)[None,:]+.5)*15.3/w-7.5
    y = (np.arange(h,dtype=np.float32)[:,None]+.5)*9.9/h-3.7
    for cx,cy,rx,ry,angle,colour in [
            (-1.52,4.68,1.53,1.255,.454,(.018,.415,.278)),
            (1.37,4.58,1.532,1.42,-.658,(.53,.086,.317)),
            (-3.95,-.67,1.47,1.28,.285,(.106,.227,.51))]:
        sn,cs = np.sin(angle),np.cos(angle)
        u = ((x-cx)*cs+(y-cy)*sn)/rx
        v = ((y-cy)*cs-(x-cx)*sn)/ry
        r = np.hypot(u,v)
        sel = r<=1
        phase = np.arctan2(v[sel],u[sel])
        d = r[sel]
        glow = .52+.31*d+.095*np.sin(phase*24+.6*d)+.2*np.exp(-56*(d-.79)**2)
        ink = glow[:,None]*colour
        ink[d>.982] = (.25,.116,.052)
        ink[((d>.962)&(d<=.982))|(abs(d-.914)<.0035)] = (.923,.72,.323)
        ink[(abs(d-.939)<.006)&(np.cos(phase*72)>.875)] = (1,.9,.64)
        rgb[sel,:3] = ink
        rgb[sel,3] = 1
    image.pixels.foreach_set(rgb.ravel())
    image.update()
    image.pack()
    tree = material.node_tree
    nodes = tree.nodes
    uv = next(n for n in nodes if n.type=='UVMAP')
    ink = nodes.new("ShaderNodeTexImage")
    ink.image = image
    ink.location = (-217,1000)
    tree.links.new(uv.outputs[0],ink.inputs["Vector"])
    blend = nodes.new("ShaderNodeMixRGB")
    blend.label = "Inlaid station floors"
    blend.location = (340,900)
    bsdf = nodes["Principled BSDF"]
    tree.links.new(ink.outputs["Alpha"],blend.inputs[0])
    tree.links.new(bsdf.inputs["Base Color"].links[0].from_socket,blend.inputs[1])
    tree.links.new(ink.outputs["Color"],blend.inputs[2])
    for field in ("Base Color","Emission Color"):
        tree.links.new(blend.outputs[0],bsdf.inputs[field])


def apply(scene):
    groups = {c.name.split()[0]: c for c in scene.collection.children}
    brass = study.enamel("Set | Polished champagne","ECAE55",.72,.235,.095)
    gold = study.enamel("Set | Leaf","D79842",.74,.27,.08)
    bronze = study.enamel("Set | Burnished bronze","99552B",.73,.29,.035)
    lamps = study.enamel("Set | Warm pearls","FFF3C7",.03,.18,11.0)
    trim = study.enamel("Set | Apron strip","FFEBA3",.16,.26,1.4)
    wing = study.enamel("Set | Claret","810232",.36,.38,.10)
    booth = study.enamel("Set | Honey lacquer","C1823C",.32,.35,.11)
    cove = study.enamel("Set | Screen surround","1A2130",.04,.69)
    recess = study.enamel("Set | Shadow","260E20",.14,.39,.04)
    emerald = study.enamel("Set | Dark malachite","003929",.45,.49,.1)
    emerald.node_tree.nodes.get("Principled BSDF").inputs["Specular IOR Level"].default_value = .15
    berry = study.enamel("Set | Dark raspberry","3D0925",.18,.37,.1)
    fir = ("010A0B","00170D","002B18","003220")
    jade = ("001C16","003E29","00834F","009451")
    cherry = ("2A031F","440325","640435","75013A")
    rose = ("3C001D","710035","A40254","C10659")
    bands = {
        "Emerald": (
            _lacquer("Fir",fir,.31,.34,.14,cherry),
            _lacquer("Emerald",jade,.32,.35,.16,rose)),
        "Raspberry": (
            _lacquer("Morello",cherry,.31,.34,.14,fir),
            _lacquer("Raspberry",rose,.32,.35,.16,jade))
    }
    floor = {
        "Emerald": _lacquer("Jade inlay",("031A13","00432F","006542","002821"),.38,.25,.08),
        "Raspberry": _lacquer("Plum inlay",("260622","500F39","791557","510443"),.38,.25,.08)
    }
    porcelain = _lacquer("Porcelain",("906B5C","DFCDBB","E7E2E2","C29B94"),.12,.30,.04)
    _inlay(porcelain)
    for obj in groups["02"].objects:
        name = obj.name
        if " brass " in name:
            mat = brass
        elif name.startswith("Lens |"):
            mat = gold if name.endswith("plate") else recess
        else:
            _sweep(obj.data)
            mat = floor[name.split()[2]] if name.endswith("crescent") else porcelain
        study.finish(obj,mat)

    for obj in groups["03"].objects:
        if obj.type != 'MESH':
            continue
        name = obj.name
        if name.endswith(" panel"):
            side,_,index,_ = name.split()
            bright = int(index)%2
            _sweep(obj.data,.055 if bright else .033)
            mat = bands[side][bright]
        elif name.endswith(" lamps"):
            mat = lamps
        elif name.endswith(" lip"):
            mat = gold
        elif name == "Studio | Foot rail" or name.startswith("Return | Skirt"):
            mat = trim
        elif name.startswith(("Booth |","Lip |")):
            mat = brass
        elif name.startswith("Flat | Coin"):
            mat = booth
        elif name.startswith("Flat | Screen"):
            mat = cove
        elif name == "Flat | Left":
            mat = _return_print(obj.data)
        elif name == "Flat | Back":
            mat = emerald
        elif name.startswith("Flat | Right"):
            mat = berry
        elif name == "Flat | Low return":
            mat = bronze
        else:
            mat = wing
        study.finish(obj,mat)

    for obj in groups["08b"].objects:
        study.finish(obj,wing if "Coved" in obj.name else gold)
