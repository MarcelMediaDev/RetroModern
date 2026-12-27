# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/presenter.py
#  Description: Build the articulated studio presenter, her microphone and the hand-wired Payday control.
# ======================================================================================================================

"""Run in background Blender. Local coordinates use metres, Y up, and +Z towards the lens."""
from math import sin, cos, tau, pi
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.dont_write_bytecode = True
ART = Path(__file__).resolve().parent
sys.path.insert(0, str(ART))
import export
import presenter_body
import presenter_face

SKIN = (.58,.235,.113)
GOLD = (1,.58,.092)
RED = (.93,.018,.013)
INK = (.013,.008,.016)


def props(parts):
    def loft(rows, colour, n=14, axis=1, power=1):
        vs,fs = parts[part]
        def signed(v):
            return abs(v)**power*(1 if v>0 else -1)

        def point(row,i):
            x,y,z,w,d = row
            u,v = signed(cos(tau*i/n)), signed(sin(tau*i/n))
            return Vector((x+w*u,y,z-d*v) if axis==1 else (x+w*u,y+d*v,z))

        def tri(a,b,c):
            normal = (b-a).cross(c-a)
            if normal.length_squared<1e-19:
                return
            normal.normalize()
            light = .72 + .25*normal.x+.28*normal.z+.08*normal.y
            spec = max(0,normal.dot(Vector((-.56,.2,.80))))**16
            rgb = tuple(min(1,k*max(.31,light)+spec*(.37 if colour==GOLD else .046)) for k in colour)
            for pt in (a,b,c):
                key = tuple(pt)+tuple(normal)+rgb+(.5,.5)
                fs.append(vs.setdefault(key,len(vs)))

        for i in range(n):
            for low,high in zip(rows,rows[1:]):
                a,b,c,d = point(low,i),point(low,i+1),point(high,i+1),point(high,i)
                tri(a,b,c)
                tri(c,d,a)
            tri(Vector(rows[0][:3]),point(rows[0],i+1),point(rows[0],i))
            tri(Vector(rows[-1][:3]),point(rows[-1],i),point(rows[-1],i+1))

    def oval(x,y,z,w,h,d,colour=SKIN):
        loft([(x,y+h*sin(a),z,w*cos(a),d*cos(a)) for a in (i*pi/8 for i in range(-4,5))],colour)

    def cylinder(x,y,z1,z2,r,c):
        loft([(x,y,z1,r*.88,r*.88),(x,y,z1+.002,r,r),(x,y,z2-.002,r,r),
              (x,y,z2,.91*r,.91*r)],c,24,2)

    # The open palm follows a peg. The other three poses wrap fingers around props.
    for part in ('Free','MicR','MicL','Remote'):
        parts[part] = ({},[])
        hand = 1 if part in ('Remote','MicR') else -1
        open_hand = part=='Free'
        key = part=='Remote'
        loft([(0,-.099,0,.017,.036),(-.008*hand,-.072,0,.024,.048),
              (0,-.033,.002,.026,.038),(0,0,0,.028,.031),(0,.031,0,.03,.033)],SKIN)
        for i,length in enumerate((.064,.082,.09,.082)):
            z = (i-1.5)*.021
            x = -.012*hand
            if open_hand:
                loft([(.023,-.097-length,z*1.18,.006,.006),
                      (.015,-.080-length,z*1.18,.009,.009),(-x,-.117,z,.011,.010),
                      (0,-.071,z,.012,.011)],SKIN,10)
            else:
                loft([(.032*hand,-.119,z,.009,.007),(.01*hand,-.117,z,.016,.011),
                      (x,-.101,z,.015,.011),(x,-.071,z,.012,.012)],SKIN,10)
                if not key:
                    oval(.048*hand,-.092,z,.012,.031,.011)
        if not key:
            oval(.029*hand,-.064,.023,.016,.045,.017)
        if part.startswith('Mic'):
            x,y = .021*hand,-.084
            cylinder(x,y,-.11,.135,.021,INK)
            cylinder(x,y,-.085,.116,.022,GOLD)
            for z in (-.1,.086,.11):
                cylinder(x,y,z,z+.012,.025,INK)
            oval(x,y,.148,.042,.042,.052,(.043,.025,.03))
            cylinder(x,y,.14,.151,.043,GOLD)
            for i in range(7):
                z=.155+i*.005
                r=.042*(1-((z-.148)/.052)**2)**.5
                cylinder(x,y,z,z+.003,r,(.114,.079,.062))
        if key:
            # Canary enamel body, chrome shoulder, inset switch and rubber cable gland.
            for y,h,w,d,c in [(-.10,.091,.045,.041,GOLD),(-.10,.084,.047,.042,(1,.54,.026)),
                              (-.18,.009,.05,.044,INK),(-.195,.014,.016,.015,INK)]:
                loft([(.021,y-h,0,w*.88,d*.85),(.021,y-h+.005,0,w,d),
                      (.021,y+h-.005,0,w,d),(.021,y+h,0,w*.88,d*.85)],c,20,1,.34)
            cylinder(.02,-.132,.038,.05,.036,INK)
            cylinder(.02,-.132,.049,.054,.032,GOLD)
            for i in range(4):
                oval(.067,-.082,(i-1.5)*.02,.012,.033,.010)
    part = 'Switch'
    parts[part] = ({},[])
    cylinder(.02,-.132,.043,.069,.028,RED)
    oval(.02,-.132,.068,.028,.028,.008,RED)
    part = 'Thumb'
    parts[part] = ({},[])
    loft([(.021,-.142,.089,.01,.01),(.014,-.122,.089,.016,.015),(-.006,-.079,.078,.016,.015),
          (-.012,-.055,.052,.02,.024),(-.012,-.03,.025,.016,.018)],SKIN)
    oval(.018,-.127,.102,.01,.014,.003,(.64,.05,.08))
    part = 'Lead'
    parts[part] = ({},[])
    loft([(0,-.01,0,.005,.005),(0,1.01,0,.005,.005)],(.039,.017,.009),8)
    part = 'Signal'
    parts[part] = ({},[])
    cylinder(.021,-.036,.041,.046,.012,(1,.87,.21))


def footprint(x,z,yaw):
    # Follow studio_surfaces' Sweep UVs. Dim the exact piece of porcelain under
    # each planted shoe without losing the painted inlays through the soft edge.
    from math import radians,exp
    a=radians(yaw)
    vs,fs={},[]
    for j in range(41):
        for i in range(47):
            u,v=(i-23)*.023,(j-20)*.023
            gain=1-.47*exp(-((u/.33)**2+((v+.025)/.205)**2))
            for side in (-1,1):
                foot=.162*side
                fore=.052 if side<0 else -.032
                gain*=1-.90*exp(-(((u-foot-.012*side)/.081)**2+((v-fore-.048)/.155)**2))
            edge=min(1,min(j,40-j,i,46-i)/4.)
            gain=.92*(1-edge*(1-gain))
            xx=x+u*cos(a)+v*sin(a)
            zz=z+v*cos(a)-u*sin(a)
            k=len(vs)
            vs[(xx,.002,zz,0,1,0,gain,gain,gain,(xx+7.5)/15.3,1-(3.7-zz)/9.9)]=k
            if i and j:
                fs.extend([k-48,k-1,k,k,k-47,k-48])
    return vs,fs


if __name__ == '__main__':
    assert bpy.app.background
    parts = {}
    presenter_face.build(parts)
    presenter_body.build(parts)
    props(parts)
    # Namespace the parts because the wheel exporter keys meshes by local name.
    export.MODEL = ART.parents[4]/'Build/CrazyWheelStudioPreview/Presenter/Presenter.glb'
    export.write_model({'Host'+k:v for k,v in parts.items()},None)
    export.MODEL = export.MODEL.with_name('StudioMarks.glb')
    export.write_model({'MasterMark':footprint(-1.55,.46,27),'FloorMark':footprint(-2.34,1.06,-31)},None)
    for name,(verts,indices) in parts.items():
        print(name,len(verts),len(indices)//3)

