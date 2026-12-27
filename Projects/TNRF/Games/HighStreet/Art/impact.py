# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/impact.py
#  Description: Build tapered painted attack trails, hot metal sparks and stamped last-hit tokens for the lane pools.
# ======================================================================================================================

from collections import defaultdict
from math import cos, sin, pi, tau
from pathlib import Path
import runpy
import json

tools = runpy.run_path(str(Path(__file__).with_name("packed.py")))
guid, save = tools["guid"], tools["save"]
counts = {"Cut": 5, "Crown": 6, "Shilling": 15, "Chip": 10, "Gilt": 6, "BlastWave": 5, "Aftershock": 1}
for team in ("Teal", "Red"):
    # Separate from Warder lights, wakes and embers even during a stacked wave.
    counts[team+"VolleyAura"]=18
    counts[team+"VolleyEmber"]=36
    counts[team+"VolleyWake"]=24
    counts[team+"Bolt"] = 14
    counts[team+"Shot"] = 5
    for part,capacity in (("Lance",5),("Seal",6),("Wake",24),("Ember",60),("Aura",10),("Light",2)):
        counts[team+part]=capacity
    counts[team+"Sparks"] = 12
white, gold, copper = "fff6c9", "ffbf1b", "e84d0a"
teams = {"Teal": ("53efff", "07acff", "3849bb"), "Red": ("ff9e56", "ff3c21", "bf1849")}


def polar(a, r, h=0):
    return cos(a)*r, h, sin(a)*r


def face(cell, pts, *colors):
    # Debris uses the arena pigment. Hot trails and tokens sample one fixed UV
    # on the existing self-lit display surface so their colour survives a spin.
    verts, idx = cell
    for i in range(1, len(pts)-1):
        for j in (0, i, i+1):
            rgb = tuple((c/255)**2.2 for c in bytes.fromhex(colors[j % len(colors)]))
            v = (*pts[j], 0, 1, 0, *rgb, .50, .50)
            idx.append(verts.setdefault(v, len(verts)))


def spark(cell, a, start, end, width, h, tip, base):
    radius = .32*start+.68*end
    x, y, z = polar(a, radius, h)
    dx, dz = -sin(a)*width, cos(a)*width
    face(cell, [polar(a,start,h*.48), (x+dx,y,z+dz), polar(a,end,h), (x-dx,y,z-dz)],
         base,tip,white,tip)


def ribbon(cell, angle, arc, radius, width, h, edge, inner):
    n = max(5, int(arc*12))
    prev = None
    for i in range(n+1):
        t = i/n
        w = width*(.015+sin(t*pi)**.78)
        a = angle+arc*t
        row = (polar(a,radius,h), polar(a,radius-.24*w,h+.025), polar(a,radius-w,h))
        if prev:
            for j, pair in enumerate(((edge,white),(white,inner))):
                face(cell,[prev[j],row[j],row[j+1],prev[j+1]],pair[0],pair[0],pair[1],pair[1])
        prev = row


def volley(cells,team,colors):
    # Radially masked crossed sheets. Anchor the bright end at the head.
    tint="32caff" if team=="Teal" else "ff632c"
    halo(cells[team+"VolleyAura"],tint)
    glow=tuple((c/255)**2.2*.58 for c in bytes.fromhex(tint))
    for name,width in (("VolleyWake",.23),("VolleyEmber",.105)):
        verts,idx=cells[team+name]
        for a in (0,pi/2):
            for u,v in ((0,0),(1,0),(1,1),(0,0),(1,1),(0,1)):
                w=width*(2*u-1)*(.28+.72*v)
                rgb=glow if name=="VolleyWake" else (.95,.55,.18) if v else glow
                vertex=(w*cos(a),w*sin(a),v-1,0,1,0,*rgb,u,.85*v)
                idx.append(verts.setdefault(vertex,len(verts)))

def bolt(cell, colors, siege):
    light, hot, dark = colors
    # Short brass-ferruled crossbow quarrel and a round hot mortar shell.
    profile=([(-.28,.01,dark),(-.18,.18,hot),(-.06,.21,gold),(.04,.21,copper),
              (.05,.205,hot),(.16,.15,light),(.22,.01,white)] if siege else
             [(-.95,.012,dark),(-.28,.043,hot),(-.23,.052,gold),(-.2,.088,light),(.06,.003,white)])
    sides=8 if siege else 5
    for i in range(sides):
        a,b=tau*i/sides,tau*(i+1)/sides
        for (z,r,c),(end,w,d) in zip(profile,profile[1:]):
            face(cell,[(r*cos(a),r*sin(a),z),(r*cos(b),r*sin(b),z),
                       (w*cos(b),w*sin(b),end),(w*cos(a),w*sin(a),end)],c,c,d,d)


def shilling(cell):
    # A milled rim, a recessed face and a raised municipal crown, repeated on the reverse.
    for side in (-1,1):
        for i in range(12):
            a, b = tau*i/12, tau*(i+1)/12
            rim = white if i%6<3 else gold
            for r,h,s,k,c,d in [(1,0,1,.12,copper,gold),(1,.12,.87,.2,gold,rim),
                                (.87,.2,.74,.2,rim,gold),(.74,.2,.72,.16,copper,copper)]:
                face(cell,[polar(a,r,h*side),polar(b,r,h*side),polar(b,s,k*side),polar(a,s,k*side)],c,c,d,d)
            face(cell,[polar(a,.72,.16*side),polar(b,.72,.16*side),(0,.16*side,0)],"fb9d11",gold,gold)
        for i in (-1,0,1):
            face(cell,[(i*.32-.16,.21*side,.21),(i*.32+.16,.21*side,.21),
                       (i*.49,.21*side,-.52+.16*abs(i))],white)
        face(cell,[(x,.21*side,z) for x,z in [(-.43,.23),(.43,.23),(.39,.35),(-.39,.35)]],white)


def halo(cell, colour):
    # Camera-facing sheets. The shader shapes each UV island into a soft pool of light.
    verts,idx=cell
    rgb=tuple((c/255)**2.2 for c in bytes.fromhex(colour))
    for width,height,tint in ((1,1,rgb),(.88,.072,tuple(c*.56 for c in rgb)),(.23,.23,(.62,.56,.39))):
        for u,v in ((0,0),(1,0),(1,1),(0,0),(1,1),(0,1)):
            vertex=((2*u-1)*width,(2*v-1)*height,0,0,0,1,*tint,u,v)
            idx.append(verts.setdefault(vertex,len(verts)))


def salvo(cells,team,colors):
    # Shared by the Blender review scene and the runtime mesh pack.
    light,hot,dark=colors
    halo(cells[team+"Aura"],"0ac5ff" if team=="Teal" else "ff441a")
    core="fffef1"
    lance,seal,wake,ember=[cells[team+k] for k in ("Lance","Seal","Wake","Ember")]
    def axis(a,r,z):
        return cos(a)*r,sin(a)*r,z
    # Fluted spearhead with an incandescent spine.
    profile=[(-2.45,.004,dark),(-1.12,.095,hot),(-.56,.2,light),(-.16,.335,core),
             (.12,.31,core),(.43,.15,light),(.88,.002,core)]
    for i in range(10):
        a,b=tau*i/10,tau*(i+1)/10
        for (z,r,c),(v,s,d) in zip(profile,profile[1:]):
            face(lance,[axis(a,r,z),axis(b,r,z),axis(b,s,v),axis(a,s,v)],c,c,d,d)
    # Three swept vanes and their fine gold leading edges.
    for i in range(3):
        last=None
        for j in range(19):
            t=j/18
            a=i*tau/3+3.5*t
            z=-2.7+3*t
            r=.2+.31*sin(pi*t)
            w=.14*sin(pi*t)**.75
            row=[axis(a+q*w,r+q*w*.68,z) for q in (-1,0,1)]
            if last:
                face(lance,[last[0],row[0],row[1],last[1]],dark,hot,light,light)
                face(lance,[last[1],row[1],row[2],last[2]],core,core,gold,hot)
            last=row
    # A stretched diamond leaves a separate trace along the travelled arc.
    for i in range(6):
        a,b=tau*i/6,tau*(i+1)/6
        face(wake,[(0,0,-1),axis(a,.13,-.22),(0,0,.12),axis(b,.13,-.22)],dark,hot,light,hot)
    for i in range(6):
        a=i*tau/6
        ribbon(seal,a,.93,1,.112,.01,hot,light)
        ribbon(seal,a+.13,.63,.78,.032,.03,gold,core)
        spark(seal,a,.55,1.29 if i%3==0 else 1.1,.084,.06,core,gold)
    # A single hot point stretched along the velocity of each particle.
    for i in range(5):
        a,b=tau*i/5,tau*(i+1)/5
        face(ember,[(0,0,-1),axis(a,.085,-.14),(0,0,.06),axis(b,.085,-.14)],hot,light,core,core)


pigments={"Ice":"23ccff","Fire":"ff4426","Honey":"ffb426","Ivy":"52ef81",
          "Lilac":"b479ff","Rose":"ff4f93","Foam":"91ffee"}
crests={"binlid":"Honey","forklift":"Fire","hedge":"Ivy","badger":"Rose","kettle":"Foam",
        "pylon":"Ice","warden":"Honey","dart":"Fire","lollipop":"Ivy","seer":"Lilac"}
for hue in pigments:
    for suffix,n in (("Bloom",14),("Fleck",28),("Wave",5),("Stroke",7)):
        counts[hue+suffix]=n
for name in crests:
    counts[name+"Mark"]=6
counts.update(TealTell=12,RedTell=12,Perimeter=24,Chain=6,ArcFlash=8,Comet=5,Beacon=1)


def combat(cells):
    for hue,colour in pigments.items():
        halo(cells[hue+"Bloom"],colour)
        for i in range(4):
            a,b=tau*i/4,tau*(i+1)/4
            face(cells[hue+"Fleck"],[(0,0,-1),(.09*cos(a),.09*sin(a),-.18),(0,0,.1),
                       (.09*cos(b),.09*sin(b),-.18)],colour,colour,white,white)
            ribbon(cells[hue+"Wave"],a,1.49,1,.095,.01,colour,white)
        ribbon(cells[hue+"Stroke"],-1.32,2.64,1,.21,.02,colour,white)
        ribbon(cells[hue+"Stroke"],-.8,1.9,.84,.046,.01,white,colour)
    for i in range(12):
        ribbon(cells["Perimeter"],i*tau/12,.52,1,.035,0,gold,white)
    for team,(light,hot,_) in teams.items():
        for i in range(8):
            ribbon(cells[team+"Tell"],i*tau/8,.69,1,.074,0,hot,light)
            spark(cells[team+"Tell"],i*tau/8,.78,1,.045,.01,white,hot)
    # Each silhouette is drawn in XZ, facing down local +Z.
    for name,hue in crests.items():
        c=cells[name+"Mark"]
        ink=pigments[hue]
        def stroke(x,z,u,v,w=.06,col=ink):
            k=w/max(.001,((u-x)**2+(v-z)**2)**.5)
            a,b=(v-z)*k,(x-u)*k
            face(c,[(x-a,0,z-b),(u-a,0,v-b),(u+a,0,v+b),(x+a,0,z+b)],col,white,col,col)
        for sign in (-1,1):
            if name=="binlid":
                stroke(0,-1,0,.05,.055)
                stroke(0,.05,.47*sign,.51)
                stroke(.47*sign,.51,.28*sign,.96,.075)
                stroke(.28*sign,.96,.18*sign,.69,.046,white)
            elif name=="forklift":
                stroke(.68*sign,-.83,.68*sign,.9,.12)
                for j in range(3):
                    z=.5*j-.65
                    stroke(.51*sign,z,0,z+.32,.068,gold)
            elif name=="hedge":
                for j in range(6):
                    a=j*pi/6+(pi if sign<0 else 0)
                    ribbon(c,a,.48,1,.16,.02,ink,white)
                    spark(c,a+.23,.49,.91,.125,.14,ink,white)
            elif name=="badger":
                for j in range(3):
                    ribbon(c,-.85+j*.13+(pi if sign<0 else 0),1.6,1-j*.23,.124,.04*j,ink,white)
            elif name=="kettle":
                for j in range(16):
                    a=j*pi/16
                    stroke(sign*.56*sin(a)**1.6,-.76*cos(a),sign*.56*abs(sin(a+pi/16))**1.6,-.76*cos(a+pi/16),.043)
                ribbon(c,sign*pi/2,.94,.36,.08,.08,white,ink)
            elif name=="pylon":
                stroke(0,sign,.47*sign,-.12*sign,.104)
                stroke(.47*sign,-.12*sign,-.18*sign,.05*sign,.09,white)
            elif name=="warden":
                ribbon(c,pi/2 if sign<0 else -pi/2,pi,1,.135,.02,gold,ink)
                stroke(.68*sign,-.53,.68*sign,.53,.13)
                for end in (-.53,.53): stroke(.68*sign,end,.33*sign,end,.1)
            elif name=="dart":
                stroke(0,-.91,0,1,.041,white)
                for h in (0,1):
                    face(c,[(0,0,-.25),(.31*sign*h,.31*sign*(1-h),-1),(0,0,-.79)],white,ink,gold)
                stroke(.115*sign,.38,0,1,.055)
            elif name=="lollipop":
                stroke(0,-.94,0,.32,.05,gold)
                for j in range(2):
                    k=sign*j*.38
                    stroke(k,.2,k,.96-.15*j,.055)
                    if j: stroke(0,.2,k,.2,.06)
                    stroke(k,.42,k+.17*sign,.57,.044,ink)
            elif name=="seer":
                stroke(sign*.52,-.76,sign*.52,.76,.05)
                stroke(-.52,sign*.76,.52,sign*.76,.05,gold)
                stroke(0,-.5,.31*sign,0,.052)
                stroke(.31*sign,0,0,.5,.052)
    for key,colour in (("ArcFlash",pigments["Ice"]),("Chain",gold),("Comet",pigments["Fire"])):
        def edge(k,side):
            f=k/16
            x=.24*sin(k*13.77)*sin(pi*f) if key=="ArcFlash" else 0
            w=.043 if key=="ArcFlash" else .068 if key=="Chain" else .23*(1-f)
            return x+side*w,.08*sin(k*2.2)*sin(pi*f),-f
        for j in range(16):
            if key!="Chain" or j%2==0:
                face(cells[key],[edge(j,-1),edge(j+1,-1),edge(j+1,1),edge(j,1)],colour,white,white,colour)


counts.update(SettRake=6,SettGrit=16,SettTalons=20)
counts.update(HedgerowLeaf=9,BriarWind=3,LoamDust=7,RoarMist=3)
counts.update(SettRift=4,SettBank=4,SettLip=7,SettFlint=15,SettPlume=13)
counts.update(FaultCrown=3,FaultSpur=6,FaultClast=18,FaultVein=10,FaultCinder=7,FaultHeat=5,FaultSmoke=10)


def bite(cells):
    # The Blender sweep follows the opaque centre of the brush. A radial
    # particle mask would erase both ends of this long, narrow stroke.
    strip=json.loads(Path(__file__).with_name("SettUpon.json").read_text())
    verts,idx=cells["SettRake"]
    for x,y,z,u,v in strip["points"]:
        verts[x,y,z,0,1,0,1,.93,.8,u,v]=len(verts)
    idx.extend(strip["indices"])
    steel,triangles=cells["SettTalons"]
    for triangle in strip["talons"]:
        for x,y,z,r,g,b in triangle:
            vertex=(x,z,-y,0,1,0,r,g,b,.5,.5)
            triangles.append(steel.setdefault(vertex,len(steel)))
    grit=cells["SettGrit"]
    top=(.07,.53,.02)
    base=(-.1,-.38,0)
    rim=[(-.69,.12,-.12),(-.3,0,.53),(.48,.07,.29),(.62,-.11,-.25),(.06,.08,-.46)]
    for a,b in zip(rim,rim[1:]+rim[:1]):
        face(grit,[a,b,top],"835631","ac8047","d9b46d")
        face(grit,[b,a,base],"583a25","78512e","402b20")


def geometry():
    cells = defaultdict(lambda: ({},[]))
    for team, colors in teams.items():
        salvo(cells,team,colors)
        volley(cells,team,colors)
        bolt(cells[team+"Bolt"],colors,False)
        bolt(cells[team+"Shot"],colors,True)
        for i in range(8):
            spark(cells[team+"Sparks"],i*2.4,.29+.07*(i%3),1-.08*(i%5),.056+.015*(i%3),
                  .24+.16*(i%4),colors[0],colors[1])
    for i in range(15):
        a = i*2.4
        spark(cells["Gilt"],a,.37+.09*(i%4),1.34-.12*(i%5),.045,.1+.19*(i%6),gold,copper)
        spark(cells["Chip"],a,.50+.053*(i%7),.62+.053*(i%7),.04,.08+.16*(i%5),("efbc79","71829a","f78322")[i%3],"473237")
    # Broken lines of hot metal follow the expanding rim of Collection Day.
    # The staggered radii leave silhouettes and health bars readable inside it.
    for i in range(31):
        a=i*tau/31+.057*sin(23*i)
        end=.8+.17*sin(11*i)
        spark(cells["Aftershock"],a,end-.09-.19*(i%4)/3,end,.007+.004*(i%3),.05+.12*(i%5),gold,copper)
        spark(cells["Aftershock"],a+.04,end+.015,end+.051,.005,.24+.17*(i%3),white,gold)
    for i in range(9):
        ribbon(cells["Aftershock"],i*tau/9,.26+.15*(i%3),.94,.026,.016,white,gold)
    shilling(cells["Shilling"])
    ribbon(cells["Cut"],-1.43,2.82,1,.27,0,"61eafb","2b82db")
    ribbon(cells["Cut"],-.97,1.68,.67,.07,.055,"a2fcff","19aab9")
    ribbon(cells["Cut"],-.71,1.18,1.09,.048,.04,"ffdb70","e77828")
    for i in range(7):
        ribbon(cells["BlastWave"],i*tau/7,.57+.09*(i%4),1,.093,.1,gold,copper)
    for i in range(4):
        ribbon(cells["Crown"],i*tau/4,1.37,.79,.09,.02,gold,copper)
        spark(cells["Crown"],i*pi/2,0,1 if i%2 else 1.29,.13,.075,white,gold)
        spark(cells["Crown"],i*pi/2+.785,.06,.52,.085,.052,gold,copper)
    combat(cells)
    bite(cells)
    runpy.run_path(str(Path(__file__).with_name("second_helpings.py")))["geometry"](cells)
    runpy.run_path(str(Path(__file__).with_name("sett_collapse.py")))["geometry"](cells)
    runpy.run_path(str(Path(__file__).with_name("night_shift.py")))["geometry"](cells)
    assert set(cells)=={key for key in counts if key!="Beacon" and not key.endswith("Light")}
    return cells


def install(level, root):
    objects = level["data"]["objects"]
    generated = {}
    refs = {}
    for model,count in counts.items():
        refs[model] = []
        for i in range(count):
            key = model+" "+str(i+1)
            uid = guid("impact/"+key)
            refs[model].append(uid)
            soft=model!="BlastWave" and model.endswith(("Aura","Ember","Wake","Seal","Bloom","Fleck","Stroke","Wave","Mark","Tell"))
            soft=soft or model in ("ArcFlash","Chain","Comet","BriarWind","LoamDust","RoarMist","SettPlume")
            soft=soft or model in ("FaultHeat","FaultSmoke")
            material="Radiance.rmmat" if soft else "Paint.rmmat" if model=="Chip" else "Impact.rmmat"
            if model=="SettRake": material="SettUpon.rmmat"
            if model=="SettGrit": material="Paint.rmmat"
            parts = dict(Metadata=dict(name=key,active=False),
                         Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
                         MeshRenderer=dict(mesh=guid("mesh/Impact"+model),material=guid(material)))
            if model.endswith("Light") or model=="Beacon":
                del parts["MeshRenderer"]
                rgb=[1.,.65,.24] if model=="Beacon" else [.025,.54,1.] if model.startswith("Teal") else [1.,.104,.016]
                parts["Light"]=dict(type="Point",color=rgb,intensity=0.,range=5.6,
                                    innerConeAngle=.35,outerConeAngle=.5,castsShadows=False)
            parent=None
            if model=="SettTalons":
                hand="HandR" if i%2 else "HandL"
                parent=guid(f"performance/badger/{i//2}/{hand}")
                parts["Transform"]["position"]=[.05 if i%2 else -.05,.028,.344]
            generated[uid] = dict(id=uid,parent=parent,components=parts)
    objects[:] = [o for o in objects if o["id"] not in generated]+list(generated.values())
    return refs


def build(root):
    file = root.parent/"Assets/Impact.glb"
    sub = tools["pack"](file,{"Impact"+name:cell for name,cell in geometry().items()})
    save(file.with_suffix(".glb.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(file.name),importer="gltf",importerVersion=1,settings={},subAssets=sub)))
    material=file.with_suffix(".rmmat")
    save(material,dict(format="rm.material",version=2,data=dict(baseColor=[.97,.95,.93],doubleSided=True)))
    save(material.with_suffix(".rmmat.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(material.name),importer="material",importerVersion=2,settings=dict(display=True),subAssets={})))
    glow=file.with_name("Radiance.rmmat")
    save(glow,dict(format="rm.material",version=2,data=dict(baseColor=[.86,.86,.86],doubleSided=True)))
    save(glow.with_suffix(".rmmat.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(glow.name),importer="material",importerVersion=2,settings=dict(particle=True),subAssets={})))
    stroke=file.with_name("SettUpon.rmmat")
    texture=stroke.with_suffix(".png")
    assert texture.is_file()
    save(texture.with_suffix(".png.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(texture.name),importer="texture",importerVersion=1,settings=dict(srgb=True),subAssets={})))
    save(stroke,dict(format="rm.material",version=2,data=dict(baseColor=[1.,1.,1.],
        texture=guid(texture.name),doubleSided=True)))
    save(stroke.with_suffix(".rmmat.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(stroke.name),importer="material",importerVersion=2,settings=dict(display=True),subAssets={})))
    refs = install({"data":{"objects":[]}},root)
    header = """-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/ImpactRefs.lua
--  Description: Generated attack-effect bindings. Rebuild with Art/impact.py.
-- =====================================================================================================================

return {
"""
    text = header
    for key,ids in refs.items():
        text += "    "+key+"={\n"+"".join('        "'+uid+'",\n' for uid in ids)+"    },\n"
    save(root.parent/"Scripts/Lua/ImpactRefs.lua",(text+"}\n").encode())


if __name__=="__main__":
    build(Path(__file__).parent)
