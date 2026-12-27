# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/presenter_body.py
#  Description: Cut and shade the presenter's emerald circle skirt, fitted show jacket and articulated sleeves.
# ======================================================================================================================

"""Build six rigid, vertex-painted parts directly in the game's Y-up pivot space."""

from math import cos, exp, pi, sin, sqrt, tau

from mathutils import Vector


SKIN = (.58,.235,.113)
ROSE = (.66,.003,.101)
IVORY = (.99,.776,.54)
GREEN = (.002,.206,.129)
PATENT = (.004,.033,.027)
GILT = (1,.51,.046)


def shade(c, value, shine=0):
    return tuple(max(0,min(1,k*value+h*shine)) for k,h in zip(c,(1,.92,.81)))


def key(a):
    return .38+.61*max(0,cos(a+.3))+.34*max(0,sin(a))**5+.11*cos(4*a)


def gold(a, v):
    k = v*(.67+.28*cos(4*a-.2)+.24*cos(9*a+.5))
    return shade(GILT,k,max(0,k-.77))


def fabric(cell, rows, closed=True, cap=False):
    """Sew successive rings from bottom to top, or horizontal strips from left to right."""
    vertices, indices = cell
    grid = []
    for i,row in enumerate(rows):
        ring = []
        for j,(p,rgb) in enumerate(row):
            a = row[j-1 if j or closed else 0][0]
            b = row[(j+1)%len(row) if closed else min(j+1,len(row)-1)][0]
            c = rows[max(0,i-1)][j][0]
            d = rows[min(len(rows)-1,i+1)][j][0]
            n = (Vector(b)-Vector(a)).cross(Vector(d)-Vector(c)).normalized()
            vertex = tuple(p)+tuple(n)+rgb+(.5,.5)
            ring.append(vertices.setdefault(vertex,len(vertices)))
        grid.append(ring)
        if i:
            prev = grid[-2]
            for j in range(0 if closed else 1,len(row)):
                indices.extend((prev[j-1],prev[j],ring[j],prev[j-1],ring[j],ring[j-1]))
    if cap:
        for ring in (grid[0][::-1],grid[-1]):
            for j in range(2,len(ring)):
                indices.extend((ring[0],ring[j-1],ring[j]))


def lathe(cell, profile, colour, steps=20):
    rows = []
    for y,x,z,w,d,v in profile:
        rows.append([((x+w*sin(a),y,z+d*cos(a)),colour(a,v,y)) for a in (tau*j/steps for j in range(steps))])
    fabric(cell,rows,cap=True)


def stud(cell,x,y,z,r):
    lathe(cell,[(y+r*h,x,z,r*w,r*w*.71,v) for h,w,v in
                ((-.92,.3,.15),(-.5,.86,.42),(0,1,1),(.53,.88,1.55),(.94,.29,1))],
          lambda a,v,_: gold(a,v),12)


def skirt(cell):
    # Bias-cut panels. The folds converge at the belt and turn slightly
    # towards the left hip. The underturn reveals a flash of raspberry silk.
    rows = []
    for t,width,depth,light,material in (
        (.89,.304,.243,.16,ROSE),(.996,.335,.270,.48,ROSE),(1,.338,.274,.81,ROSE),
        (1,.342,.277,.62,GILT),(.996,.344,.279,1.58,GILT),(.982,.342,.278,1.0,GILT),
        (.977,.341,.277,.48,GILT),(.976,.34,.276,.48,GREEN),(.944,.334,.271,.97,GREEN),
        (.71,.286,.232,1.0,GREEN),(.49,.241,.191,1.08,GREEN),(.26,.194,.153,.98,GREEN),
        (.12,.153,.119,1.13,GREEN),(.071,.131,.101,.83,GREEN),(.052,.124,.098,.49,GREEN),
        (0,.108,.086,.08,GREEN)):
        row = []
        for i in range(144):
            a = tau*i/144
            phase = 10*a+.86*sin(3*a-.8)+.84*t-1.24
            fold = cos(phase)+.21*sin(2*phase)
            ripple = 1+(.119*t+.016)*fold
            hem = .021*sin(3*a+.3)+.016*fold+.037*cos(a)+.013*cos(6*a-.6)
            y = 1.036-.466*t+hem*t**2
            p = (width*ripple*sin(a),y,depth*ripple*cos(a)-.02*t)
            satin = (.22+.74*(.5+.5*cos(phase-.59))**1.35)*(.61+.39*key(a))
            gloss = .13*max(0,cos(phase-.89))**18*(.76+.24*cos(a*4))
            rgb = gold(phase,light) if material == GILT else shade(material,satin*light,gloss*light)
            row.append((p,rgb))
        rows.append(row)
    fabric(cell,rows)


def leg(cell,s):
    ankle = .162*s
    front = .052 if s<0 else -.032
    def skin(a,v,y):
        return shade(SKIN,v*(.72+.41*key(a)),v*.069*max(0,cos(a-.53))**10)

    lathe(cell,[(y,x*s,front*(1-y)+z,w,d,v) for y,x,z,w,d,v in (
        (.098,.162,-.025,.029,.032,.44),(.136,.162,-.015,.037,.039,.77),
        (.166,.162,-.005,.032,.032,1),(.21,.162,0,.029,.033,.95),
        (.30,.157,-.007,.039,.043,1),(.394,.15,-.019,.058,.061,1.04),
        (.442,.14,-.015,.057,.059,1),(.502,.126,.005,.049,.049,.83),
        (.54,.118,.02,.053,.055,.97),(.562,.116,.018,.054,.056,.90),
        (.595,.112,.012,.057,.06,.69),(.645,.106,.003,.067,.069,.35),
        (.77,.093,0,.08,.09,.18),(.851,.088,0,.082,.09,.13))],skin)

    # A block heel, swept arch, and patent pointed toe. The two shoes turn
    # outward independently of the knees. Profile sections run heel to toe.
    def shoe(x,y,z):
        a = s*.186
        return ankle+x*cos(a)+z*sin(a),y,front+z*cos(a)-x*sin(a)

    for base,top,w,d,colour in ((0,.095,.024,.026,PATENT),(.001,.002,.037,.047,(.017,.012,.012))):
        lathe(cell,[(y,*shoe(0,0,-.039)[::2],w*k,d*k,v) for y,k,v in
                    ((base,.98,.34),(base+.1*(top-base),1,.64),(top,1.09,1.12))],
              lambda a,v,_: shade(colour,key(a)*v,.052*max(0,cos(a-.5))**15*v),16)
    lathe(cell,[(.0011,*shoe(0,0,.109)[::2],.053,.078,1),(.002,*shoe(0,0,.109)[::2],.049,.068,1)],
          lambda *_:(.013,.01,.009),16)
    profile = [(-.078,.009,.095,.123),(-.064,.03,.082,.152),(-.041,.04,.08,.154),
               (-.012,.041,.073,.136),(.015,.039,.053,.117),(.056,.039,.018,.084),
               (.079,.043,.004,.066),(.107,.045,.003,.055),(.145,.039,.003,.048),
               (.171,.026,.007,.038),(.191,.009,.015,.029)]
    rows = []
    for z,w,lo,hi in profile:
        row = []
        for i in range(24):
            a = tau*i/24
            h = .5+.5*cos(a)
            c = PATENT if h>.10 else (.014,.006,.005)
            gloss = .29*max(0,cos(a+.67))**42 + .087*max(0,cos(a-1))**13
            if -.056<z<.108 and h>.71:
                c,gloss = SKIN,.01
            row.append((shoe(w*sin(a),lo+(hi-lo)*h,z),shade(c,.54+.59*h,gloss*h)))
        rows.append(row[::-1])
    fabric(cell,rows,cap=True)
    rows = []
    for w,d,lift,value in ((.023,.016,0,.45),(.023,.016,.004,1.48),(.016,.01,.004,1),(.016,.01,0,.44)):
        rows.append([(shoe(w*x,.054+lift-.22*d*z,.123+d*z),gold(x+z,value)) for x,z in
                     ((-1,1),(1,1),(1,-1),(-1,-1))])
    fabric(cell,rows)


def sleeve(cell,s,upper):
    # Convex sleeve caps interlock through the full elbow bend. Ridges
    # gather at the inside elbow and catch a line of light from the stage.
    if upper:
        profile = [(-.319,.009,.35),(-.311,.027,.57),(-.295,.039,.6),(-.277,.043,.72),
                   (-.261,.047,.86),(-.242,.045,.78),(-.218,.048,1),(-.198,.045,.91),
                   (-.147,.048,.98),(-.09,.053,1),(-.046,.055,.94),(-.008,.055,1.07),
                   (.022,.049,1.13),(.041,.036,1.3),(.051,.019,1.25),(.053,.006,1.16)]
    else:
        profile = [(-.232,.035,.51),(-.231,.039,.77),(-.23,.04,.86),(-.226,.04,1.05),
                   (-.216,.038,1),(-.17,.038,.99),(-.109,.042,1),(-.07,.046,.93),(-.048,.044,.81),
                   (-.029,.047,1.1),(-.015,.044,.79),(.004,.04,.61),(.025,.031,.67),(.038,.01,.57)]
    def silk(a,v,y):
        crease = cos(90*y-2*a)
        tension = exp(-((y+(.247 if upper else .021))/.058)**2)
        seam = .62 if abs(cos(a))<.01 and sin(a)*s<0 else 1
        return shade(ROSE,key(a)*v*seam*(.83+.19*crease*tension),.086*v*max(0,cos(a-.67))**10)
    lathe(cell,[(y,0,0,w,w*1.02,v) for y,w,v in profile],silk)
    if not upper:
        lathe(cell,[(y,0,0,w,w,v) for y,w,v in
                    ((-.254,.034,.4),(-.252,.036,.96),(-.236,.037,1),(-.23,.037,.55))],
              lambda a,v,_:shade(IVORY,v*(.55+.49*key(a))))
        for y in (-.204,-.175):
            stud(cell,s*.028,y,.025,.01)


def jacket(cell):
    # Waist-local sections shared by the lining, shirt, lapels and placket.
    # Distances measured at the centre front include the raised bust seam.
    sections = (
        (.026,.147,.115,0,.6),(.046,.141,.111,0,.87),(.084,.121,.099,0,.84),
        (.119,.116,.095,0,.89),(.149,.12,.097,.002,.91),(.194,.132,.102,.004,.8),
        (.23,.147,.111,.009,.73),(.267,.159,.122,.014,.88),(.306,.162,.126,.014,1.05),
        (.34,.164,.117,.009,1.13),(.389,.173,.10,.004,1.02),(.426,.184,.092,0,1.02),
        (.45,.174,.087,0,1.09),(.461,.153,.079,0,1.18),(.469,.111,.074,0,1.06),
        (.485,.066,.068,0,.94),(.494,.057,.061,0,.64))

    def front(x,y,d=0):
        for a,b in zip(sections,sections[1:]):
            if y<=b[0]:
                u = max(0,(y-a[0])/(b[0]-a[0]))
                w,r,z = [k+(l-k)*u for k,l in zip(a[1:4],b[1:4])]
                return x,y,z+r*sqrt(max(0,1-(x/w)**2))+d
        return x,y,.058+d

    def wool(a,v,y):
        cut = .75 if abs(cos(a))<.02 or abs(abs(sin(a))-.707)<.01 else 1
        return shade(ROSE,key(a)*v*.93*cut,.06*max(0,cos(4*a-.3))**6*v)

    lathe(cell,[(y,0,z,w,r,v) for y,w,r,z,v in sections],wool,40)
    lathe(cell,[(y,0,0,w,d,v) for y,w,d,v in (
        (.433,.077,.069,.62),(.499,.055,.056,.88),(.533,.049,.052,.92),
        (.571,.049,.053,.82),(.601,.052,.054,.77),(.631,.052,.052,.57))],
        lambda a,v,_:shade(SKIN,v*(.62+.48*key(a))))
    # Sash tucked below the jacket, highlighted borders just above the skirt.
    rows = []
    for y,v,c in ((.036,.72,GILT),(.041,1.25,GILT),(.046,1.12,GILT),(.047,.43,ROSE),
                  (.066,.99,ROSE),(.093,.87,ROSE),(.111,1.12,ROSE),(.114,.57,GILT),
                  (.118,1.56,GILT),(.122,.77,GILT)):
        rows.append([(front(x,y,.005),gold(x*12,v) if c==GILT else shade(c,v)) for x in
                     (-.079,-.065,-.045,-.022,0,.022,.045,.065,.079)])
    fabric(cell,rows,False)
    rows = []
    heights = [.122,.149,.194,.23,.267,.306,.34,.389,.426,.45,.461,.469,.485]
    for y in heights:
        width = min(.082,.052+.105*(y-.122),.057+(.485-y)*.5)
        row = []
        for x,v in ((-width,.45),(-width*.76,.81),(-.021,1.08),(-.017,.68),(-.015,1.02),
                    (0,1.15),(.015,1.04),(.017,.69),(.022,.96),(.046,.87),(width,.52)):
            row.append((front(x,y,.006),shade(IVORY,v*(.77 if y>.395 else .97))))
        rows.append(row)
    fabric(cell,rows,False)
    # The two break lines sweep out from the waist to the notches. The
    # raised gold roll is wider than a pixel even in the full-length shot.
    for s in (-1,1):
        rows = []
        for y,inside,outside in (
            (.026,.069,.138),(.046,.065,.133),(.084,.055,.114),(.119,.05,.111),
            (.149,.051,.112),(.194,.056,.113),(.23,.06,.118),(.267,.064,.122),
            (.306,.067,.131),(.34,.068,.139),(.389,.067,.146),(.415,.064,.149),
            (.42,.063,.11),(.431,.06,.13),(.45,.056,.111),(.469,.052,.09),(.485,.05,.064)):
            row = []
            lower = y<.194
            for u,rise,v in ((0,.008,.47),(.072,.014,1.34),(.113,.012,.78),(.35,.011,1),
                             (.69,.012,.94),(.89,.016,.9),(.945,.019,1.46),(1,.012,.43)):
                x = s*(inside+(outside-inside)*u)
                piping = (lower and u<.12) or (not lower and u>.85)
                c = gold(6*x+5*y,v) if piping else shade(ROSE,v*(1.2 if u<.45 else .78),.039*v)
                row.append((front(x,y-(1-u)*max(0,.046-y)*1.1,rise),c))
            rows.append(row if s>0 else row[::-1])
        fabric(cell,rows,False)
        braid = []
        for dy,v in ((-.003,.49),(.002,1.61),(.006,1.16)):
            row = [(front(s*(.069+.069*u),.004+.022*u+dy,.022),gold(u,v)) for u in (0,.3,.55,.83,1)]
            braid.append(row if s>0 else row[::-1])
        fabric(cell,braid,False)
        # Tailored buttons sit above the double-breasted fronts.
        for x,y in ((.08,.087),(.079,.143),(.092,.20)):
            stud(cell,*front(s*x,y,.018),.012)
        # Spread collar and a gathered scarf cut with sloping ends.
        rows = []
        for y,inner,outer,z in ((.405,.025,.034,.111),(.425,.013,.059,.107),
                                (.455,.008,.062,.096),(.481,.025,.06,.076),(.504,.043,.052,.033)):
            row = [((s*(inner+(outer-inner)*u),y,z+.015*sin(pi*u)),shade(IVORY,v))
                   for u,v in ((0,.66),(.24,1),(.76,1.12),(1,.73))]
            rows.append(row if s>0 else row[::-1])
        fabric(cell,rows,False)
        rows = []
        for y,inner,outer,depth in ((.35,.031,.078,.016),(.358,.03,.08,.023),
                                   (.384,.026,.063,.036),(.403,.02,.048,.036),(.43,.004,.019,.032)):
            row = []
            for u,v in ((0,.56),(.1,.98),(.29,1.21),(.4,.94),(.49,.72),(.65,1.19),(.85,1.06),(1,.67)):
                x = s*(inner+(outer-inner)*u)
                row.append((front(x,y+(.43-y)*u*.26,depth+.011*v),shade(IVORY,v)))
            rows.append(row if s>0 else row[::-1])
        fabric(cell,rows,False)
    lathe(cell,[(y,0,.126,w,d,v) for y,w,d,v in (
        (.397,.013,.01,.49),(.402,.017,.017,.86),(.416,.018,.02,1.13),(.433,.016,.017,1.22),
        (.439,.011,.011,.79))],lambda a,v,_:shade(IVORY,v*(.62+.49*key(a))))


def build(parts):
    base = parts["Base"] = ({},[])
    for side,s in (("R",-1),("L",1)):
        leg(base,s)
        for limb in ("Upper","Lower"):
            cell = parts[limb+side] = ({},[])
            sleeve(cell,s,limb=="Upper")
    skirt(base)
    torso = parts["Jacket"] = ({},[])
    jacket(torso)
