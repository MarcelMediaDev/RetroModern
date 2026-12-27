# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/host_portrait.py
#  Description: Fit a seam-backed portrait, closed lashes, swept hair and a tied ribbon to the presenter.
# ======================================================================================================================

"""Sculpt in millimetres. Convert the head and hair from collar coordinates to a pivot below the ear."""
from math import cos, sin, pi, tau, exp, sqrt
from mathutils import Vector
from host_swatches import uv
from host_tailor import shell


def neckline(parts):
    # Under the shirt, wide into the clavicle and trapezius, then up into the jaw.
    shell(parts['Jacket'],'skin',[(.42,0,-.012,.084,.071),(.455,0,-.008,.069,.063),
        (.486,0,-.004,.051,.051),(.51,0,-.003,.046,.047),(.54,0,0,.044,.045),
        (.564,0,.005,.046,.048),(.59,0,.009,.05,.05),(.611,0,.009,.052,.05)],16)

# Cross-sections through chin, jaw, cheekbones, brow and cranium in mm.
# The final column registers each loop to a landmark on the painted face.
bands=[
    (61,10,74,56,611),(65,25,80,25,598),(75,40,84,-12,570),
    (90,52,84,-41,520),(103,57,88,-52,486),(113,61,87,-59,452),
    (121,65,86,-66,425),(129,68,87,-73,401),(135,70,88,-79,382),
    (144,72,89,-84,353),(157,75,88,-86,309),(168,76,86,-87,275),
    (180,76,85,-88,241),(191,76,89,-87,205),(208,76,89,-83,149),
    (225,73,86,-78,96),(239,68,81,-73,57),(255,56,67,-63,30),
    (272,36,43,-47,19),(280,12,14,-21,12)]
angles=[0,.095,.184,.275,.42,.59,.79,1.01,1.28,pi/2,1.94,2.4,2.81,pi]
angles=[-x for x in reversed(angles[1:])]+angles
origin=104
white=(1.,1.,1.)

def v3(x,y,z):
    return Vector((x*.001,(y-origin)*.001,z*.001))


def grid(cell,rows,closed=False):
    vs,tri=cell
    last=len(rows)-1
    n=len(rows[0])-1
    ids=[]
    for j,row in enumerate(rows):
        line=[]
        for i,(v,tex,tint) in enumerate(row):
            a=row[i-1 if i or not closed else n-1][0] if i or closed else v
            b=row[i+1 if i<n else (1 if closed else n)][0]
            dv=rows[min(last,j+1)][i][0]-rows[max(0,j-1)][i][0]
            normal=(b-a).cross(dv).normalized()
            key=tuple(v)+tuple(normal)+tint+tex
            line.append(vs.setdefault(key,len(vs)))
        ids.append(line)
    for lo,hi in zip(ids,ids[1:]):
        for i in range(n):
            tri.extend((lo[i],lo[i+1],hi[i+1],lo[i],hi[i+1],hi[i]))


def facepoint(band,a):
    y,w,f,b,pixel=band
    x=w*sin(a)
    z=(f+b)*.5+(f-b)*.5*cos(a)
    u=abs(x)
    # Bridge, alar plane, upper lip, infraorbital hollow and cheek.
    def hill(s,t):
        return exp(-s*s-t*t)
    if abs(a)<1.5:
        z+=12*hill(x/10,(y-148)/27)+14*hill(x/11,(y-131)/8)+7*hill((u-12)/8,(y-127)/6)
        z+=5*hill(x/24,(y-105)/11)-3*hill((u-32)/19,(y-168)/12)+6*hill((u-43)/20,(y-147)/16)
    # A cylindrical seam follows the hidden occipital line. Expand temple UVs
    # gradually to leave enough frontal texels for eyes, dimples and lips.
    d=abs(a)
    px=3.29*min(.97*w*d,57)+max(0,d-57/(.97*w))*141
    if d>1.28:
        px=max(px,288+(d-1.28)*156)
    if y<139:
        # Keep the chin and lower jaw in skin even past the ear meridian.
        limit=105+min(1,max(0,(y-61)/39))*164
        edge=limit/1.7
        if d<1.83:
            px=min(px,edge+(limit-edge)*d/1.83)
        else:
            px=limit+(d-1.83)*260
    px=min(px,610)
    return v3(x,y,z+7),((626+(-px if a<0 else px))/1254,pixel/1254),white


def strand(cell,pts,cloth,n=7,rect=(0,0,1,1),depth=1):
    rows=[]
    prev=None
    for j,(x,y,z,r) in enumerate(pts):
        vec=Vector(pts[min(j+1,len(pts)-1)][:3])-Vector(pts[max(0,j-1)][:3])
        axis=vec.normalized()
        if prev is None:
            prev=Vector((0,0,1)) if abs(axis.z)<.93 else Vector((1,0,0))
        s=axis.cross(prev).normalized()
        prev=s.cross(axis).normalized()
        u,v,w,h=rect
        row=[]
        for k in range(n+1):
            theta=tau*k/n
            q=Vector((x,y,z))+r*(prev*(depth*cos(theta))+s*sin(theta))
            row.append((v3(*q),uv(cloth,u+w*k/n,v+h*j/(len(pts)-1)),white))
        rows.append(row)
    grid(cell,rows,True)


def build(parts):
    neckline(parts)
    neck,faces=parts['Jacket']
    # Soft under-chin occlusion baked into the exposed skin rings.
    for n,k in list(neck.items()):
        if n[1]>.477 and n[9]<.5 and n[10]>.755:
            gain=1-.34*min(1,(n[1]-.477)/.086)
            neck[n[:6]+(gain,gain,gain)+n[9:]]=neck.pop(n)
    # Preserve explicit vertex indices after changing the tint.
    parts['Jacket']=(dict(sorted(neck.items(),key=lambda item:item[1])),faces)
    head=parts['Head']=({},[])
    grid(head,[[facepoint(row,a) for a in angles] for row in bands],True)
    for sign in (-1,1):
        # Ear concha and a narrow open gold sleeper.
        def curl(points,cloth='hair',**kw):
            strand(head,[(sign*x,y,z,r) for x,y,z,r in points],cloth,**kw)
        curl([(72,119,3,2),(75,127,4,9),(77,147,2,12),(78,161,0,9),(74,168,-2,1)],'skin',n=9,depth=1.26)
        curl([(77,128,9,1),(80,134,10,3),(81,153,10,3.4),(79,162,5,3.1),
              (79,160,-3,3),(79,146,-6,2),(76,142,-2,1)],'skin',n=5)
        curl([(81+9*cos(tau*i/12),112+14*sin(tau*i/12),11,2.1) for i in range(13)],'gold',n=5)
        curl([(81,120,9,1),(81,125,10,4.8),(81,130,10,1)],'gold')
    # Dark swept hairline, deepening behind the ear. Move the crown back
    # to allow space for the ribbon, and part the fringe just off centre.
    scalp=[]
    for j in range(-1,7):
        row=[]
        for i in range(29):
            a=(i/28-.5)*tau
            h=-.67+1.11*max(0,cos(a))**1.1+.14*min(0,cos(a))
            t=h+(1.565-h)*max(0,j)/6
            r=cos(t)*(1+.031*cos(10*a))*(.79 if j<0 else 1)
            row.append((v3(85*r*sin(a),180+114*sin(t),-6+103*r*cos(a)),
                       uv('hair',i/28,(j+1)/7),white))
        scalp.append(row)
    grid(head,scalp,True)
    strand(head,[(20,223,78,4),(6,242,84,12),(-21,245,81,15),(-45,229,70,17),
                 (-63,215,58,12),(-75,196,48,9),(-76,181,49,6),(-71,167,57,5),
                 (-72,154,57,4),(-83,143,53,3),(-85,131,49,2),(-74,121,46,.5)],'hair',9)
    strand(head,[(4,233,79,5),(23,237,84,12),(46,223,71,14),(64,208,57,11),
                 (72,193,39,6),(72,171,26,3),(65,156,34,1)],'hair')
    for s in (-1,1):
        strand(head,[(s*81,180,-8,3),(s*84,213,-10,5),(s*73,246,-12,6),
                     (s*55,269,-14,6),(s*31,289,-13,6),(0,294,-14,6)],'gold')
        strand(head,[(0,296,-8,5),(s*15,309,-6,9),(s*29,315,-7,11),(s*36,307,-7,9),
                     (s*30,298,-6,8),(s*15,296,-5,6),(0,296,-4,4)],'gold',8)
    strand(head,[(0,286,-5,3),(0,298,-5,11),(0,309,-5,2)],'gold')
    pony=parts['Pony']=({},[])
    for k in range(-2,3):
        pts=[]
        for j,(y,z,w) in enumerate(((275,-52,9),(298,-84,24),(301,-111,25),(281,-133,28),
                      (249,-144,26),(217,-146,24),(186,-162,24),(148,-165,23),
                      (112,-153,21),(80,-161,20),(58,-168,17),(31,-158,11),(16,-145,1))):
            x=k*w*min(1.13,.46+.12*j)+sin(j*1.7+k*.47)*j*1.65
            pts.append((x,y+abs(k)*(min(j,9)*2-7),z+abs(k)*6+12*sin(j*1.4+k*2),w))
        strand(pony,pts,'hair',8,(.12*(k+2),0,.51,1))
    # A blink covers the painted eyes with a fitted skin patch and a closed lash.
    lids=parts['Eyes']=({},[])
    for sign in (-1,1):
        rows=[]
        lash=[]
        for j in range(6):
            row=[]
            for i in range(7):
                t=(i-3)/3
                a=.466*sign+.305*t
                y=167+[-18,-9,-5,-2,7,20][j]*(1-.67*abs(t)**3)+4*t*sign
                b,c=next((b,c) for b,c in zip(bands,bands[1:]) if b[0]<=y<=c[0])
                p=facepoint([k+(v-k)*(y-b[0])/(c[0]-b[0]) for k,v in zip(b,c)],a)[0]
                p.z+=.003
                row.append((p,uv('skin',.3+i*.05,.35+j*.05),(.79,.63,.54)))
                if j==2:lash.append((p.x*1000,p.y*1000+origin,p.z*1000+1.7,1.8))
            rows.append(row)
        grid(lids,rows)
        strand(lids,lash,'black',5)

