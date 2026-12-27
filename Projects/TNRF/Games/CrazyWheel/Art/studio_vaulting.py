# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_vaulting.py
#  Description: Carry the pleated velvet, rolled brass and lamp strings continuously over the stage.
# ======================================================================================================================

from math import ceil, cos, hypot, pi, sin, sqrt, tau
import bpy
from mathutils import Vector
from study import enamel
from studio_scenery import box, lathe

CX, CY = -.07, 3.175
RUN, ROLL, SOFFIT = 2.82, .25, 4.45
STEP = .37
CORNICE = 12
CROWN = 18
COVE = .10 + STEP*CORNICE
TOP = .10 + STEP*CROWN


def surface(u, j, depth=0):
    # Unroll the three sides clockwise from the west jamb. The fourth
    # quarter is the ceiling above the camera opening. Let the seam move
    # across the back as it climbs instead of cutting the set in half.
    t = j/CROWN
    phase = (u-1.5)*pi
    wave = (1.04*sin(phase+.94-2.18*t)+.24*sin(2*phase+.4+t))
    falloff = min(1, max(0, min(u,3-u)*2.3))
    h = .10+STEP*j+wave*sin(pi*t)*falloff*falloff*(3-2*falloff)
    a = (u-1.5)*pi/2+.118*sin(h*1.52)*sin(pi*min(u,3)/3)**2
    x,y = sin(a),cos(a)
    m = max(abs(x),abs(y))
    r = RUN/m
    # Circular fillets between the flat walls avoid an acute mitre
    # through the brass channels behind the two large cabinets.
    corner = .37
    if y>0 and min(abs(x),abs(y))*r>RUN-corner:
        d=(RUN-corner)*(abs(x)+abs(y))
        r=d+sqrt(max(0,d*d-2*(RUN-corner)**2+corner**2))
    wall = SOFFIT-ROLL
    if h<=wall:
        z,d,offset=h,0,depth
    elif h<COVE:
        b=(h-wall)/(COVE-wall)*pi/2
        z=wall+(ROLL-depth)*sin(b)
        d,offset=ROLL*(1-cos(b)),depth*cos(b)
    else:
        z=SOFFIT-depth
        d,offset=ROLL,0
    reach = r*(1-(d+offset)/RUN)
    if h>COVE:
        reach += (.62-reach)*(h-COVE)/(TOP-COVE)
    return Vector((CX+x*reach,CY+y*reach,z))


def ribbon(group, label, material, rows, trim):
    n=len(rows[0])
    steps=len(rows)-1
    points=[p for row in rows for p in row]
    length=[0.]
    for a,b in zip(rows,rows[1:]):
        length.append(length[-1]+(b[n//2]-a[n//2]).length)
    repeats=max(1,round(length[-1]/(1.56 if trim.startswith('cloth') else 2.4)))
    # Each joint of a mirrored repeat lands on a vertex row.
    cadence=[0]
    for i in range(1,repeats):
        cadence.append(min(range(steps+1),key=lambda j:abs(length[j]-length[-1]*i/repeats)))
    cadence.append(steps)
    coords=[]
    for k,(p,q) in enumerate(zip(cadence,cadence[1:])):
        for s in range(p,q):
            t=(length[s]-length[p])/(length[q]-length[p])
            coords.append(1-t if k%2 else t)
    coords.append(float(repeats%2))
    faces=[]
    for i in range(steps):
        for j in range(n-1):
            v=i*n+j
            faces.append((v,v+n,v+n+1,v+1))
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(points,[],faces)
    mesh.update()
    for poly in mesh.polygons:
        poly.use_smooth=True
    layer=mesh.uv_layers.new(name="StudioUV")
    for i,loop in enumerate(mesh.loops):
        s,j=divmod(loop.vertex_index,n)
        layer.uv[i].vector=(length[s]/length[-1],j/(n-1))
    layer=mesh.uv_layers.new(name="Ribbon")
    for i,loop in enumerate(mesh.loops):
        s,j=divmod(loop.vertex_index,n)
        layer.uv[i].vector=(coords[s],j/(n-1))
    mesh.materials.append(material)
    obj=bpy.data.objects.new(label,mesh)
    obj["tailor"]=trim
    group.objects.link(obj)


def rail(group,label,rows,gold,pearls):
    # Sweep the same section in metres along every path, even when a
    # channel runs diagonally over the roll or around a plan corner.
    profile=((- .024,-.006),(-.024,.011),(-.018,.019),(-.010,.022),
             (.010,.022),(.018,.019),(.024,.011),(.024,-.006))
    strips=[]
    distance=[0.]
    for i,(p,n) in enumerate(rows):
        along=rows[min(i+1,len(rows)-1)][0]-rows[max(0,i-1)][0]
        across=n.cross(along).normalized()
        strips.append([p+across*w+n*d for w,d in profile])
        if i:
            distance.append(distance[-1]+(p-rows[i-1][0]).length)
    ribbon(group,label,gold,strips,"metal")
    count=max(1,round(distance[-1]/.201))
    i=1
    for j in range(count):
        length=distance[-1]*(j+.5)/count
        while distance[i]<length:
            i+=1
        t=(length-distance[i-1])/(distance[i]-distance[i-1])
        p,n=rows[i-1]
        q,m=rows[i]
        normal=n.lerp(m,t).normalized()
        centre=p.lerp(q,t)+normal*.021
        east=normal.orthogonal().normalized()
        up=normal.cross(east)
        verts,faces=pearls
        v=len(verts)
        for k in range(8):
            a=tau*k/8
            verts.append(centre+.0135*(east*cos(a)+up*sin(a)))
        verts.append(centre+normal*.012)
        faces.extend((v+k,v+(k+1)%8,v+8) for k in range(8))


def lightbank(group,bank):
    name="House | Pearl lenses"
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(bank[0],[],bank[1])
    mesh.materials.append(bpy.data.materials["Set | Warm pearls"])
    mesh.update()
    group.objects.link(bpy.data.objects.new(name,mesh))


def build(scene):
    parts={c.name.split()[0]:c for c in scene.collection.children}
    walls,loft=parts["03"],parts["08b"]
    for ob in list(walls.objects):
        if ob.name.startswith(("Emerald |","Raspberry |","Studio | Foot rail")) or (ob.parent and ob.parent.name.startswith("Scallops |")):
            bpy.data.objects.remove(ob,do_unlink=True)
    for ob in list(loft.objects):
        if ob.name.startswith("Ceiling |"):
            bpy.data.objects.remove(ob,do_unlink=True)
    gold=bpy.data.materials["Set | Polished champagne"]
    opal=bpy.data.materials["Set | Apron strip"]
    cloth=[enamel("House | "+name,c,.08,.56,.35) for name,c in (
        ("Jade","038057"),("Pine","013A30"),("Cassis","B20955"),("Merlot","510B2F"))]
    lights={loft:([],[]),walls:([],[])}
    for i in range(CROWN+1):
        group=loft if i>=CORNICE else walls
        # Keep the same meridians on both sides of every join.
        for a,b,k in ((0,1.5,0),(1.5,3,2),(3,3.5,2),(3.5,4,0)):
            if a>=3 and i<CORNICE:
                continue
            us=[a+s/64 for s in range(round((b-a)*64)+1)]
            key="Drape | %02d %s"%(i,a)
            if i<CROWN:
                rows=[[surface(u,i+t,d) for t,d in
                       ((0,0),(.17,.006),(.38,.012),(.62,.013),(.83,.006),(1,0))] for u in us]
                texture=k+i%2
                ribbon(group,key,cloth[texture],rows,"cloth"+str(texture))
            path=[]
            for j,u in enumerate(us):
                point=surface(u,i,.005)
                normal=(surface(u,i,.015)-point).normalized()
                path.append((point,normal))
            rail(group,key+" welt",path,gold,lights[group])
    # Sill and the rear joining tape follow the same folded surface.
    us=[i/64 for i in range(193)]
    ribbon(walls,"House | Lit skirting",opal,
           [[Vector((*surface(u,0,.024).xy,z)) for z in (0,.1)] for u in us],"pearl")
    for group,j0,j1 in ((walls,0,CORNICE),(loft,CORNICE,CROWN)):
        path=[]
        for j in range((j1-j0)*8+1):
            t=j0+j/8
            p=surface(1.5,t,.032)
            path.append((p,(surface(1.5,t,.042)-p).normalized()))
        rail(group,"House | Back join",path,gold,lights[group])

    # A shallow concentric lantern closes the innermost course.
    lathe(loft,gold,"House | Crown",(CX,CY,0),
          [(.42,4.322),(.48,4.323),(.5,4.356),(.55,4.366),(.63,4.414),(.64,4.45)],n=72)
    lathe(loft,opal,"House | Frosted lens",(CX,CY,0),
          [(.21,4.282),(.34,4.298),(.431,4.329)],n=72)

    # Over the two forward wings a broad fan meets the coving along
    # the brass lintel. This part vanishes with the other high-shot flats.
    near,far=-3.55,CY-RUN+ROLL
    box(loft,cloth[1],"House | Forward deck",-7.28,2.78,near,far,4.456,4.5)
    for left,right,materials in ((-7.28,-2.92,(2,3)),(-2.92,2.78,(0,1))):
        def station(i,t,d):
            v=i/12
            x=left+(right-left)*v+.43*sin(pi*v)*sin(pi*t)
            return Vector((x,near+t*(far-near),SOFFIT-d))
        for j in range(13):
            path=[(station(j,q/40,.005),Vector((0,0,-1))) for q in range(41)]
            rail(loft,"House | Fan rail",path,gold,lights[loft])
            if j<12:
                rows=[[station(j+t,q/40,d) for t,d in ((0,0),(.2,.006),(.5,.013),(.8,.006),(1,0))]
                      for q in range(41)]
                k=materials[j%2]
                ribbon(loft,"House | Fan",cloth[k],rows,"cloth"+str(k))
    box(loft,gold,"House | Pelmet",-7.28,2.78,far-.07,far+.04,4.37,4.46,.023)
    for group,bank in lights.items():
        lightbank(group,bank)
