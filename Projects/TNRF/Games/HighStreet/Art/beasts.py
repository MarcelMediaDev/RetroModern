# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/beasts.py
#  Description: Vertex-painted wildlife, articulated appendages and attack telegraphs for High Street.
# ======================================================================================================================

from collections import defaultdict
import json
from math import cos, sin, pi, tau
from pathlib import Path
import runpy
import sys
import numpy as np

root = Path(__file__).resolve().parent
tools = runpy.run_path(str(root / "packed.py"))
save, guid = tools["save"], tools["guid"]
types = ["Spring", "Cap", "Furnace"] * 2 + ["Kite", "Toll", "Crown"]
cells = defaultdict(lambda: ({}, []))
ivory, dusk, yellow = "fff1b6", "201832", "ffc344"


def face(key, colour, *points):
    vertices, indices = cells["Wild" + key]
    normal = np.cross(np.subtract(points[1],points[0]), np.subtract(points[2],points[0]))
    normal = normal / np.linalg.norm(normal)
    rgb = [(v/255)**2.2 * (.83+.17*normal[1]) for v in bytes.fromhex(colour)]
    for j in range(2,len(points)):
        for p in points[0],points[j-1],points[j]:
            v = (*p,*normal,*rgb,.5,.5)
            indices.append(vertices.setdefault(v,len(vertices)))


def tube(key,c,a,b,r,s,n=7):
    a,b=np.array(a),np.array(b)
    axis=(b-a)/np.linalg.norm(b-a)
    u=np.cross(axis,(1,0,0) if abs(axis[0])<.8 else (0,1,0))
    u/=np.linalg.norm(u)
    v=np.cross(axis,u)
    def side(i): return u*cos(i*tau/n)+v*sin(i*tau/n)
    for i in range(n):
        x,y=side(i),side(i+1)
        face(key,c,a+r*x,a+r*y,b+s*y,b+s*x)
        face(key,c,b,b+s*x,b+s*y)
        face(key,c,a,a+r*y,a+r*x)


def shell(key,c,p,scale,n=8):
    def point(i,j):
        a,b=i*tau/n,(j-2)*pi/4
        return np.array(p)+np.array(scale)*(cos(b)*cos(a),sin(b),cos(b)*sin(a))
    for i in range(n):
        for j in range(4):
            a,b,c1,d=point(i,j),point(i,j+1),point(i+1,j+1),point(i+1,j)
            if j<3: face(key,c,a,b,c1)
            if j>0: face(key,c,a,c1,d)


def sculpt(name,base,edge,accent):
    kite=name=="Kite"
    crab=name in ("Spring","Toll")
    serpent=name=="Crown"
    shell(name,base,(0,.98,0),(1.03,.84,1.12))
    shell(name,edge,(0,1.28,-.15),(1.1,.71,1.12))
    if name=="Cap":
        tube(name,"f1afcc",(0,1.44,0),(0,1.56,0),1.32,1.45,12)
        tube(name,base,(0,1.56,0),(0,2.32,0),1.48,.36,12)
        for i in range(8):
            a=i*tau/8
            shell(name,accent,(cos(a)*1.05,1.85,sin(a)*1.05),(.16,.105,.17),5)
    elif kite or serpent:
        p=(0,.77,-.58)
        for j in range(4):
            q=(sin(j*.86)*.93,.38+.095*j,-1.46-.47*j)
            tube(name,base,p,q,.48-.1*j,.38-.1*j)
            tube(name,accent,q,(q[0],q[1]+.65,q[2]-.25),.21,.015)
            p=q
        tube(name,base,(0,1,.41),(0,2.21,.89),.72,.51)
        for j in range(4):
            shell(name,accent,(0,1.09+j*.25,1.14+j*.072),(.55-j*.045,.15,.18))
    else:
        for i in range(-2,3):
            x,z=sin(i*.8)*.79,-cos(i*.8)*.8
            tube(name,accent,(x,1.52,z),(1.45*x,2.71-abs(i)*.29,z*1.5),.23,.018,5)
    h=2.28 if kite or serpent else 1.06
    shell(name,base,(0,h,.94),(.81,.6,.61))
    shell(name,edge,(0,h-.13,1.36),(.58,.29,.59 if kite else .29))
    for sign in (-1,1):
        side=name+("L" if sign<0 else "R")
        for j in (-1,1):
            x,z=sign*.62,j*.55
            tube(name,base,(x,.9,z),(x*1.53,.16,z*1.23),.29,.22)
            shell(name,edge,(x*1.53,.17,z*1.23),(.32,.17,.42),6)
            for k in (-1,1):
                tube(name,ivory,(x*1.53+.12*k,.15,z*1.23+.25),(x*1.53+.12*k,.07,z*1.23+.54),.096,.012,5)
        shell(name,dusk,(sign*.46,h+.11,1.4),(.235,.2,.17))
        shell(name,yellow,(sign*.46,h+.1,1.52),(.144,.11,.094))
        tube(name,edge,(sign*.23,h+.17,1.51),(sign*.76,h+.47,1.22),.115,.17)
        tube(name,ivory,(sign*.41,h-.04,1.56),(sign*.46,h-.35,1.61),.104,.012)
        if name!="Cap":
            tube(name,ivory,(sign*.54,h+.32,.94),(sign*.98,h+1.02,.19),.2,.015)
        def pt(x,y,z): return sign*x,y,z
        if kite:
            tip=pt(1.54,1.91,.09)
            tube(side,edge,(0,0,0),tip,.23,.14)
            tube(side,ivory,tip,pt(1.71,2.38,.13),.12,.01)
            fan=[pt(2.97,1.09,.1),pt(2.49,.8,-.46),pt(2.56,.39,-1.39),
                 pt(1.77,.34,-1.32),pt(1.53,-.13,-2.12),pt(.77,.01,-1.43),(0,0,0)]
            for i,q in enumerate(fan[:-1]):
                face(side,accent,tip,q,fan[i+1])
                face(side,base,tip,fan[i+1],q)
                if i%2==0: tube(side,edge,tip,q,.105,.02,5)
        elif serpent:
            p=(0,0,0)
            for j in range(4):
                q=pt(1.04+.38*sin(1.75*j),.15+.66*j,-.43*j)
                tube(side,base,p,q,.43-j*.06,.37-j*.06)
                tube(side,accent,q,pt(abs(q[0])+.51,q[1]+.25,q[2]),.19,.012)
                p=q
            shell(side,edge,p,(.44,.61,.49))
            shell(side,yellow,np.add(p,(0,0,.4)),(.26,.28,.12))
        else:
            joint=pt(.61,.02,.54)
            tube(side,base,(0,0,0),joint,.26,.3)
            shell(side,edge,joint,(.5,.47,.58))
            if crab:
                for k in (-1,1):
                    tube(side,accent,pt(.65+k*.26,.05,.81),pt(.65+k*.12,.16,1.68),.23,.014)
            else:
                tube(side,accent,pt(.61,.01,.59),pt(.61,.01,1.09),.47,.42)
                for k in (-1,0,1):
                    shell(side,ivory,pt(.61+k*.23,.08,1.1),(.112,.22,.15),6)
    if serpent:
        for i in range(7):
            x,z=.55*cos(tau*i/7),.55*sin(tau*i/7)+.87
            tube(name,yellow,(x,2.62,z),(x*1.33,3.54-.25*(i%2),z),.14,.019)


def install(level,root):
    generated={}
    refs=[]
    for i,name in enumerate(types,1):
        ids=[]
        for part in (name,name+"L",name+"R","Warning","Pulse"):
            uid=guid(f'wildlife/{i}/{part}')
            wing=part in (name+"L",name+"R")
            y=1.47 if name=="Kite" else 1.07
            pos=[-.75 if part.endswith("L") else .75,y,0] if wing else [0,0,0]
            material="Impact" if part in ("Warning","Pulse") else "Paint"
            parts=dict(Metadata=dict(name=f"{part} {i}",active=wing),
                       Transform=dict(position=pos,rotation=[0,0,0,1],scale=[1,1,1]),
                       MeshRenderer=dict(mesh=guid("mesh/Wild"+part),material=guid(material+".rmmat")))
            generated[uid]=dict(id=uid,parent=ids[0] if wing else None,components=parts)
            ids.append(uid)
        refs.append(ids)
    objects=level["data"]["objects"]
    objects[:]=[o for o in objects if o["id"] not in generated]+list(generated.values())
    return refs


def build():
    for spec in [("Spring","133947","1c9388","71fdd7"),("Cap","6e347b","efc3a2","ffbaf5"),
                 ("Furnace","472339","b83c21","ff9423"),("Kite","66142e","d54429","ff9857"),
                 ("Toll","183547","35679b","9ae4fa"),("Crown","2b1844","7945a4","df73ea")]:
        sculpt(*spec)
    for i in range(40):
        def at(j,r,h=0): return r*cos(tau*j/40),h,r*sin(tau*j/40)
        face("Warning","ff5828",at(i,.96),at(i,1),at(i+.87,1),at(i+.87,.96))
        if i%5==0:
            face("Warning","ffcd54",at(i,.8),at(i-1,.94),at(i+1,.94))
        face("Pulse","ffbc62",at(i,.94),at(i,1),at(i+1,1),at(i+1,.94))
        if i%2==0:
            face("Pulse","ff8042",at(i,.97),at(i+.62,.97),at(i+.19,1.2,.5+i%3*.17))
    file=root.parent/"Assets/Wildlife.glb"
    sub=tools["pack"](file,cells)
    save(file.with_suffix(".glb.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(file.name),importer="gltf",importerVersion=1,settings={},subAssets=sub)))
    refs=install({"data":{"objects":[]}},root)
    header=Path(__file__).read_text().split("from collections")[0].replace("# ","-- ").replace("Art/beasts.py","Scripts/Lua/BeastRefs.lua")
    out=header+"return {\n"+"".join("    {"+",".join(json.dumps(k) for k in ids)+"},\n" for ids in refs)+"}\n"
    save(root.parent/"Scripts/Lua/BeastRefs.lua",out.encode())


if __name__=="__main__":
    build()
    if "--install" in sys.argv:
        file=root.parent/"Scenes/HighStreet.rmscene"
        level=json.loads(file.read_text())
        install(level,root)
        save(file,level)
