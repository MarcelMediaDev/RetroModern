# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/blast_world.py
#  Description: Build the orbital sky, foil and the life-size launch pad for the Blender master.
# ======================================================================================================================

"""Build alongside blast_stage.py. Coordinates here are in metres on the show floor."""
from math import cos, sin, tau
from pathlib import Path
from random import Random

from PIL import Image


def streamers(parts):
    # Foil is folded into two-sided strips. Each visible volley reuses this
    # little mesh with a different tumble, initial speed and angle.
    stream=({},[])
    vertex,quad,ink=(parts[k] for k in ("vertex","quad","ink"))
    rng=Random(3981)
    for i in range(22):
        paint=rng.choice(("fff388","ffaf16","ffd328","ff3752","ff5db4","02dfe1","fff9db"))
        x,y,z=(rng.uniform(-1.,1.) for _ in range(3))
        w=rng.uniform(.018,.05)
        length=rng.uniform(.088,.198)
        angle=rng.uniform(-tau,tau)
        def foil(t,k,light):
            a,b=t*length,k*w
            return vertex(x+w*t*t,y+a*cos(angle)-b*sin(angle),z+a*sin(angle)+b*cos(angle),ink(paint,light))
        for a,b,shade in ((-1,-.18,.58),(-.18,.4,1.8),(.4,1,.88)):
            corners=(foil(a,-1,shade),foil(a,1,shade),foil(b,1,shade),foil(b,-1,shade))
            quad(stream,*corners)
            quad(stream,*reversed(corners))
    path=parts['ASSETS']/'Models/BlastConfetti.glb'
    parts["metadata"](path, 'gltf', {'scale':1}, ['mesh/Foil'])
    parts["PACK"]["pack"](path,{'Foil':stream})


def build(parts, body):
    vertex, quad, ink = (parts[key] for key in ("vertex", "quad", "ink"))
    streamers(parts)
    sky = parts["part"]("Sky", lambda: Image.open(Path(__file__).with_name("OrbitSpace.png")))
    # Keep the planets and horizon in the wide lens. Ease the lower clouds
    # into the steep view through the glass before extending the overscan.
    for high,low,v0,v1 in ((22.5,-14,0,.774),(-14,-20,.774,.89),
                           (-20,-26,.89,.966),(-26,-32,.966,.999),(-32,-95,.999,1)):
        quad(sky, vertex(0,high,-40,u=0,v=v0),vertex(0,high,40,u=1,v=v0),
             vertex(0,low,40,u=1,v=v1),vertex(0,low,-40,u=0,v=v1))


def platform(parts,body):
    vertex, quad, ink = (parts[key] for key in ("vertex", "quad", "ink"))
    def point(x,y,z,c,k=1):
        return vertex(x+6, y, z, ink(c,k))

    def lathe(x,z,profile,segments=64):
        last=None
        for y,r,c in profile:
            row=[]
            for i in range(segments):
                t=i*tau/segments
                k=.68+.32*cos(t-.32)+.84*max(0,cos(6*t-.49))**8
                row.append(point(x-r*cos(t),y,z+r*sin(t),c,k))
            if last:
                for i in range(segments):
                    quad(body,last[i-1],row[i-1],row[i],last[i])
            last=row

    # A cantilevered red lacquer pad and scalloped gold skirt below the host.
    lathe(5.39,1.37,[
        (-1.15,.25,'230d26'),(-.88,1.06,'480e20'),(-.78,1.07,'ed891a'),
        (-.73,1.19,'ffeb94'),(-.7,1.16,'9d440a'),(-.35,1.85,'901331'),
        (-.30,1.93,'f7971a'),(-.25,1.97,'ffedb6'),(-.20,2.00,'b14d07'),
        (-.12,2.,'4c1032'),(-.09,2.01,'ff901b'),(-.04,2.02,'fff4b6'),
        (-.02,2.,'fdaf2f'),(-.01,1.99,'ffe681'),(-.01,1.87,'ffcd47'),
        (-.01,1.86,'521420'),(-.005,1.79,'b10a23'),(-.005,1.52,'ff1c32'),
        (-.005,1.51,'fdb44c'),(-.005,1.48,'fff4bb'),(-.005,1.46,'a40c26'),
        (-.005,.09,'f0254f'),(-.005,0,'ad0527')],96)
    for i in range(48):
        a=tau*i/48
        lathe(5.39+1.99*sin(a),1.37+1.99*cos(a),
              [(-.2,0,'fff4ab'),(-.16,.047,'ffe484'),(-.13,.042,'ffffce'),(-.11,0,'ffe283')],8)

    # The red, moving dome is the existing plunger from the annex, rendered
    # over a fluted brass pedestal on this camera. It travels 42 mm.
    lathe(5.62,1.56,[
        (-.01,.36,'440e23'),(.03,.33,'af5809'),(.05,.33,'ffe081'),
        (.08,.29,'fffba9'),(.11,.255,'a33404'),(.14,.19,'ec8011'),
        (.18,.18,'62102f'),(.22,.164,'260e2d'),(.73,.148,'551642'),
        (.75,.17,'e5a332'),(.8,.22,'fffac7'),(.82,.252,'ad5411'),(.846,.252,'f49a19'),
        (.861,.252,'fff0ab'),(.886,.225,'ffd859'),(.898,.216,'9f1913'),
        (.917,.204,'fff5ad'),(.917,.186,'fffff8'),(.897,.178,'6c1718'),(.888,.14,'160d20')])
    for i in range(16):
        t=i*tau/16
        lathe(5.62+.157*cos(t),1.56+.157*sin(t),[(.18,.01,'c67517'),(.74,.009,'ffc84c')],6)
