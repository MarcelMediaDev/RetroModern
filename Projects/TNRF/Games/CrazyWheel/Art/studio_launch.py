# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_launch.py
#  Description: Lay a continuous firework print over the two Blast Off doors and finish the launch room.
# ======================================================================================================================

import numpy as np

from study import finish, enamel
from studio_prizes import _sheet


def firework():
    # Printed on one panel before cutting the two moving leaves. All the
    # star coordinates are in the space of the closed doorway.
    h,w = 2048,1536
    v,u = np.mgrid[:h,:w].astype(np.float32)
    x,z = (u+.5)/w*2-1, (v+.5)/h*2.8
    radius = np.hypot(x,z-1.34)
    theta = np.arctan2(x,z-1.34)
    phase = 19*theta+3*radius
    shine = np.cos(phase)*.5+.5
    tone = np.clip(1.08-.48*radius+.22*shine+.14*shine**8,0,1.35)
    rgb = np.stack([52+142*tone,3+13*tone**3,26+13*tone],axis=-1)
    # Fine double rings and a sweeping dotted trail around a starburst.
    for dist in (.43,.46,.85,.862,1.145,1.228):
        r = abs(radius-dist)
        rgb[r<.003] = (248,151,55)
    rgb[(abs(radius-.91)<.010)&(np.cos(theta*82)>.69)] = (255,208,116)
    rng = np.random.default_rng(62)
    for i in range(80):
        xc = rng.uniform(.09,.94)*(-1 if i%2 else 1)
        zc = rng.uniform(.08,2.69)
        scale = rng.uniform(.012,.041)
        a,b = int((xc+1)*.5*w),int(zc/2.8*h)
        region = np.s_[b-44:b+44,a-44:a+44]
        d = np.sqrt(abs(x[region]-xc)*1.25/scale)+np.sqrt(abs(z[region]-zc)/scale)
        rgb[region][d<1] = (255,222,143)
    # The same painted pinstripe follows each raised face.
    t = np.remainder(z-.091,.302)
    stripe = np.minimum(np.minimum(t,.262-t),np.minimum(abs(x)-.105,.612-abs(x)))
    rgb[(stripe>.012)&(stripe<.016)] = (255,165,67)
    return _sheet("Blast Off | Firework lacquer",rgb)


def apply(scene):
    group = scene.collection.children["07   Blast Off   |   airlock and screen"]
    bronze = enamel("Launch | Bronze","9B4A1A",.76,.28,.09)
    gold = enamel("Launch | Gold","FAC157",.7,.215,.25)
    leaf = enamel("Launch | Champagne","FFDC85",.45,.23,.51)
    light = enamel("Launch | Glass","FFF5C9",.07,.24,6)
    lettering = enamel("Launch | Ivory","FFECB1",.28,.29,1.2)
    obsidian = enamel("Launch | Annexe","121327",.18,.41)
    red = enamel("Launch | Cherry","88051E",.32,.3,.16)
    navy = enamel("Launch | Royal","161034",.27,.31,.21)
    sky = enamel("Launch | Window","0D85AC",.36,.21,.25)
    button = enamel("Launch | Button","EE0B20",.21,.19,.62)
    chroma = enamel("Launch | Cyclorama","08AA4C",0,.85,.28)
    paint = enamel("Launch | Fireworks","C81526",.19,.295,.19)
    tree = paint.node_tree
    uv = tree.nodes.new("ShaderNodeUVMap")
    uv.uv_map = "Fireworks"
    uv.location = (-840,200)
    ink = tree.nodes.new("ShaderNodeTexImage")
    ink.image = firework()
    ink.location = (-599,200)
    tree.links.new(uv.outputs[0],ink.inputs[0])
    for field in ("Base Color","Emission Color"):
        tree.links.new(ink.outputs["Color"],tree.nodes["Principled BSDF"].inputs[field])
    for obj in group.objects:
        if obj.type == 'EMPTY':
            continue
        label = obj.name.split(" | ")[-1]
        if label == 'Rocket badge':
            finish(obj,leaf,lettering,button,sky)
            continue
        if "flute" in label:
            mesh = obj.data
            layer = mesh.uv_layers.new(name='Fireworks')
            for face in mesh.polygons:
                if face.normal.x > -.9:
                    continue
                for j in face.loop_indices:
                    v = mesh.vertices[mesh.loops[j].vertex_index].co
                    layer.uv[j].vector = (v.y/2+.5,v.z/2.8)
            material = paint
        elif label.endswith("leaf"):
            material = red
        elif label.endswith(("handle","bead","binding","piping")):
            material = leaf
        elif label.startswith("Sill track") or label.endswith("strike plate"):
            material = bronze
        elif label == "Portal lamps":
            material = light
        elif label == "Raised letters":
            material = lettering
        elif label == "Header inset":
            material = navy
        elif label == "Sweep":
            material = chroma
        elif label.startswith(("Leg","Transom")):
            material = obsidian
        elif label == "Push button":
            material = button
        elif label in ("Plinth","Bezel"):
            # Give the machined shoulder and the recessed lens separate rings.
            bands = [bronze,gold,bronze,gold,navy,gold,leaf,gold,bronze] if label=="Plinth" else [gold,light,leaf,bronze]
            for mat in bands:
                obj.data.materials.append(mat)
            for f in obj.data.polygons:
                f.material_index = 0 if f.index<2 else 1+(f.index-2)//48
            finish(obj,navy,*bands)
            continue
        else:
            material = gold
        finish(obj,material)
