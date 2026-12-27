# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/rostrum.py
#  Description: Build a seamless rehearsal floor with a pool of light beneath the wheel.
# ======================================================================================================================

from math import cos, exp, pi, sin, tanh
from pathlib import Path
import runpy
import uuid


def paint(x, y, z):
    # Softbox above the shoe, a contact shadow under the plinth and two gel lights.
    side = tanh(2*x)
    spot = exp(-.62*x*x - 1.12*(z+.12)**2 - 1.4*y*y)
    contact = exp(-max(0, abs(x)-.41)**2/.015 - max(0, abs(z+.095)-.32)**2/.018 - 6*y)
    shadow = exp(-1.5*x*x - 2.7*(z+.18)**2 - 2*y)
    gel = exp(-1.2*(abs(x)-1.88)**2 - .45*(y-.92)**2 - .13*(z+1.2)**2)
    light = (1-.89*contact)*(1-.56*shadow)
    return (light*(.042 + .26*spot + .068*(1+side)*gel),
            light*(.034 + .21*spot + .054*(1-side)*gel),
            light*(.052 + .22*spot + .046*gel))


def sweep():
    # Profile runs from the camera, around a 72 cm cove and up the back.
    profile = [(-.002, z, 1, 0) for z in (6, 2.5, 1.6, 1.3)]
    profile.extend((-.002, i/40, 1, 0) for i in range(44, -25, -1))
    for i in range(1, 25):
        a = i*pi/48
        profile.append((.718-.72*cos(a), -.6-.72*sin(a), cos(a), sin(a)))
    profile.extend((.718+i/12, -1.32, 0, 1) for i in range(1, 52))
    xs = [-12, -5, *[i/32 for i in range(-128, 129)], 5, 12]
    vertices, indices = {}, []
    for y, z, ny, nz in profile:
        for x in xs:
            i = len(vertices)
            vertices[x,y,z,0,ny,nz,*paint(x,y,z),.5,.5] = i
            if i >= len(xs) and x != xs[0]:
                j = i-len(xs)
                indices.extend((j-1, j, i, j-1, i, i-1))
    return vertices, indices


def build():
    root = Path(__file__).resolve().parents[1]
    packed = runpy.run_path(str(root.parent / "HighStreet/Art/packed.py"))
    path = root / "Assets/Models/Rostrum.glb"
    packed["pack"](path, {"Sweep": sweep()})
    meta = path.with_suffix(".glb.meta")
    if not meta.exists():
        def guid(key):
            return uuid.uuid5(uuid.NAMESPACE_URL, "tnrf/crazy-wheel/" + key).hex
        data = dict(id=guid(path.name), importer="gltf", importerVersion=1,
                    settings={"scale": 1}, subAssets={"mesh/Sweep": guid("mesh/Sweep")})
        packed["save"](meta, dict(format="rm.meta", version=1, data=data))


if __name__ == "__main__":
    build()
