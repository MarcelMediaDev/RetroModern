# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_showcase.py
#  Description: Finish the Payday cabinet and pre-spin display with embossed foil, fired enamel and marquee glass.
# ======================================================================================================================

from study import enamel, finish


def _ink(hex_rgb):
    def linear(value):
        s = value/255
        return s/12.92 if s <= .04045 else ((s+.055)/1.055)**2.4
    return tuple(linear(v) for v in bytes.fromhex(hex_rgb))+(1,)


def _face_map(mesh):
    # Project only the enamel field. Retain the cabinet unwrap on its returns.
    if "Enamel" in mesh.uv_layers:
        return
    active = mesh.uv_layers.active_index
    uv = mesh.uv_layers.new(name="Enamel",do_init=True)
    face = mesh.polygons[1]
    points = [mesh.vertices[i].co.xz for i in face.vertices]
    low = min(p.x for p in points),min(p.y for p in points)
    w,h = max(p.x for p in points)-low[0],max(p.y for p in points)-low[1]
    for i,p in zip(face.loop_indices,points):
        uv.uv[i].vector = ((p.x-low[0])/w,(p.y-low[1])/h)
    if active >= 0:
        mesh.uv_layers.active_index = active
        mesh.uv_layers.active.active_render = True


def _ramp(mat,axis,stops):
    tree = mat.node_tree
    bsdf = tree.nodes.get("Principled BSDF")
    def node(kind,x):
        n = tree.nodes.new('ShaderNode'+kind)
        n.location = (bsdf.location.x-x,bsdf.location.y-30)
        return n
    if axis == 'V':
        coords = node('UVMap',800)
        coords.uv_map = "Enamel"
        split = node('SeparateXYZ',550)
        tree.links.new(coords.outputs[0],split.inputs[0])
        source = split.outputs['Y']
    elif axis == 'Facing':
        source = node('LayerWeight',550).outputs['Facing']
    else:
        coords = node('TexCoord',810)
        split = node('SeparateXYZ',545)
        tree.links.new(coords.outputs['Generated'],split.inputs[0])
        source = split.outputs[axis]
    gradient = node('ValToRGB',290)
    gradient.label = mat.name
    tree.links.new(source,gradient.inputs[0])
    steps = gradient.color_ramp.elements
    steps.remove(steps[1])
    for i,(t,colour) in enumerate(stops):
        step = steps.new(t) if i else steps[0]
        step.position = t
        step.color = _ink(colour)
    out = gradient.outputs[0]
    if axis == 'V':
        # The checker continues under both coins. Six columns by nine rows
        # keep the enamel tiles square on the tall multiplier field.
        gradient.location.x -= 180
        split.location.x -= 136
        coords.location.x -= 125
        scale = node('VectorMath',760)
        scale.operation = 'MULTIPLY'
        scale.location.y -= 305
        scale.inputs[1].default_value = (6,9,1)
        tree.links.new(coords.outputs[0],scale.inputs[0])
        tile = node('TexChecker',515)
        tile.location.y -= 305
        tile.inputs['Scale'].default_value = 1
        tile.inputs['Color1'].default_value = (.72,.65,.73,1)
        tile.inputs['Color2'].default_value = (1,1,1,1)
        tree.links.new(scale.outputs[0],tile.inputs['Vector'])
        mix = node('MixRGB',230)
        mix.blend_type = 'MULTIPLY'
        mix.inputs[0].default_value = .52
        tree.links.new(out,mix.inputs[1])
        tree.links.new(tile.outputs['Color'],mix.inputs[2])
        out = mix.outputs[0]
    for field in ('Base Color','Emission Color'):
        tree.links.new(out,bsdf.inputs[field])
    return mat


def _casting(obj,edges,front=None):
    # Use the ring order from the lathe and mould profiles. Instances share
    # their mesh and indices, but the coin centres and shields vary per object.
    mesh = obj.data
    offset = 2 if front else 0
    stride,remainder = divmod(len(mesh.polygons)-offset,len(edges))
    assert not remainder, obj.name
    palette = list(dict.fromkeys([*edges,front] if front else edges))
    if len(mesh.materials)==1:
        for mat in palette[1:]:
            mesh.materials.append(mat)
        if front:
            mesh.polygons[1].material_index = palette.index(front)
        for band,mat in enumerate(edges):
            start = offset+band*stride
            for i in range(start,start+stride):
                mesh.polygons[i].material_index = palette.index(mat)
    finish(obj,*palette)


def apply(scene):
    def paint(name,*args):
        return enamel("Marquee | "+name,*args)

    gold = _ramp(paint("Satin gold","F4AA40",.59,.265,.19),'X',[
        (0,"B06220"),(.12,"FFBA3C"),(.22,"FFE596"),(.36,"D7892A"),(.51,"FFCC62"),
        (.73,"BD621D"),(.91,"FFE997"),(1,"DC8729")])
    gilt = paint("Burnished edges","FFCA62",.68,.22,.29)
    antique = paint("Saddle brass","A54C14",.65,.3,.15)
    bevel = paint("Pin stripe","FFECAA",.46,.245,.86)
    shade = paint("Walnut","441B21",.42,.35)
    black = paint("Black glass","130F23",.14,.225)
    navy = paint("Midnight","142757",.26,.31,.18)
    turquoise = paint("Pilot light","71EDFF",.18,.2,2.4)
    lapis = paint("Cobalt","0F479F",.14,.32,.3)
    ruby = paint("Candy apple","D00721",.24,.24,.54)
    amber = paint("Beacon","FF2A07",.13,.22,1.95)
    lamp = _ramp(paint("Bulb","FFF6D5",.06,.19,6.4),'Facing',[
        (0,"FFFEEC"),(.61,"FFF3BA"),(1,"FFA32C")])
    white = paint("Porcelain","FFF6D9",.04,.31,.78)
    lettering = _ramp(paint("Letter glass","FFF5D5",.06,.24,1.48),'Facing',[
        (0,"FFFCE8"),(.18,"FFF5BD"),(.38,"FFD054"),(.55,"AD5417"),(.75,"4A1920")])
    digits = _ramp(paint("Payout foil","B62310",.04,.49,.23),'Facing',[
        (0,"860417"),(.21,"BE1D0A"),(.29,"FB9F21"),(.47,"8F0E1D"),(.59,"471125")])
    digits.node_tree.nodes.get("Principled BSDF").inputs["Specular IOR Level"].default_value = .075
    plate = _ramp(paint("Game field","DD1953",.08,.35,.84),'V',[
        (0,"211682"),(.15,"392AF4"),(.39,"D92FE3"),(.49,"F80CA0"),
        (.62,"DB063F"),(.87,"FF2413"),(1,"990516")])
    tile = paint("Butterscotch","BC7534",.29,.44,.18)
    sparkle = paint("Honey","F7BA59",.27,.38,.25)
    booth = scene.collection.children["05   Payday   |   booth"]
    reels = scene.collection.children["08   Pre-spin   |   suspended display"]
    for obj in booth.objects:
        if obj.type == 'EMPTY':
            continue
        name = obj.name.split(" | ")[1]
        if name == "Display":
            continue
        if name == "Multiplier board":
            _face_map(obj.data)
            _casting(obj,[shade,bevel,navy],plate)
        elif name == "Coin well":
            _casting(obj,[antique,shade,antique,bevel,gilt,gold,gilt,bevel,gilt,gold,
                          gilt,gold,bevel,gilt,gold,bevel,antique,shade,navy,black],black)
        elif name == "Scalloped frame":
            _casting(obj,[antique,gilt,bevel,gilt,shade],navy)
        elif name == "Seal":
            _casting(obj,[gold,bevel,gilt],ruby)
        elif name == "Beacon":
            _casting(obj,[shade,gilt,bevel,ruby,amber,amber,amber],amber)
        elif name == "Cradle foot":
            _casting(obj,[antique,navy,gilt,gold,turquoise,antique],navy)
        elif name in ("Cradle heel","Cradle saddle"):
            _casting(obj,[antique,gold,gilt,black,black],black)
        elif name in ("Cradle front","Cradle back"):
            _casting(obj,[antique,gold,gilt,bevel],gold)
        elif name == "Cradle neck":
            _casting(obj,[antique,navy,gilt],navy)
        elif name == "Cradle ferrule":
            _casting(obj,[antique,gilt,gold,navy,black],black)
        elif name.startswith("Tile "):
            _casting(obj,[gold,sparkle,sparkle],tile)
        elif name.startswith("Sign ") and name!="Sign pier":
            finish(obj,lettering)
        elif name.startswith("Marquee"):
            finish(obj,lettering)
        elif "lamp" in name:
            finish(obj,lamp)
        elif name=="Title field":
            finish(obj,lapis)
        elif name=="Alcove":
            finish(obj,sparkle)
        else:
            finish(obj,gold)
    for obj in reels.objects:
        if obj.type == 'EMPTY':
            continue
        name = obj.name.split(" | ")[1]
        if obj.name.startswith("Fly bar"):
            finish(obj,black if name.startswith("Vent") else antique)
        elif name=="Marquee cornice":
            _casting(obj,[antique,gold,gilt,bevel,gold,gilt,antique,shade,gilt,antique])
        elif name=="Inner bead":
            _casting(obj,[antique,gilt,bevel,gilt,antique,shade,gilt])
        elif name=="Window lip":
            _casting(obj,[antique,bevel,gilt,antique,shade,black,shade])
        elif name=="Rolled enclosure":
            _casting(obj,[antique,gold,gilt,shade,black,antique])
        elif name.endswith(" lamp"):
            finish(obj,lamp)
        elif name.endswith(" socket"):
            _casting(obj,[antique,gilt,bevel,antique],shade)
        elif name.endswith(" wing rim"):
            _casting(obj,[antique,bevel,gilt,antique,gold])
        elif name.endswith(" pointer"):
            _casting(obj,[shade,gilt],ruby)
        elif name.endswith(" drum"):
            _casting(obj,[antique,gold,bevel,white,bevel,gold,antique],shade)
        elif name.startswith("Outcome shield"):
            _casting(obj,[gilt,bevel],navy if name.endswith("-1") else lapis)
        elif name=="Payday field":
            _casting(obj,[antique,gilt],navy)
        elif name=="Stacked coins":
            finish(obj,gilt,antique,bevel,white)
        elif obj.type=='FONT':
            finish(obj,digits if name.endswith("x") else lettering)
        else:
            finish(obj,gold)
