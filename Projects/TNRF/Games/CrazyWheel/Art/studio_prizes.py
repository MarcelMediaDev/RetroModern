# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_prizes.py
#  Description: Finish the physical parts of the Pink Slip board and pack locally printed graphics.
# ======================================================================================================================

import bpy
import numpy as np

from study import enamel, finish


def _sheet(name, rgb):
    """Store the screen print inside the blend so the show has no image path dependencies."""
    h, w, _ = rgb.shape
    ink = bpy.data.images.new(name, width=w, height=h, alpha=False)
    rgba = np.ones((h,w,4),dtype=np.float32)
    rgba[:,:,:3] = np.clip(rgb/255,0,1)
    ink.pixels.foreach_set(rgba.ravel())
    ink.update()
    ink.pack()
    return ink


def _finish(obj, materials, rows=None, n=0):
    # Material slots belong to each mounted instance. Section indices belong
    # to the shared casting. The end cap gets a separate print or inset.
    mesh = obj.data
    if len(mesh.materials)==1:
        for extra in materials[1:]:
            mesh.materials.append(extra)
        if rows:
            for p in mesh.polygons:
                p.material_index = rows[min(p.index//n,len(rows)-1)]
    finish(obj,*materials)


def apply(scene):
    gold = enamel("Cabinet | Florentine gold","F5AB47",.74,.21,.13)
    silk = enamel("Cabinet | Lemon gilt","FFDD86",.5,.26,.46)
    lit = enamel("Cabinet | Chasing lamps","FFF2BF",.13,.21,3.7)
    pearl = enamel("Cabinet | Letter lights","FFF3D0",.06,.2,1.7)
    bronze = enamel("Cabinet | Under moulding","82401C",.67,.28)
    ruby = enamel("Cabinet | Cut garnet","F52924",.34,.2,.6)
    wine = enamel("Pink Slip | Plum","620735",.25,.24)
    hot = enamel("Pink Slip | Fuchsia","F11583",.18,.26,.38)
    orange = enamel("Pink Slip | Tangerine glass","FF5422",.18,.21,1.33)
    pin = enamel("Pink Slip | Pin light","FFE3F5",.08,.21,3.3)
    clear = enamel("Pink Slip | Rose crystal","FA6FAB",.4,.27,.29)
    lacquer = enamel("Pink Slip | Cherry","B30D31",.21,.2,.21)
    for o in scene.collection.children["06   Pink Slip   |   drop"].objects:
        if o.type == 'EMPTY':
            continue
        label = o.name.split(" | ")[1]
        if label=="Display":
            continue
        if label.startswith("Panel "):
            finish(o,wine)
        elif label.startswith("Peg "):
            _finish(o,[clear,pearl,pin],[0,1,1,2],8)
        elif label.startswith("Feed "):
            _finish(o,[silk,hot],[0,0,1],12)
        elif label.startswith("Seal "):
            _finish(o,[gold,silk],[0,1],12)
        elif label.startswith("Tray "):
            finish(o,wine if int(label[-2:])%2 else lacquer)
        elif label.endswith("base"):
            _finish(o,[gold,silk,bronze],[0,2,1,0,0,1,0,0],32)
        elif label.endswith("stripe"):
            _finish(o,[gold,orange])
            for p in o.data.polygons:
                p.material_index = int(p.index%6==2)
        elif label.endswith("cylinder"):
            finish(o,lacquer)
        elif label.endswith("beacon"):
            finish(o,ruby)
        elif "bulb" in label:
            finish(o,lit)
        elif label=="Die-cut ticket":
            _finish(o,[wine,silk,pearl,gold],[0,0,2,3,1,0],60)
        elif label=="Postmark":
            _finish(o,[gold,silk,hot],[0,0,1,1,0,2],36)
        elif label=="Envelope":
            finish(o,clear,silk,pearl,ruby)
        elif label=="PINK SLIP":
            finish(o,pearl)
        elif label=="Back box":
            finish(o,wine)
        elif label.startswith("Riser"):
            finish(o,bronze)
        else:
            finish(o,gold)
