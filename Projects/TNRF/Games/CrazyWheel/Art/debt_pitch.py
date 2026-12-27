# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/debt_pitch.py
#  Description: Render a stitched football under the lights for the Debt365 sports page.
# ======================================================================================================================

from itertools import combinations
from math import cos, sin, sqrt, tau
from random import Random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops

from debt_studio import save


S = 4
SIZE = (480*S, 160*S)


def rgb(values):
    return Image.fromarray(np.clip(values, 0, 255).astype(np.uint8))


def ramp(t):
    t = np.clip(t, 0, 1)
    return t*t*(3-2*t)


def panels():
    # A truncated icosahedron has 12 caps on the old vertices and a
    # hexagonal patch on each triangle. Divide by the support distances
    # to intersect each face plane along a ray from the ball's centre.
    a = 1/sqrt(5)
    pole = np.array([.155, -.19, sqrt(1-.155**2-.19**2)])
    u = np.cross(pole, [0, -1, 0])
    u /= np.linalg.norm(u)
    v = np.cross(pole, u)
    caps = [pole]
    for i in range(5):
        t = i*tau/5-.42
        caps.append(a*pole+2*a*(cos(t)*u+sin(t)*v))
    caps.extend([-p for p in caps])
    normals = [p*3/(2+a) for p in caps]
    for p,q,r in combinations(caps, 3):
        if min(p@q, q@r, r@p) > .4:
            normals.append((p+q+r)/(1+2*a))
    return np.array(normals, np.float32)


def football(canvas):
    radius = 60*S
    y,x = (np.indices((2*radius,2*radius), dtype=np.float32)+.5-radius)/radius
    z = np.sqrt(np.maximum(0, 1-x*x-y*y))
    point = np.stack((x,y,z),axis=-1)
    planes = panels()
    hits = point @ planes.T
    nearest = np.argpartition(hits, -2, axis=-1)[...,-2:]
    face = nearest[...,1]
    delta = planes[face]-planes[nearest[...,0]]
    delta /= np.linalg.norm(delta,axis=-1,keepdims=True)
    seam = np.sum(point*delta,axis=-1)*60
    # Each panel bulges slightly above the seam. Shape the normal on
    # either side of the joint before lighting the leather.
    bevel = .39*np.exp(-((seam-.51)/.49)**2)+.10*np.exp(-seam/2.6)
    n = point - delta*bevel[...,None]
    n /= np.linalg.norm(n,axis=-1,keepdims=True)
    def light(axis):
        return np.maximum(0,n@np.asarray(axis,np.float32))

    dark = (face<12)[...,None]
    shade = .23+.72*light((-.56,-.68,.49))+.21*z
    colour = np.where(dark, [14,23,37], [245,248,239])*shade[...,None]
    colour += light((.74,.44,.45))[...,None]*np.where(dark,[2,7,14],[17,42,57])
    grain = np.random.default_rng(19).normal(0,1,z.shape)
    colour += (grain*(2.4+2.1*z))[...,None]
    colour += (light((-.46,-.51,.728))**35)[...,None]*[69,69,67]
    colour += (light((.64,-.51,.575))**39)[...,None]*[16,34,42]
    colour *= (.20+.80*ramp((seam-.12)/.74))[...,None]
    colour *= (.79+.21*ramp(seam/2.9))[...,None]
    colour += (light((-.85,-.54,.035))**6)[...,None]*[212,169,57]
    colour += (light((.94,-.33,.15))**9)[...,None]*[76,226,245]
    colour += (light((-.15,.99,.02))**5)[...,None]*[23,92,54]
    rim = (1-z)**4
    colour += rim[...,None]*np.where((x<-.3)[...,None],[226,176,64],[94,209,210])
    mask = Image.fromarray(np.uint8(255*(z>0)))
    canvas.paste(rgb(colour), ((380-60)*S,(80-60)*S),mask)


def add_glow(scene, layer, radius, strength):
    glow = layer.filter(ImageFilter.GaussianBlur(radius*S))
    return ImageChops.add(scene,glow.point(lambda v: v*strength))


def stadium(x,y,rng):
    # The second tier and its roof curve up towards both touchlines.
    sky = np.exp(-((x-394)/114)**2-((y-79)/56)**2)
    pixels = np.array([3,22,39])+sky[...,None]*[1,155,132]
    pitch = np.clip((y-122)/38,0,1)
    band = np.cos((x-384)/(12+28*pitch))
    lawn = .52+.16*np.tanh(9*band)+.48*(1-pitch)
    lawn *= 1-.77*np.exp(-((x-385)/48)**2-((y-149)/5)**2)
    pixels = np.where((y>122)[...,None],lawn[...,None]*[33,157,74],pixels)
    canvas = rgb(pixels)
    d = ImageDraw.Draw(canvas)
    def rail(offset):
        return [(i*S,round((offset-.0016*(i-380)**2)*S)) for i in range(151,490)]
    for base in [72,94,112]:
        d.polygon(rail(base)+[(490*S,122*S),(151*S,122*S)],"#041825")
        for _ in range(1750):
            i = rng.uniform(154,480)
            j = base-.0016*(i-380)**2+rng.uniform(2,19)
            if j>121:
                continue
            w = rng.uniform(.3,1.25)*S
            tint = rng.choice(["#083542","#09667b","#194550","#12756a","#678b86","#a5d7bd","#e4c470"])
            d.ellipse((i*S,j*S,i*S+w,j*S+w),tint)
        d.line(rail(base),"#178581",3*S)
        d.line(rail(base-1),"#ccffdd",3)
        d.line(rail(base+1),"#0a2430",4)
    d.line((200*S,122*S,480*S,122*S),"#82db95",3)
    d.line((427*S,123*S,503*S,160*S),"#cee9b5",5)
    for _ in range(6500):
        i,j = rng.uniform(220,485),rng.uniform(123,164)
        h = ((j-121)/39)**2*rng.uniform(.55,4)
        d.line((i*S,j*S,(i+h*rng.uniform(-.8,.8))*S,(j-h)*S),
               rng.choice(["#175f3e","#088650","#60bf40","#aadc4f","#06372b"]),rng.randint(1,3))
    # Raked floodlights and shallow cones of water vapour.
    lights = Image.new("RGB",SIZE)
    d = ImageDraw.Draw(lights)
    mist = np.zeros((*y.shape,3),np.float32)
    for cx,cy,sign in [(305,38,1),(458,36,-1)]:
        def loc(a,b):
            return ((cx+.97*a+.26*sign*b)*S,(cy-.26*sign*a+.97*b)*S)
        d.line([loc(0,0),loc(0,47)],"#455e60",2*S)
        d.polygon([loc(-15,-7),loc(15,-7),loc(15,7),loc(-15,7)],"#023130")
        for i in range(7):
            for j in range(3):
                px,py = loc(4.1*(i-3),4.45*(j-1))
                d.ellipse((px-5,py-5,px+5,py+5),"#fffee2")
        for slope in [.12,.32,.57,.95]:
            t = np.maximum(0,y-cy)
            beam = np.exp(-((x-cx-sign*slope*t)/(5+.13*t))**2)
            mist += (beam*ramp((y-cy)/10)*np.exp(-t/57))[...,None]*[12,45,41]
        flare = np.exp(-((x-cx)/64)**2-((y-cy)/.73)**2)
        mist += flare[...,None]*[53,91,83]
    canvas = ImageChops.add(canvas.filter(ImageFilter.GaussianBlur(S*.43)),rgb(mist))
    for radius,gain in [(12,2.5),(3,.55),(1.1,.45)]:
        canvas = add_glow(canvas,lights,radius,gain)
    return ImageChops.add(canvas,lights)


def hero():
    rng = Random(365)
    y,x = np.indices(SIZE[::-1],dtype=np.float32)/S
    scene = stadium(x,y,rng)
    trails = Image.new("RGB",SIZE)
    draw = ImageDraw.Draw(trails)
    for _ in range(24):
        u,v = rng.uniform(188,305),rng.uniform(357,434)
        start,end = rng.uniform(118,165),rng.uniform(35,117)
        bend,width = rng.uniform(-19,19),rng.uniform(.65,3)
        colour = rng.choice(["#d39a0b","#ffd429","#fffa8b","#3bb983","#13f799"])
        path = []
        for i in range(43):
            t = i/42
            path.append((S*(u+(v-u)*t),S*((1-t)*start+t*end+4*bend*t*(1-t))))
        draw.polygon(path+[(i,j+width*S*t/42) for t,(i,j) in reversed(list(enumerate(path)))],colour)
    for _ in range(160):
        i,j = rng.uniform(245,483),rng.uniform(0,160)
        w = rng.uniform(.4,4)
        draw.line((i*S,j*S,(i+w)*S,(j-.57*w)*S),rng.choice(["#ffe126","#fffcc1","#35c2ae"]),rng.randint(1,5))
    scene = add_glow(scene,trails,8,.92)
    scene = add_glow(scene,trails,2,.75)
    scene = ImageChops.add(scene,trails)
    football(scene)
    # Dark negative space behind the live type, with no hard panel edge.
    ground = np.array([3,28,32])+np.exp(-((x-225)/180)**2-((y-85)/115)**2)[...,None]*[0,27,11]
    fade = .08*ramp((x-150)/150)+.92*ramp((x-264)/65)
    fade += .32*ramp((x-213)/92)*(1-ramp((x-303)/25))*ramp((y-93)/60)
    fade = np.maximum(fade,ramp((x-302)/18)*ramp((68-np.hypot(x-380,y-80))/8))
    final = ground+(np.asarray(scene)-ground)*fade[...,None]
    save(rgb(final),"pitch",960)


if __name__ == "__main__":
    hero()
