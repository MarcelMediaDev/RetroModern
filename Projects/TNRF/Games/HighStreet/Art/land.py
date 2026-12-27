# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/land.py
#  Description: Shape the river, outer crossings and connecting forest trails.
# ======================================================================================================================
from math import sin,cos,tau,hypot
from random import Random
import numpy as np

xs=[x for x in range(-128,129,2) if 48<=abs(x)<=64 or x%8==0]
for x,end in zip(xs,xs[1:]):
    for y in range(-128,128,8):
        # The diamond edges cross grid rows at multiples of eight. Retain
        # the two-metre ramp strips and collapse boundary quads to triangles.
        def clip(a,b):
            limit=128-abs(a)
            return a,max(-limit,min(limit,b)),-.06
        face=list(dict.fromkeys([clip(x,y),clip(end,y),clip(end,y+8),clip(x,y+8)]))
        if len(face)>=3:
            mesh('bank',face,[tuple(range(len(face)))],'#557e46')

# Smooth the classified contour before clipping the fords. Keep both pool mouths open.
rng=Random(664)
field=np.load(root/'Banks.npz')
gap=field['gap']
depth=field['wet']
for axis in (0,1):
    depth=sum(np.roll(depth,k,axis)*(5-abs(k)) for k in range(-4,5))/25
wet=depth[::3,::3]
for j,i in np.argwhere(wet> -1.25):
    corners=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
    points=[]
    shore=[]
    for k,(u,v) in enumerate(corners):
        a,b=corners[k-1]
        d,e=float(wet[v,u]),float(wet[b,a])
        if (d>0)!=(e>0):
            f=d/(d-e)
            pt=((u+(a-u)*f)*.75-128,(v+(b-v)*f)*.75-128,-.012)
            points.append(pt)
            shore.append(pt)
        if d>0:
            points.append((u*.75-128,v*.75-128,-.012))
    if len(points)<3:continue
    mesh('pool',points,[tuple(range(len(points)))],'#147e87')
    if len(shore)!=2:continue
    (x,y,_),(u,v,_)=shore
    span=hypot(x-u,y-v)
    if span<.14:continue
    # Broken foam, rushes and pale gravel follow the banks. Leave crossings clear.
    if rng.random()<.65:
        width=rng.uniform(.028,.082)/span
        a,b=(v-y)*width,(x-u)*width
        mesh('wash',[(x,y,.009),((x+u)*.5+a,(y+v)*.5+b,.009),(u,v,.009),
                     ((x+u)*.5-a,(y+v)*.5-b,.009)],[(0,1,2,3)],'#76c6bb')
    if gap[round(512+y*4),round(512+x*4)]<-.55:continue
    if rng.random()<.26:
        cyl('shingle',(x,y,.015),.28,.15,.24,'#697779',6)
    if rng.random()<.23:
        for k in range(7):
            t=k*2.4
            a,b=cos(t),sin(t)
            h=rng.uniform(.34,1.13)
            mesh('rush',[(x+a*.22,y+b*.22,-.08),(x+a*.22+b*.11,y+b*.22-a*.11,-.08),
                         (x+a*.42,y+b*.42,h)],[(0,1,2)],rng.choice(('#6b9742','#adc15a','#35826a')))

# Layered broken calderas. The open sector faces the channel on each bank.
for side in (-1,1):
    cx,cy=side*3.5,side*40-.5
    crystal,flare=('#ed6944','#ffcb71') if side<0 else ('#905ade','#63f1e2')
    def at(r,t,z):
        return cx+side*r*cos(t),cy+side*r*sin(t),z
    rings=[]
    for i in range(21):
        t=(i-10)*.245
        h=1.2+2.7*(1-abs(i-10)/10)+rng.uniform(-.42,.42)
        r=5.62+rng.uniform(-.19,.22)
        rings.append([at(r-.26,t,-.14),at(r,t,h*.38),at(r+.65,t,h*.83),
                      at(r+.86,t,h),at(r+1.97,t,h*.89),at(r+2.56,t,-.18)])
        if i%3==1:
            for k in range(3):
                a=t+.08*(k-1)
                height=rng.uniform(.68,1.49)
                beam('shard',at(r+1.19,a,h*.81),at(r+.86,a,h+height),.21,crystal,5)
                cyl('facet',at(r+.86,a,h+height+.17),.215,0,.39,flare,5)
        if i%5==0:
            cyl('seal',at(r+.08,t,.85),.47,.36,1.88,'#323f51',7)
            cyl('gold',at(r+.08,t,1.77),.39,.42,.16,'#c4914a',7)
            cyl('fire',at(r+.08,t,2.12),.27,0,.62,flare,6)
    for left,right in zip(rings,rings[1:]):
        for k,colours in enumerate([('#203547','#243748'),('#40556a','#364658'),('#61717d','#56657a'),
                                    ('#749256','#6d864c'),('#324352','#465664')]):
            mesh('rim',[left[k],left[k+1],right[k+1],right[k]],[(0,1,2),(2,3,0)],rng.choice(colours))
    for row in (rings[0],rings[-1]):
        mesh('lip',row,[tuple(range(len(row)))],'#354758')
