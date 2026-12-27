# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/paint.py
#  Description: Bake the original forest floor and seamless watercolour pigment for the arena.
# ======================================================================================================================

from pathlib import Path
import numpy as np
from PIL import Image
from towers import TOWERS, INHIBITORS, CAMPS, CORE, SPAWN, WALL, WALL_START, WALL_END


assets=Path(__file__).resolve().parents[1]/'Assets'
rng=np.random.default_rng(602)

def noise(n,k):
    a=rng.normal(0,1,(k,k)).astype('float32')
    return np.asarray(Image.fromarray(a).resize((n,n),Image.Resampling.BICUBIC))
def save(name,a):
    tmp=assets/(name+'.tmp')
    Image.fromarray(np.clip(a,0,255).astype('uint8')).save(tmp,format='PNG')
    tmp.replace(assets/(name+'.png'))
n=512
grain=sum(noise(n,k)*v for k,v in ((7,11),(19,10),(48,8),(123,6),(300,4)))
for i in range(18):
    blend=i/18
    grain[:,i]=grain[:,i]*blend+grain[:,-1]*(1-blend)
    grain[i,:]=grain[i,:]*blend+grain[-1,:]*(1-blend)
save('Pigment',np.stack([201+grain*1.12,209+grain,217+grain*.79],axis=-1))


# Plan codes from the supplied diagram: woods, paths, water, forecourts.
plan=np.load(Path(__file__).with_name('Plan.npz'))['zones']
v=np.arange(-128,128.25,.25)
u,w=np.meshgrid(v,v)
i=np.rint(685+9.1*(u-w)/np.sqrt(2)).astype(int)
j=np.rint(632-8.43*(u+w)/np.sqrt(2)).astype(int)
zones=np.pad(plan,1)[np.clip(j+1,0,len(plan)+1),np.clip(i+1,0,plan.shape[1]+1)]
zones[(zones==2)&(abs(u)>31)]=3
# Chamfer distance in metres, positive inside the forest.
def distance(mask):
    t=np.where(mask,0.,12.).astype('float32')
    for _ in range(47):
        for dim in (0,1):
            np.minimum(t,np.roll(t,1,dim)+.25,out=t)
            np.minimum(t,np.roll(t,-1,dim)+.25,out=t)
        for step in (-1,1):
            np.minimum(t,np.roll(t,(1,step),(0,1))+.354,out=t)
            np.minimum(t,np.roll(t,(-1,step),(0,1))+.354,out=t)
    return t
# Recess towers into the verge and carve inward-facing camp bowls.
for tx,ty in TOWERS+INHIBITORS:
    zones[((u-tx)**2+(w-ty)**2<2.75**2)&(zones==0)]=1
for cx,cy,a,b,_ in CAMPS:
    dx,dy=u-cx,w-cy
    r2=dx*dx+dy*dy
    zones[(r2<6**2) & (a*dx+b*dy<.68*np.sqrt(r2))]=0
    throat=(abs(a*dy-b*dx)<2.55)&(a*dx+b*dy>0)&(a*dx+b*dy<10)
    zones[(r2<4**2)|(throat&(zones==0))]=1
gap=distance(zones>0)-distance(zones==0)
wet=distance(zones!=2)-distance(zones==2)
np.savez_compressed(assets.parent/'Art'/'Banks.npz',gap=gap,wet=wet)
# Reserve the raised council platforms and a shoulder around the tree line.
walk=(gap<=-.25)&(np.hypot(abs(u)-CORE,w)>5.0)
arc=np.degrees(np.arctan2(abs(w),92-abs(u)))
wall=(abs(np.hypot(abs(u)-92,w)-WALL)<1.55)&(arc>WALL_START-2)&(arc<WALL_END+2)
walk[wall]=False
# Rear arcade and return walls, beyond the playable pad.
walk[(abs(u)>=SPAWN-.5)&(np.hypot(abs(u)-SPAWN,w)>4.15)]=False
rows=walk[::-4,::4].copy()
assert len(set(TOWERS))==22
for tx,ty in TOWERS+INHIBITORS:
    assert gap[512+4*ty,512+4*tx]<-2.4
    rows[(u[::-4,::4]-tx)**2+(w[::-4,::4]-ty)**2<2.0**2]=False
# A four-connected route around the plinth needs the diagonal corners
# of its two-metre ring too. Only trim the first quarter metre of verge.
for tx,ty in TOWERS:
    for dx in (-2,2):
        for dy in (-2,2):
            assert gap[512+4*(ty+dy),512+4*(tx+dx)]<=.36
            rows[128-ty-dy,128+tx+dx]=True
# Allow entry through the river-facing gaps while keeping units off the rims.
for side in (-1,1):
    dx=side*u[::-4,::4]-3.5
    dy=side*(w[::-4,::4]+.5)-40
    r=np.hypot(dx,dy)
    rows[(r>4.75)&(r<8.6)&(dx>-.66*r)]=False
from collections import deque
q=deque([(128,128)])
nav=np.zeros_like(rows)
nav[128,128]=True
while q:
    i,j=q.popleft()
    for a,b in ((i-1,j),(i+1,j),(i,j-1),(i,j+1)):
        if rows[a,b] and not nav[a,b]:
            nav[a,b]=True
            q.append((a,b))
assert nav.sum()>.99*rows.sum(), (nav.sum(),rows.sum())
for tx,ty in [(SPAWN,0),(-SPAWN,0)]+[(x,y) for x,y,_,_,_ in CAMPS]:
    assert nav[128-ty,128+tx], (tx,ty)
assert len(set(TOWERS+INHIBITORS))==28
for tx,ty in TOWERS:
    ring=nav[126-ty:131-ty,126+tx:131+tx]
    assert ring[[0,-1],:].all() and ring[:,[0,-1]].all() and not ring[2,2]
# Keep each gate pair on its avenue. Both sides must remain passable.
for i in range(6):
    x1,y1=TOWERS[(i//3)*11+(i%3)*3+2]
    x2,y2=INHIBITORS[i]
    assert abs(x1)<abs(x2)<CORE
    if i%3==1:
        assert y1==y2==0
    else:
        assert abs(x1)+abs(y1)==abs(x2)+abs(y2)==89
        for offset in (-5,5):
            for step in range(1,11):
                xx=(1 if x1>0 else -1)*(62+step)
                yy=(1 if y1>0 else -1)*(89-abs(xx)+offset)
                assert nav[128-yy,128+xx],(xx,yy)
# Validate the middle and both outer approaches through the gates.
for side in (-1,1):
    assert all(nav[128,128+x*side] for x in range(59))
    for bypass in (-4,4):
        assert all(nav[128+bypass,128+x*side] for x in range(59,73))
    for bank in (-1,1):
        assert all(nav[128+bank*(89-x),128+side*x] for x in range(16,62))
assert nav[88,132] and nav[169,124]
lua=assets.parent/'Scripts'/'Lua'/'Trails.lua'
head=lua.read_text().split('return {')[0].rstrip()
lua.write_text(head+'\n\nreturn {\n'+''.join('    "'+''.join('.' if t else '#' for t in row)+'",\n' for row in nav)+'}\n')
# The field and water masks remain at gameplay resolution. Shade the
# diamond in horizontal strips so the working set stays independent of area.
def smooth(t):
    t=np.clip(t,0,1)
    return t*t*(3-2*t)


def mix(a,b,t):
    return a+(b-a)*t[:,None]


def band(d,w):
    return smooth((w+.034-abs(d))/.068)


ppm=24
size=256*ppm
sheet=Image.open(Path(__file__).with_name('Surface.png')).convert('RGB')
half=sheet.width//2
assert sheet.height==2*half
tiles=[]
for tile,repeat in enumerate((107,157,135,124)):
    i,j=tile%2*half,tile//2*half
    swatch=sheet.crop((i+4,j+4,i+half-4,j+half-4))
    tiles.append(np.asarray(swatch.resize((repeat,repeat),Image.Resampling.LANCZOS),dtype='float32'))


def material(tile,u,v):
    # Mirror alternate patches at the trimmed swatch boundaries. Sample
    # from the texel centres even on the negative side of the map.
    tex=tiles[tile]
    k=len(tex)
    def wrap(x):
        ix=np.floor(x*ppm).astype('i')%(2*k)
        return np.where(ix>=k,2*k-1-ix,ix)
    return tex[wrap(v),wrap(u)]


def court(x,y,grain):
    u,v=abs(x),abs(y)
    cool=(x<0)[:,None]
    enamel=np.where(cool,[34,75,111],[113,45,52]).astype('f')
    gold=np.array([184,141,79],dtype='f')
    # Mortar follows the axial street all the way to each threshold.
    floor=material(3,x,y)*np.where(cool,[.91,1.,1.02],[1.07,.94,.86]).astype('f')
    road=np.minimum(v,abs(u+v-89)*.707107)
    core=np.hypot(u-CORE,v)
    clear=smooth((core-5.18)*3)*smooth((u-53)*.24)
    route=road-2.57
    floor*=.85+.21*smooth(-route*2)[:,None]
    floor=mix(floor,enamel,band(route,.16)*clear*.83)
    floor=mix(floor,gold,band(abs(route)-.185,.045)*clear*.85)
    for cx,cy,r,n in [(CORE,0,5.00,40),(SPAWN,0,4.52,36),(70,19,2.32,20),
                       (69,0,2.32,20),(77,4,2.24,18),(65,24,2.24,18),(62,0,2.24,18)]:
        a,b=u-cx,v-cy
        radius=np.hypot(a,b)
        active=radius<r+1
        t=np.arctan2(b[active],a[active])*(n/(2*np.pi))
        seam=abs((t+.5)%1-.5)
        d=radius[active]-r
        width=.41 if cx==CORE else .22
        # Pale voussoirs between recessed bronze and enamel.
        stone=floor[active]
        stone=mix(stone,enamel[active],band(d,width+.14)*.91)
        block=band(d,width)*smooth((seam-.013)*26)
        stone=mix(stone,floor[active]*1.21+14,block)
        stone=mix(stone,gold,band(abs(d)-width-.11,.042))
        if cx==CORE:
            stone=mix(stone,gold,band(d,.28)*smooth((.20-seam-abs(d)*.53)*24))
        floor[active]=stone*(.76+.24*smooth((d+width+.29)/.54))[:,None]
    arc=np.hypot(u-92,v)-WALL
    angle=np.degrees(np.arctan2(v,92-u))
    dist=np.minimum(angle-WALL_START,WALL_END-angle)
    wallshadow=smooth((dist+3.1)*.65)*smooth((2.3-abs(arc))*.66)
    return floor*(1-.52*wallshadow)[:,None]+grain[:,None]*3


def sample(field,u,v):
    # All sources span the entire map, including the half-open last cell.
    i=u.astype('i')
    j=v.astype('i')
    f=u-i.astype('f')
    g=v-j.astype('f')
    return (field[j,i]*(1-f)+field[j,i+1]*f)*(1-g)+(field[j+1,i]*(1-f)+field[j+1,i+1]*f)*g


def ground(x,y,d,water,cloud,brush,grit):
    u,v=abs(x),abs(y)
    road=np.minimum(v,abs(u+v-89)*.707107)
    # Expose worn flagstone through thin soil, with a ragged grass verge.
    lawn=material(0,x+.15*brush,y+.11*cloud)
    clay=material(1,.8*x-.6*y,.6*x+.8*y)
    stone=material(2,x+.09*cloud,y+.12*brush)
    clay=clay*.81+np.array([3,11,15],dtype='f')
    lawn=lawn*np.array([.89,.81,.85],dtype='f')+np.array([7,9,12],dtype='f')
    grain=(lawn[:,1]-96)/88
    lane=smooth((4.68-road+.36*brush+.24*grit)/1.4)
    moss=smooth((d+2.42+.56*cloud+.38*brush+.19*grit+.45*grain)/1.33)
    verge=np.maximum(moss,.28*smooth(cloud+brush*.5))*(1-lane)
    soil=mix(clay,lawn,verge)
    cobble=smooth(.65+.41*cloud+.39*brush+.19*grit)
    flag=lane*(.58+.42*cobble)
    floor=mix(soil,stone,flag)
    floor=mix(floor,stone*.8,smooth((water+1.28+.25*brush)*1.05)*(1-lane))
    # Worn camp floors continue under their models, without coloured stamps.
    for cx,cy,_,_,kind in CAMPS:
        near=(abs(x-cx)<5)&(abs(y-cy)<5)
        r=np.hypot(x[near]-cx,y[near]-cy)+.16*brush[near]
        paving=mix(clay[near],stone[near],smooth((r-1.65)*1.2))
        floor[near]=mix(floor[near],paving,smooth((4.18-r)/1.2)*.76)
    margin=np.hypot(u-92,v)-WALL
    plaza=smooth((1.42-margin+.15*grit+.26*brush)/1.82)*smooth((1.86-d)*1.42)
    plaza=np.maximum(plaza,smooth((9.2-np.hypot(u-SPAWN,v))*.6))
    inner=plaza>0
    if inner.any():
        floor[inner]=mix(floor[inner],court(x[inner],y[inner],grit[inner]),plaza[inner])
    light=1+cloud*.064+brush*.065+grit*.034
    shadow=smooth((d+1.34)/2.12)
    floor*=light[:,None]*(1-shadow[:,None]*np.array([.63,.49,.36],dtype='f'))
    for tx,ty in TOWERS+INHIBITORS:
        near=(abs(x-tx)<4)&(abs(y-ty)<4)
        r=np.hypot(x[near]-tx-.24,y[near]-ty+.18)
        floor[near]*=(1-.52*smooth((3.02-r)*.78))[:,None]
    return floor


def bake():
    atlas=np.zeros((size,size,3),dtype='uint8')
    fields=[rng.normal(0,1,(k+1,k+1)).astype('f') for k in (41,175,1420)]
    for start in range(0,size,128):
        y,x=np.mgrid[start:start+128,:size].astype('f')
        x=(x+.5)/ppm-128
        y=128-(y+.5)/ppm
        keep=abs(x)+abs(y)<128.8
        x,y=x[keep],y[keep]
        a,b=np.minimum(255.999,x+128),np.minimum(255.999,y+128)
        inputs=[sample(field,a*4,b*4) for field in (gap,wet)]
        inputs.extend(sample(f,a*((len(f)-1)/256),b*((len(f)-1)/256)) for f in fields)
        atlas[start:start+128][keep]=np.clip(ground(x,y,*inputs),0,255)
    save('Vale',atlas)


bake()
