# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/groves.py
#  Description: Plant the high banks with shaded spruce tiers, moss shelves and flowering verge plants.
# ======================================================================================================================

from math import sin, cos, tau, hypot
from random import Random

rng = Random(14321)
rand = rng.uniform
# From the interior of a crown to its sunlit shoot. Neighbouring stands share a hue.
spruces = [
    ('#102e35', '#15403d', '#1a5446', '#257353', '#458c5c', '#7faf63'),
    ('#102e38', '#123b42', '#17544c', '#236d5a', '#389371', '#73b27f'),
    ('#122e36', '#1a3c38', '#235345', '#387047', '#579353', '#98b760'),
]
import numpy as np
banks=np.load(root/'Banks.npz')['gap']
sites=[(3.5,39.5,8.6),(-3.5,-40.5,8.6),
       (-14,-8,2),(-11,11,2),(11,-12,2),(15,7,2)]
import runpy
for x,y,a,b,_ in runpy.run_path(str(root/'towers.py'))['CAMPS']:
    sites.append((x,y,4.6))

def clearance(x,y):
    gap=banks[round(512+y*4),round(512+x*4)]
    if gap<=0:return gap
    return min(gap,hypot(abs(x)-92,y)-12,*(hypot(x-a,y-b)-r for a,b,r in sites))


def point(x,y,z,r,a):
    return x+r*cos(a),y+r*sin(a),z


def facet(a,b,c,colour):
    mesh('Brush', [a,b,c], [(0,1,2)], colour)


def spruce(x,y,h):
    tones = spruces[int(1.6+sin(x*.097)+.34*sin(y*.15))]
    r = h*rand(.264,.315)
    # Sample before trimming so all surviving trees and the later jungle
    # retain their original seeded variations. Keep the full crown on land.
    phase = rand(0,tau)
    tips = iter([(rand(-.03,.04),rand(.79,1.08)) for _ in range(20)])
    if abs(x)+abs(y)+1.54*r>128:return
    cyl('heartwood',(x,y,h*.19-.1),r*.17,r*.09,h*.38+.3,'#493730',5)
    for tier in range(4):
        phase += 2.3
        z = h*(.15+.162*tier)
        size = r*(1-.183*tier)
        apex = point(x,y,z+h*.36,size*.12,phase)
        # Alternating drooped needles and gaps. Each ridge has a bright and a shadow plane.
        for j in range(5):
            a = phase+j*tau/5
            l = point(x,y,z+h*.093,size*.54,a-tau/10)
            dz,scale=next(tips)
            tip = point(x,y,z+h*dz,size*scale,a)
            rr = point(x,y,z+h*.093,size*.54,a+tau/10)
            ridge = point(x,y,z+h*.175,size*.62,a+.09)
            light = int(cos(a-.6)>0)
            facet(l,tip,ridge,tones[tier+light])
            facet(tip,rr,ridge,tones[tier+light+1])
            facet(l,ridge,apex,tones[tier])
            facet(ridge,rr,apex,tones[tier+light])


def shelf(x,y,r,h):
    a = rand(0,tau)
    n = 6
    centre = (x,y,h)
    top,foot = [],[]
    for i in range(n):
        t = a+i*tau/n
        size = rand(.75,1)*r
        top.append(point(x,y,h*rand(.6,.97),size*.77,t+.09))
        foot.append(point(x,y,-.24,size,t))
    for i in range(n):
        a,b = top[i-1],top[i]
        cap=rng.choice(('#5d8047','#708d4c','#568049','#81974c'))
        base=rng.choice(('#253e43','#374950','#35474b'))
        wall=rng.choice(('#576563','#516261','#435958'))
        if abs(x)+abs(y)+1.42*r>128:continue
        facet(a,b,centre,cap)
        facet(foot[i-1],foot[i],a,base)
        facet(a,foot[i],b,wall)


def tuft(x,y,r,bloom):
    base = (x,y,-.1)
    phase = rand(0,tau)
    greens = rng.choice([('#266043','#509141','#98be4c'),('#1e614b','#348458','#80b55c')])
    for i in range(7):
        a = phase+i*2.4
        w = r*rand(.48,.95)
        h = r*rand(.42,1.12)
        tip = point(x,y,h,w,a)
        l = point(x,y,h*.69,w*.58,a-.42)
        rr = point(x,y,h*.69,w*.58,a+.42)
        m = point(x,y,h*.48,w*.49,a)
        facet(base,m,rr,greens[0])
        facet(base,l,m,greens[0])
        facet(m,tip,rr,greens[1])
        facet(m,l,tip,greens[2])
    if bloom:
        shade = rng.choice(('#f1b633','#b087e2','#65cde1','#f2e5bb'))
        for i in range(3):
            t = phase+i*tau/3
            cx,cy,z = point(x,y,r*rand(.8,1.2),r*.35,t)
            for j in range(4):
                u = t+j*tau/4
                facet((cx,cy,z),point(cx,cy,z+r*.082,r*.23,u-.63),point(cx,cy,z+r*.082,r*.23,u+.63),shade)


# Low, broken cover close to the roads keeps tall boughs out of the camera's line of sight.
for sx in (-1,1):
    for sy in (-1,1):
        for u in range(2,119,4):
            for v in range(2,111,4):
                x,y = sx*(u+rand(-1.53,1.53)),sy*(v+rand(-1.53,1.53))
                gap = clearance(x,y)
                if .25<gap<1.55:
                    tuft(x,y,rand(.48,1.14),rng.random()<.23)
                if gap<1.55:
                    continue
                if rng.random()<.22:
                    shelf(x,y,min(3.5,gap*.9),rand(1.3,3.7))
                    if clearance(x+sx*1.4,y+1.4)>1.6:
                        shelf(x+sx*1.4,y+1.4,1.6,1.1)
                else:
                    spruce(x,y,min(gap*2.42,rand(5.6,9.2)))

# Small coppices fill narrow islands between winding tracks.
for i in range(-88,89,2):
    for j in range(-91,92,2):
        x,y=i+rand(-.61,.61),j+rand(-.61,.61)
        gap=clearance(x,y)
        if gap<=.58 or gap>4.5:continue
        if gap<1.12:
            tuft(x,y,.69,rng.random()<.16)
        elif rng.random()<.73:
            spruce(x,y,min(6.2,gap*3.2))
        else:
            shelf(x,y,min(gap*.94,1.97),rand(.54,1.57))

# March a signed clearance field. Shared crossing coordinates keep adjacent
# cliff sections stitched, including at the tips of the narrow jungle hooks.
def ledge(x,y):
    return 1.72+.41*sin(.46*x+.19*y)+.33*cos(.54*y-.21*x)+.11*sin(1.65*x+.82*y)


def cliff(a,b):
    x,y,h=a
    u,v,k=b
    if hypot(x-u,y-v)<.01:return
    # The moss lip and submerged foot follow the exact same contour.
    nx,ny=.15*cos(x*.73),.15*sin(y*.63)
    m=(x+nx,y+ny,h*.57)
    n=(u+.15*cos(u*.73),v+.15*sin(v*.63),k*.57)
    aa=(x,y,h*.85)
    bb=(u,v,k*.85)
    shade=rng.choice(('#374d50','#344649','#425758','#354249'))
    light=rng.choice(('#64736b','#5b6e62','#596769','#758073'))
    mesh('Bedding',[(x,y,-.25),(u,v,-.25),n,m],[(0,1,2,3)],shade)
    mesh('Slate',[m,n,bb,aa],[(0,1,2,3)],light)
    mesh('Lichen',[aa,bb,b,a],[(0,1,2,3)],rng.choice(('#536838','#647943','#496644')))


def ridge(points):
    if max(p[2] for p in points)<=0:return
    top=[]
    start=end=None
    for i,(x,y,d) in enumerate(points):
        u,v,e=points[i-1]
        if (d>0)!=(e>0):
            t=d/(d-e)
            a,b=x+t*(u-x),y+t*(v-y)
            edge=(a,b,ledge(a,b))
            if d>0:end=edge
            else:start=edge
            top.append(edge)
        if d>0:
            top.append((x,y,ledge(x,y)+min(.96,d*.45)))
    if start:cliff(start,end)
    tone=rng.choice(('#557b42','#54783d','#638443','#527139','#628047'))
    mesh('Moss crown',top,[tuple(range(len(top)))],tone)


# Frame the outer lanes with the same strata. Beyond this band the canopy
# hides the forest floor, so it needs no raised mesh.
grid={}
for i in range(-63,64):
    for j in range(-64,65):
        x,y=i*1.5,j*1.5
        d=min(clearance(x,y)-.44,100-abs(x)-abs(y))
        grid[i,j]=(x,y,float(d))
for i in range(-63,63):
    for j in range(-64,64):
        a,b,c,d=grid[i,j],grid[i+1,j],grid[i+1,j+1],grid[i,j+1]
        if max(p[2] for p in (a,b,c,d))<0:continue
        if min(p[2] for p in (a,b,c,d))>0:
            ridge((a,b,c,d))
        else:
            ridge((a,b,c))
            ridge((a,c,d))


# Fill the bank with overlapping shrubs. Leaf sprays sit on the crown
# and shoulders, above a continuous skirt that meets the ground.
towers=runpy.run_path(str(root/'towers.py'))['TOWERS']
def shrub(x,y,h,r):
    phase=rand(0,tau)
    dark,body,top,light=rng.choice([
        ('#164437','#26663f','#49933d','#a3c64c'),
        ('#154738','#23704a','#539c46','#b3d760'),
        ('#204835','#387b38','#689e39','#c6d963')])
    n=7
    angles=[phase+(j+rand(-.17,.17))*tau/n for j in range(n)]
    radii=[rand(.88,1.12)*r for _ in angles]
    rings=[[point(x,y,z*h,w*reach,a) for a,reach in zip(angles,radii)]
           for z,w in [(-.22,.69),(.48,1),(.81,.86),(.98,.48)]]
    for lo,hi,c in zip(rings,rings[1:],(dark,body,top)):
        mesh('Boughs',lo+hi,[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)],c)
    mesh('Crown',rings[-1],[tuple(range(n))],top)
    for j in range(8):
        a=phase+2.4*j
        reach,level=[(.26,.99),(.57,.905),(.83,.75)][j%3]
        u,v,z=point(x,y,h*level,r*reach,a)
        for bend in (-.68,.45):
            direction=a+bend
            length=rand(.27,.48)
            w=length*.4
            m,k,t=point(u,v,z+.12,length*.53,direction)
            l=point(m,k,t-.04,w,direction+tau/4)
            right=point(m,k,t-.04,w,direction-tau/4)
            end=point(u,v,z+rand(.07,.2),length,direction)
            # Oval, folded leaves with a pale upper plane.
            mesh('Leaf',[(u,v,z),right,end,(m,k,t)],[(0,1,2,3)],top if j%3 else light)
            mesh('Leaf',[(u,v,z),(m,k,t),end,l],[(0,1,2,3)],light if j%3==1 else body)

def brush(x,y,angle,radius):
    dx,dy=cos(angle),sin(angle)
    count=max(3,round(2*radius/1.35))
    for row in (-1,0,1):
        for i in range(count):
            s=(i+.5)*2/count-1
            along=s*radius+rand(-.22,.22)
            across=row*rand(.73,1.03)
            a=x+along*dx-dy*across
            b=y+along*dy+dx*across
            if abs(b)<7 or abs(a)+abs(b)>79 or clearance(a,b)>0:continue
            if any(hypot(a-u,b-v)<2.95 for u,v in towers):continue
            shrub(a,b,rand(1.27,1.57)*(1-.31*abs(row)),rand(.83,1.12))

# Read each cross section independently. The painted banks have unequal
# widths and their centres drift laterally along the shoreline.
for y in (11.94,-9.94):
    for row in (0,-1,1):
        v=y+row*.92
        section=banks[round(512+4*v)]
        left=512-np.flatnonzero(section[512::-1]>0)[0]
        right=512+np.flatnonzero(section[512:]>0)[0]
        count=round((right-left)/4/1.22)
        for u in np.linspace(left+1,right-1,count+1):
            x=(u-512)/4+rand(-.13,.13)
            h=rand(1.26,1.62)*(1-.3*abs(row))
            shrub(x,v+rand(-.2,.2),h,rand(.91,1.16))
# River mouths and inland junctions only. Keep lane centres bare.
for side in (-1,1):
    for x,y,a,r in [(-9,30,1.42,2.6),(-15,45,.87,2.8),
                    (17,54,.22,2.7),(30,42,.64,2.15),(-39,30,.17,2.4)]:
        brush(x*side,y*side,a,r)

# Break up the continuous cap with compact broadleaf crowns. These grow
# from the crest instead of losing their lower foliage inside the rock.
rng=Random(762)
rand=rng.uniform
for x,y,d in grid.values():
    if d<.28 or d>5 or abs(x)+abs(y)>94:continue
    if rand(0,1)>.51+.21*sin(x*.6+y*.31):continue
    z=ledge(x,y)+min(.96,d*.45)
    hue=rng.choice([('#184636','#307347','#659845'),
                    ('#164333','#256145','#459050'),
                    ('#29492a','#527837','#90ac47')])
    for k in range(3):
        a=k*tau/3+rand(-.52,.52)
        u,v=x+.51*cos(a),y+.51*sin(a)
        r=rand(.39,.84)
        h=r*rand(1.12,1.74)
        low=[point(u,v,z-.49,r*.67,a+i*tau/5) for i in range(5)]
        high=[point(u,v,z+h*rand(.26,.58),r,a+i*tau/5) for i in range(5)]
        peak=(u+.15,v+.11,z+h)
        for i in range(5):
            mesh('Holly',[low[i-1],low[i],high[i],high[i-1]],[(0,1,2,3)],hue[0])
            facet(high[i-1],high[i],peak,hue[1+int(cos(a+i*tau/5)>.4)])
    if d>1.15 and rand(0,1)<.28:
        h=rand(2.1,3.9)
        for j in range(3):
            cyl('Juniper',(x,y,z+h*(.14+j*.27)),h*(.32-.064*j),.035,h*.61,
                ('#164938','#236248','#38815a')[j],7)
