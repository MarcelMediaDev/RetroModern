# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/champion_badges.py
#  Description: Build painted council masks, capes and hand tools for the shared champion armature.
# ======================================================================================================================

from collections import defaultdict
from math import cos, sin, tau
from pathlib import Path
import runpy
import numpy as np

tools = runpy.run_path(str(Path(__file__).with_name("packed.py")))
save, guid = tools["save"], tools["guid"]
palette = dict(forklift="ff9e18", hedge="80ba31", badger="dbebfb", kettle="e64c91", pylon="30ccff",
               warden="f5d625", dart="f33930", lollipop="ff742d", seer="9948f4")
bones = ("Head","Weapon","Cape")
ink, cream, gold, steel = "202035", "fff6cb", "ffbe3b", "97bbd4"


def sculpt(cells, key, colour):
    def rod(start, end, r, tint, top=None, sides=8):
        a,b=np.array(start),np.array(end)
        axis=b-a
        axis=axis/np.linalg.norm(axis)
        u=np.cross(axis,[1,0,0] if abs(axis[0])<.8 else [0,0,1])
        u=u/np.linalg.norm(u)
        v=np.cross(axis,u)
        rim=[u*cos(tau*i/sides)+v*sin(tau*i/sides) for i in range(sides)]
        for i,x in enumerate(rim):
            y=rim[i-1]
            s=top if top is not None else r
            facet(tint,a+r*y,a+r*x,b+s*x,b+s*y)
            facet(tint,a,a+r*x,a+r*y)
            facet(tint,b,b+s*y,b+s*x)

    pivot=np.zeros(3)
    def facet(tint, *points):
        verts,indices=cells["Kit_"+key+bone]
        for i in range(1,len(points)-1):
            a,b,c=map(np.asarray,(points[0],points[i],points[i+1]))
            n=np.cross(b-a,c-a)
            assert np.linalg.norm(n)>1.e-8
            n/=np.linalg.norm(n)
            rgb=tuple((x/255)**2.2 for x in bytes.fromhex(tint))
            for p in (a,b,c):
                indices.append(verts.setdefault((*(p+pivot),*n,*rgb,p[0]*.46,p[1]*.5+p[2]*.3),len(verts)))

    def shell(rows,colours,sides=12):
        rings=[[(x+rx*sin(tau*i/sides),y,z+rz*cos(tau*i/sides)) for i in range(sides)]
               for x,y,z,rx,rz in rows]
        for a,b,c in zip(rings[:-1],rings[1:],colours,strict=True):
            for i in range(sides):
                facet(c,a[i-1],a[i],b[i],b[i-1])
        facet(colours[0],*rings[0])
        facet(colours[-1],*reversed(rings[-1]))

    def bead(x,y,z,r,tint,depth=1):
        shell([(x,y+h*r,z,s*r,s*r*depth) for h,s in [(-1,.3),(-.4,.92),(.36,1),(.93,.45)]],[tint]*3,8)

    def ribbon(path, widths, tint):
        for a,b,r,s in zip(path,path[1:],widths,widths[1:]):
            rod(a,b,r,tint,s,6)

    bone="Head"
    def hat(y,h,r,t,col):
        rod((0,y,0),(0,y+h,0),r,col,t,12)

    skin={"forklift":"995337","warden":"b96a46","pylon":"b27756","kettle":"e8a46e",
          "lollipop":"d7996c","dart":"dc9066","hedge":"a9683a"}.get(key,ink)
    hair={"kettle":"9a2843","warden":"332032","lollipop":"dce1dc","dart":"97362c","hedge":"643021"}.get(key,ink)
    shell([(0,-.105,.09,.2,.22),(0,.036,.081,.345,.336),(0,.28,.05,.389,.35),
           (0,.54,0,.36,.334),(0,.64,0,.17,.21)],[skin]*4)
    for s in (-1,1):
        bead(s*.142,.213,.372,.084,cream,.5)
        bead(s*.139,.211,.410,.044,ink if key!="seer" else colour,.5)
        rod((s*.045,.286,.424),(s*.25,.351,.337),.045,hair,.022)
        if key not in ("seer","badger"):
            bead(s*.353,.16,.054,.083,skin)
            bead(s*.32,.332,.04,.118,hair,1.78)
    if key not in ("seer","badger"):
        bead(0,.128,.414,.078,skin)
        rod((-.093,.032,.408),(.099,.05,.41),.017,ink)
    if key=="badger":
        for s in (-1,1):
            bead(.31*s,.52,-.008,.156,ink,.73)
            bead(.31*s,.52,.081,.104,"cb8072",.4)
            ribbon([(s*.072,.629,-.173),(s*.12,.58,.24),(s*.273,.36,.273),(s*.28,.097,.248)],
                   [.109,.119,.086,.064],cream)
            for i in range(3):
                rod((s*.28,.17+i*.075,.08),(s*(.52+.026*i),-.12+i*.102,-.05),.131,steel if i==0 else cream,.009,5)
        rod((0,.14,.32),(0,.063,.625),.173,cream,.082)
        rod((0,.063,.625),(0,.077,.67),.085,ink)
    elif key=="kettle":
        shell([(0,.39,0,.68,.61),(0,.43,0,.71,.63),(0,.486,0,.49,.41),(0,.51,0,.413,.38),
               (0,.617,0,.37,.32),(.06,.934,-.026,.181,.16),(-.18,1.066,-.061,.088,.091),
               (-.42,.948,-.116,.015,.019)],[gold,colour,"772155",gold,colour,"c43d72",colour],16)
        bead(-.414,.908,-.107,.086,gold)
        for s in (-1,1):
            for i in range(4):
                bead(s*(.36+.044*i),.31-.128*i,-.031-.065*i,.154-i*.011,hair)
            bead(.49*s,-.202,-.217,.065,gold)
    elif key=="hedge":
        hat(.315,.156,.401,.38,hair)
        for i in range(11):
            x,z=.29*cos(i*tau/11),.29*sin(i*tau/11)
            rod((x,.41,z),(x*1.84,.69+.19*sin(i*2.4),z*1.84-.16),.174,
                [colour,"bce345","369a55"][i%3],.008,5)
        hat(.48,.43,.29,.02,colour)
        for s in (-1,1):
            bead(s*.265,.576,.299,.08,"ec353f")
            rod((s*.047,.086,.47),(s*.33,.008,.347),.077,hair,.016)
    elif key=="pylon":
        hat(.362,.051,.573,.599,colour)
        hat(.411,.151,.603,.38,"21427a")
        hat(.563,.12,.393,.363,ink)
        for i in range(7):
            rod((.25*sin(i),.56,.157*cos(i)),(.537*sin(i),.934+.092*cos(i*2),-.29+.23*cos(i)),
                .108,hair,.011,5)
        for s in (-1,1):
            rod((s*.389,.336,.02),(s*.4,.073,.057),.047,colour,.014)
    elif key=="seer":
        hat(.31,.24,.438,.408,"522486")
        hat(.544,.232,.41,.215,colour)
        bead(0,.447,.435,.105,gold)
        bead(0,.451,.506,.068,"eefaff")
        for s in (-1,1):
            ribbon([(s*.282,.37,0),(s*.58,.63,-.01),(s*.547,.98,-.102)],[.14,.074,.01],gold)
        for i in range(12):
            a,b=i*tau/12,(i+1)*tau/12
            rod((.427*cos(a),.979,.427*sin(a)),(.427*cos(b),.979,.427*sin(b)),.027,gold)
    elif key=="dart":
        for i in range(5):
            rod((0,.536,.256-.115*i),(0,.976-.07*i,-.06-.16*i),.134,colour,.051,5)
        for s in (-1,1):
            rod((s*.159,.234,.327),(s*.16,.232,.449),.123,ink,.112)
            rod((s*.209,.29,.45),(s*.161,.259,.451),.016,steel)
        rod((-.15,.246,.407),(.15,.246,.407),.029,gold)
    else:
        hat(.371,.096,.413,.408,ink)
        hat(.462,.165,.413,.34,colour)
        hat(.62,.061,.34,.266,cream)
        rod((0,.379,.24),(0,.421,.24),.384,ink if key=="warden" else colour)
        if key=="forklift":
            hat(.68,.07,.18,.16,ink)
            hat(.75,.16,.133,.105,gold)
            for s in (-1,1):
                rod((s*.353,.225,.001),(s*.496,.225,.001),.165,ink,.121)
        if key=="lollipop":
            bead(0,.694,0,.153,cream)
            for s in (-1,1):
                rod((s*.145,.22,.393),(s*.145,.22,.424),.116,gold)
                rod((s*.145,.22,.424),(s*.145,.22,.441),.089,"346695")
        if key=="warden":
            hat(.43,.172,.421,.522,"1b3453")
            hat(.602,.067,.534,.45,ink)
            bead(0,.521,.466,.102,gold)
            ribbon([(0,.449,-.316),(.29,.38,-.601),(.432,.021,-.705)],[.133,.151,.03],hair)
    # Grip and wrist travel in the same local frame as the council knight.
    bone="Weapon"
    def haft(t,x=0,z=0):
        return (-.227-.165*t+x,t-.4,.56+.184*t+z)
    def beam(t,x,w,h,d,c):
        def ring(y):
            return [haft(y,x+dx*w/2,z*d/2) for dx,z in ((-1,1),(1,1),(1,-1),(-1,-1))]
        low,high=ring(t),ring(t+h)
        facet(c,*low)
        facet(c,*reversed(high))
        for i in range(4):
            facet(c,low[i-1],low[i],high[i],high[i-1])
    rod(haft(-1.1),haft(1.04),.056,ink)
    for t in (-1.1,-.22,.16,.88):
        rod(haft(t),haft(t+.083),.079,gold)
    rod(haft(.28),haft(.85),.071,colour)
    if key=="lollipop":
        for z,r,c in [(.063,.476,ink),(.083,.459,"df2820"),(.097,.383,"fff528")]:
            rod(haft(1.27,0,-z),haft(1.27,0,z),r,c,sides=20)
        for s in (-1,1):
            rod(haft(1.27,-.312,.105*s),haft(1.27,.312,.105*s),.057,ink)
    elif key=="dart":
        rod(haft(.38),haft(1.09),.136,steel,.082)
        for i in range(4):
            rod(haft(.44+i*.116),haft(.5+i*.116),.139,ink,.13)
        rod(haft(1.06),haft(1.98),.078,cream,.007)
        for s in (-1,1):
            for x,z in ((s*.306,0),(0,s*.306)):
                pts=[haft(-.5),haft(-.812,x,z),haft(-1.167,x*.83,z*.83),haft(-1.046)]
                facet(colour,*pts)
                facet(cream,*reversed(pts))
    elif key=="warden":
        beam(.46,0,.386,.91,.286,ink)
        beam(.545,0,.368,.621,.318,colour)
        beam(.94,0,.275,.213,.352,"374778")
        beam(1.368,0,.309,.066,.26,steel)
        beam(1.43,0,.262,.309,.042,cream)
        for i in range(3):
            rod(haft(1.503+.068*i,-.095,.024),haft(1.503+.068*i,.07,.024),.012,ink)
    elif key=="kettle":
        x,y,z=haft(1.345)
        shell([(x,y+h,z,r,r) for h,r in [(-.387,.17),(-.26,.322),(-.012,.392),(.18,.317),
              (.223,.219),(.267,.254),(.321,.062)]],[gold,colour,colour,gold,ink,gold])
        bead(x,y+.361,z,.079,cream)
        ribbon([(x-.19,y-.19,z),(x-.499,y-.124,z),(x-.623,y+.206,z),(x-.721,y+.248,z)],
               [.161,.102,.074,.108],gold)
        ribbon([(x+.28,y-.124,z),(x+.557,y-.084,z),(x+.56,y+.192,z),(x+.21,y+.136,z)],
               [.05]*4,ink)
    elif key=="seer":
        bead(*haft(1.437),.272,colour)
        bead(*haft(1.529,-.095,.171),.09,cream)
        for s in (-1,1):
            ribbon([haft(.91),haft(1.16,.39*s),haft(1.55,.471*s),haft(1.97,.246*s)],
                   [.089,.104,.076,.008],gold)
    elif key=="pylon":
        rod(haft(.94),haft(1.915),.102,cream,.009)
        for j,t in enumerate((1,1.3,1.6)):
            r=.427-j*.092
            rod(haft(t,-r),haft(t,r),.044,steel)
            for s in (-1,1):
                rod(haft(t-.119,r*s),haft(t+.091,r*s),.068,colour,.073)
                rod(haft(t,r*s),haft(t+.04,r*s),.097,cream)
                rod(haft(t,r*s),haft(t+.297),.024,steel)
    elif key=="forklift":
        beam(.756,0,.884,.317,.181,colour)
        for s in (-1,1):
            beam(.586,.341*s,.151,1.19,.174,ink)
            beam(.711,.344*s,.092,1.018,.187,steel)
            rod(haft(.614,.34*s),haft(.64,.34*s,.721),.108,steel,.045,4)
    elif key=="hedge":
        for s in (-1,1):
            rod(haft(.765),haft(1.946,s*.346),.127,steel,.009,4)
        rod(haft(.77,0,-.12),haft(.77,0,.119),.079,gold)
    else:
        for i in range(-1,2):
            ribbon([haft(.867),haft(1.357,i*.229),haft(1.744,i*.293,.199)],
                   [.102,.09,.01],cream)
            rod(haft(1.12,i*.141),haft(1.253,i*.183),.116,ink)

    bone="Cape"
    # Wrapped shoulder yoke over a pleated mantle with embroidered edge.
    shade={"kettle":"8e1658","badger":"435362","hedge":"295831","seer":"562186",
           "warden":"24366b","pylon":"16366f","dart":"861625","forklift":"a44c16","lollipop":"af3525"}[key]
    width={"kettle":.82,"seer":.92,"warden":.61,"pylon":.86,"badger":.77,"dart":.47}.get(key,.71)
    drop={"forklift":.71,"dart":1.01,"lollipop":1.16,"seer":1.5,"kettle":1.44}.get(key,1.26)
    # The rigid cape and coat use one draw on the torso pivot. Keep the
    # original subasset names so an open arena can update its wardrobe.
    coat=key in ("kettle","pylon","seer")
    broad=key in ("badger","lollipop","forklift")
    safety=key in ("lollipop","forklift","warden")
    band=cream if safety else gold
    waist=.62 if broad else .49
    hemline=-.49 if coat else -.22
    shell([(0,hemline,.01,waist+.19,.503),(0,hemline+.079,.01,waist+.155,.49),
           (0,-.043,.04,waist,.45),(0,.089,.04,waist,.46),(0,.122,.04,waist,.46),
           (0,.34,.04,.639,.51),(0,.462,.04,.66,.534),(0,.774,0,.686,.49),(0,.972,0,.465,.363)],
          [band,shade,ink,gold,colour,band if safety else colour,colour,shade],14)
    shell([(0,.768,.024,.575,.479),(0,.912,.04,.547,.462),(0,1.028,.016,.492,.43)],
          [shade,band if broad else shade])
    for y,r,z in ((.795,.122,.477),(.027,.098,.489)):
        rod((0,y,z-.04),(0,y,z+.052),r,gold,sides=8)
        rod((0,y,z+.05),(0,y,z+.088),r*.73,shade,r*.43,5)
    for side in (-1,1):
        if safety:
            ribbon([(side*.272,.135,.435),(side*.292,.458,.509),(side*.324,.851,.407)],
                   [.055,.056,.054],cream)
        elif coat:
            ribbon([(side*.062,.124,.507),(side*.136,.462,.558),(side*.388,.795,.376)],
                   [.024,.029,.041],band)
        else:
            for j in range(3):
                x=side*(.242+.079*j)
                rod((x,.555,.493-.057*j),(x,.281,.525-.054*j),.054,shade,.031,5)
    if coat:
        for s in (-1,1):
            bead(s*.438,-.49,.413,.061,gold)
    pivot=np.asarray((0,.86,-.29))
    def hem(i,t):
        x=i/6
        split=abs(x) if key in ("dart","pylon","seer") else 1-abs(x)
        return (x*(.6+(width-.6)*t),.152-drop*t-.261*t*split,
                -.211-.558*t+.13*x*x+.055*cos(i*2.6))
    for i in range(-6,6):
        for a,b,c in [(0,.717,shade if i%3==0 else colour),(.717,.784,cream),(.784,.952,shade),(.952,1,gold)]:
            corners=hem(i,a),hem(i+1,a),hem(i+1,b),hem(i,b)
            facet(c,*corners)
            facet(shade,*reversed(corners))
    for s in (-1,1):
        x=.668*s
        shell([(x,.066,.258,.41,.439),(x,.135,.258,.417,.458),(x,.267,.264,.318,.35),
               (x,.343,.272,.151,.154)],[cream if key in ("warden","lollipop") else gold,shade,colour],8)
        if key in ("forklift","warden","lollipop"):
            for j in (-1,0,1):
                rod((x+j*.118,.312,.102),(x+j*.118,.332,.441),.042,ink if j else gold, sides=4)
        if key in ("hedge","badger","seer","pylon"):
            for j in range(3):
                rod((x,.226,.28-.145*j),(x+s*(.409-.066*j),.49+.091*j,.08-.183*j),.131,
                    (cream,colour,shade)[j],.014,5)
        if key=="kettle":
            for j in range(4):
                bead(x+.16*sin(j*1.63),.31,.267+.16*cos(j*1.63),.118,"ffd4ce")
        if key=="dart":
            for j in range(3):
                rod((s*(.405+j*.074),.042,-.108),(s*(.43+j*.15),.472,-.576),.059,colour if j else cream,.087,4)


def install(level,root):
    objects=level["data"]["objects"]
    generated={}
    for key in palette:
        for bone in bones:
            name="Kit_"+key+bone
            uid=guid("wardrobe/"+name)
            parts=dict(Metadata=dict(name=name,active=False),
                       Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
                       MeshRenderer=dict(mesh=guid("mesh/"+name),material=guid("Paint.rmmat")))
            generated[uid]=dict(id=uid,parent=None,components=parts)
    objects[:]=[o for o in objects if o["id"] not in generated]+list(generated.values())


def build(root):
    cells=defaultdict(lambda: ({},[]))
    for key,colour in palette.items():
        sculpt(cells,key,colour)
    file=root.parent/"Assets/CouncilKits.glb"
    sub=tools["pack"](file,cells)
    save(file.with_suffix(".glb.meta"),dict(format="rm.meta",version=1,data=dict(
        id=guid(file.name),importer="gltf",importerVersion=1,settings={},subAssets=sub)))
    header=(root.parent/"Scripts/Lua/Champions.lua").read_text().splitlines()[:8]
    header[5]=header[5].replace("Champions.lua","KitRefs.lua")
    header[6]="--  Description: Generated wardrobe bindings. Rebuild with Art/champion_badges.py."
    lines=header+["","return {",'    marker="'+guid("wardrobe/Kit_forkliftHead")+'",']
    for name in ["binlid",*palette]:
        prefix="" if name=="binlid" else "Kit_"+name
        kit={b:prefix+b for b in bones}
        kit["ArmL"]="ArmL" if name=="binlid" else "ArmR"
        kit["Torso"]="Torso" if name=="binlid" else prefix+"Cape"
        lines.append("    "+name+"={"+",".join(b+'="'+guid("mesh/"+mesh)+'"' for b,mesh in kit.items())+"},")
    lines.append("    actor={")
    for i in range(10):
        key="match/Bot"+str(i) if i else "actor/"
        lines.append("        ["+str(i)+"]={"+",".join(b+'="'+guid(key+b)+'"' for b in (*bones,"Torso","ArmL"))+"},")
    save(root.parent/"Scripts/Lua/KitRefs.lua",("\n".join(lines+["    }","}",""])).encode())


if __name__=="__main__":
    build(Path(__file__).resolve().parent)
