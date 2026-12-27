# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/host_tailor.py
#  Description: Fit the presenter's satin skirt, jacket, sleeves and walking joints to the shared costume skin.
# ======================================================================================================================

from math import cos, pi, sin, sqrt, tau

from host_swatches import uv


def panel(cell, cloth, rows, *, loop=False, caps=False, flip=False, heights=None, repeats=1, round_joint=False, joints=()):
    """Stitch rings from hem to neck, sharing the normals across the back UV seam."""
    vertices, faces = cell
    n = len(rows[0])
    steps = n if loop else n-1
    grid = []
    for i, row in enumerate(rows):
        ring = []
        v = heights[i] if heights is not None else 1-i/(len(rows)-1)
        for j in range(n):
            left = row[j-1 if loop or j else 0]
            right = row[(j+1)%n if loop else min(j+1,n-1)]
            top = rows[min(i+1,len(rows)-1)][j]
            bottom = rows[max(0,i-1)][j]
            x,y,z = (r-l for l,r in zip(left,right))
            a,b,c = (t-d for t,d in zip(top,bottom))
            norm = (y*c-z*b,z*a-x*c,x*b-y*a)
            if i in joints:
                norm = -z, 0, x
            elif round_joint:
                # The overlapping knee and ankle rims belong to separate rigid
                # links. Keep their highlights continuous across the join.
                norm = norm[0], norm[1]*.35, norm[2]
            length = sqrt(sum(t*t for t in norm)) * (-1 if flip else 1)
            ring.append(tuple(row[j])+tuple(t/length for t in norm)+(1.,1.,1.))
        grid.append((ring,v))

    def index(point, u, v):
        key = point+tuple(uv(cloth,u,v))
        return vertices.setdefault(key,len(vertices))

    def emit(a,b,c):
        faces.extend((a,c,b) if flip else (a,b,c))

    for (lo,v0),(hi,v1) in zip(grid,grid[1:]):
        for j in range(steps):
            k = (j+1)%n
            u = (j*repeats%steps)/steps
            end = u+repeats/steps
            a,b = index(lo[j],u,v0),index(lo[k],end,v0)
            c,d = index(hi[k],end,v1),index(hi[j],u,v1)
            emit(a,b,c)
            emit(a,c,d)
    if caps:
        for sign,(points,_) in ((-1,grid[0]),(1,grid[-1])):
            # The closure has its own flat normal. Sharing the side normals
            # here makes the button faces and shoe soles look hollow.
            p,q,r = points[0],points[1],points[2]
            x,y,z = (q[i]-p[i] for i in range(3))
            a,b,c = (r[i]-p[i] for i in range(3))
            norm = (y*c-z*b,z*a-x*c,x*b-y*a)
            length = sign*sqrt(sum(t*t for t in norm))
            face = tuple(t/length for t in norm)+(1.,1.,1.)
            ring = [index(p[:3]+face,.5+.45*sin(tau*j/n),.5+.45*cos(tau*j/n)) for j,p in enumerate(points)]
            for j in range(2,n):
                if sign<0:
                    emit(ring[0],ring[j],ring[j-1])
                else:
                    emit(ring[0],ring[j-1],ring[j])


def shell(cell, cloth, profile, count=10, height=None, joints=(), length=1):
    angles = [tau*i/count-pi for i in range(count)]
    rows = [[(x+w*sin(a),y,z+d*cos(a)) for a in angles] for y,x,z,w,d in profile]
    # The leg links share a metre of skin UV. Each sleeve uses one strip
    # from shoulder to cuff, split at the hinge.
    if height is None:
        heights = [(profile[-1][0]-r[0])/(profile[-1][0]-profile[0][0]) for r in profile]
    else:
        heights = [(1-height-r[0])/length for r in profile]
    panel(cell,cloth,rows,loop=True,caps=True,heights=heights,round_joint=cloth=='skin',joints=joints)


def stud(cell, x,y,z,r):
    rows = []
    for d,k in ((-.47,.95),(.15,1),(.62,.54)):
        rows.append([(x-r*k*sin(i*tau/6),y+r*k*cos(i*tau/6),z+r*d) for i in range(6)])
    panel(cell,'gold',rows,loop=True,caps=True)


def skirt(cell):
    # Eight bias-cut flutes. Pull up the centre front to reveal the raspberry
    # facing. The hem leaves both knees free through a full walking stride.
    rows = []
    for y,w,d in ((.568,.274,.292),(.628,.269,.282),(.794,.235,.227),
                  (.916,.198,.158),(.984,.15,.122),(1.041,.086,.055)):
        row = []
        t = (1.041-y)/.473
        for j in range(80):
            a = tau*j/80-pi
            fold = cos(8*a+.54*sin(3*a)+.79*t-1.15)
            drape = 1+(.018+.094*t*t)*fold
            hem = (.018*sin(3*a+.5)+.027*cos(a)+.017*fold-.011*cos(4*a))*t**2
            # Keep the front pleats clear of the raised knee without
            # widening the skirt across the narrow landing.
            flare=(.018-.031*fold)*max(0,cos(a))**2*t*t
            row.append((w*drape*sin(a),y+hem,d*drape*cos(a)-.009*t+flare))
        rows.append(row)

    def lip(scale, rise):
        return [(x*scale,y+rise,z*scale) for x,y,z in rows[0]]

    panel(cell,'green',rows,loop=True,heights=(1,.87,.54,.29,.15,0),repeats=2)
    panel(cell,'gold',[lip(.984,-.006),lip(1.003,-.005),lip(1.001,.009)],loop=True,repeats=8)
    panel(cell,'pink',[lip(.984,-.006)]+[[(x*.976,y,z*.976) for x,y,z in r] for r in rows[1:5]],
          loop=True,flip=True,repeats=2)
    # Tucked underskirt at the pelvis, independent of the rotating jacket.
    shell(cell,'green',[(.849,0,0,.143,.079),(.915,0,0,.161,.107),(.985,0,0,.091,.06)],12)


def leg(parts, side, sign):
    # The kneecap is shared at the bend axis. Both pieces have the same
    # contour, UV and outward normal along that ring. Their hidden returns
    # turn inward at different rates so neither shell fights its neighbour.
    knee = (0,.003,.049,.052)
    thigh = parts['Thigh'+side] = ({},[])
    shell(thigh,'skin',[
        (-.45,0,.003,.016,.018),(-.436,0,.003,.034,.036),(-.421,0,.003,.044,.047),(-.405,*knee),
        (-.372,0,.004,.05,.053),(-.29,.004*sign,.003,.064,.068),
        (-.163,.002*sign,0,.075,.079),(-.088,0,0,.062,.065),(-.054,0,0,.040,.043)],
        height=.898,joints=(3,))
    ankle = (0,-.004,.034,.037)
    shin = parts['Shin'+side] = ({},[])
    shell(shin,'skin',[
        (-.405,0,-.003,.022,.019),(-.381,*ankle),(-.346,0,-.005,.031,.035),
        (-.306,0,-.005,.029,.032),(-.201,.002*sign,-.009,.041,.043),
        (-.132,.005*sign,-.014,.056,.057),(-.086,.005*sign,-.012,.056,.058),
        (-.042,.001*sign,-.002,.048,.049),(0,*knee),(.025,0,.002,.035,.036)],height=.493,joints=(1,8))
    shoe = parts['Foot'+side] = ({},[])
    # Local origin is the ankle, 112 mm above the sole. Broad heel and toe
    # pads sit on the same plane, with a curved arch between them.
    shell(shoe,'dark',[(y-.112,0,-.037,w,d) for y,w,d in (
        (0,.025,.023),(.008,.026,.024),(.073,.022,.023),(.088,.03,.03))],8)
    rows = []
    for z,w,lo,hi in ((-.072,.014,.092,.139),(-.05,.036,.08,.151),(-.028,.04,.076,.135),
                      (.014,.04,.05,.104),(.061,.039,.013,.073),(.085,.044,0,.065),
                      (.115,.048,0,.056),(.145,.038,0,.045),(.17,.023,.006,.037),(.182,.004,.015,.023)):
        rows.append([(-w*sin(a),lo+(hi-lo)*(.5+.5*cos(a))-.112,z) for a in (tau*j/10 for j in range(10))])
    panel(shoe,'dark',rows,loop=True,caps=True)
    shell(shoe,'skin',[(y-.112,0,z,w,d) for y,z,w,d in (
        (.047,.076,.029,.023),(.068,.051,.036,.047),(.09,.017,.034,.049),
        (.112,ankle[1],ankle[2],ankle[3]),(.137,-.004,.022,.023))],height=.112,joints=(3,))
    rows=[]
    for w,d,lift in ((.023,.014,0),(.023,.014,.006),(.016,.009,.006),(.016,.009,-.001)):
        rows.append([(x*w,.054+lift-.3*d*z-.112,.126+d*z) for x,z in ((-1,1),(1,1),(1,-1),(-1,-1))])
    panel(shoe,'gold',rows,loop=True)


def sleeve(cell, sign, upper):
    elbow = (0,0,.044,.045)
    if upper:
        # The last two rings tuck inside the shoulder yoke. Keep the sleeve
        # crown below the jacket rather than capping a ball above the pivot.
        profile = [(-.323,0,0,.014,.015),(-.307,0,0,.035,.036),(-.282,*elbow),
                   (-.219,0,-.003,.045,.047),(-.117,0,-.004,.05,.057),
                   (-.062,-.004*sign,0,.052,.062),(-.032,-.006*sign,0,.049,.058),
                   (-.017,-.008*sign,0,.041,.048),(.003,-.011*sign,0,.024,.037)]
    else:
        profile = [(-.23,0,0,.037,.039),(-.193,0,0,.036,.037),(-.12,0,0,.042,.041),
                   (-.067,0,0,.05,.05),(-.027,0,0,.046,.046),(0,*elbow),(.031,0,0,.027,.027)]
        shell(cell,'white',[(-.256,0,0,.033,.034),(-.237,0,0,.035,.036),(-.221,0,0,.034,.035)])
        for y in (-.208,-.18):
            stud(cell,.028*sign,y,.027,.009)
    shell(cell,'pink',profile,12,height=.99 if upper else .708,joints=(2 if upper else 5,),length=.54)

def jacket(cell):
    # A continuous satin underlap joins the bias-cut skirt inside the
    # jacket. It follows the torso even on the rising leg of a stair.
    shell(cell,'pink',[(-.079,0,0,.075,.053),(-.009,0,0,.129,.098),
                      (.038,0,0,.141,.114),(.061,0,0,.146,.115)],24)
    # Each section is waist-local height, half-width, half-depth and forward
    # displacement. Cut the shirt, raised notches and braid on the same form.
    sections = ((.052,.159,.129,0),(.089,.145,.114,0),(.129,.123,.098,0),(.172,.12,.094,0),
                (.215,.132,.102,.004),(.265,.155,.123,.013),(.308,.161,.129,.014))
    # Spread the upper rings into a continuous, structured jacket. The
    # shoulder slope and sleeve head meet at a tailored break above the dart.
    yoke = []
    # Extra rays are confined to the side seam, where the arm rolls out of
    # the sleeve. The large front and back panels stay deliberately coarse.
    rays = sorted([i*pi/12 for i in range(-12,12)] +
                  [s*(i+.5)*pi/12 for s in (-1,1) for i in range(4,8)])
    for y,w,d,z,extra,flare in [(*row,0,0) for row in sections] + [
            (.35,.165,.117,.009,.017,.21),(.37,.169,.109,.004,.036,.31),
            (.398,.171,.10,.002,.061,.48),(.423,.182,.09,0,.045,.49),
            (.443,.176,.084,0,.036,.48),(.457,.158,.079,0,.029,.39),
            (.467,.115,.068,0,.019,.36),(.485,.054,.054,0,0,0)]:
        row = []
        for a in rays:
            side = sin(a)
            row.append((side*(w+extra*side**4),y,z+d*cos(a)*(1+flare*side*side)))
        yoke.append(row)
    panel(cell,'pink',yoke,loop=True,caps=True,heights=[(.485-r[0][1])/.433 for r in yoke])

    def chest(row,x):
        for a,b in zip(row[16:24],row[17:25]):
            if x<=b[0]:
                return a[2]+(b[2]-a[2])*(x-a[0])/(b[0]-a[0])
        return 0

    def front(x,y,lift):
        for a,b in zip(yoke,yoke[1:]):
            if y<=b[0][1]:
                f = max(0,(y-a[0][1])/(b[0][1]-a[0][1]))
                return (x,y,chest(a,abs(x))*(1-f)+chest(b,abs(x))*f+lift)
        return (x,y,.048+lift)

    # Satin cummerbund with two horizontal edges and ivory shirt insert.
    for fabric,y0,y1 in (('gold',.095,.104),('pink',.104,.173),('gold',.173,.182)):
        panel(cell,fabric,[[front(.06*i,y,.009) for i in (-1,-.5,0,.5,1)] for y in (y0,(y0+y1)*.5,y1)])
    rows = []
    for y,w in ((.182,.052),(.215,.056),(.265,.069),(.308,.077),(.35,.08),(.396,.08),
                (.43,.076),(.454,.063),(.466,.05),(.485,.028)):
        rows.append([front(x*w,y,r) for x,r in ((-1,.008),(-.29,.011),(-.22,.015),(.22,.015),(.29,.011),(1,.008))])
    panel(cell,'white',rows)

    for sign in (-1,1):
        def strip(cloth, rows):
            panel(cell,cloth,rows,flip=sign<0)

        # The lower points frame the skirt and tuck under the lapels.
        trim = []
        for y,x in ((.021,.071),(.052,.064),(.089,.059),(.129,.052),(.172,.05),(.215,.052)):
            trim.append([front(sign*(x+u),y,.018) for u in (0,.008)])
        strip('gold',trim)
        strip('gold',[[front(sign*(.071+.086*u),.021+.034*u+d,.017) for u in (0,.25,.5,.75,1)]
                      for d in (0,.009)])
        strip('pink',[[front(sign*(x+u*(outer-x)),y+max(0,.055-y)*u,r) for u,r in
                       ((0,.016),(.42,.012),(.76,.01),(1,.004))]
                      for y,x,outer in ((.027,.078,.155),(.069,.068,.15),(.129,.059,.12),
                                        (.172,.056,.115),(.215,.058,.128))])
        # Strong lapel profile with a cut-in notch near the shoulder.
        panels, braid = [], []
        for y,inner,outer in ((.195,.051,.061),(.215,.053,.075),(.265,.062,.109),
                              (.308,.072,.129),(.35,.075,.142),(.396,.073,.153),
                              (.424,.067,.154),(.427,.065,.111),(.44,.062,.135),
                              (.454,.056,.111),(.466,.047,.085),(.482,.039,.059)):
            panels.append([front(sign*(inner+(outer-inner)*u),y,h) for u,h in
                           ((0,.013),(.48,.019),(.85,.018),(1,.014))])
            braid.append([front(sign*(outer-d),y,.022) for d in (.008,0)])
        strip('pink',panels)
        strip('gold',braid)
        strip('gold',[[front(sign*x,y,.023) for x in (.111,.131,.153)] for y in (.418,.424)])
        for x,y in ((.086,.099),(.077,.158),(.091,.217)):
            stud(cell,*front(sign*x,y,.024),.012)
        # Folded collar leaf and the two fluted tails of the blouse bow.
        strip('white',[[(sign*(inner+(outer-inner)*u),y,z+.014*sin(pi*u)) for u in (0,.45,1)]
                       for y,inner,outer,z in ((.409,.035,.056,.109),(.438,.012,.069,.107),
                                               (.464,.01,.064,.084),(.489,.03,.052,.047))])
        strip('white',[[front(sign*(inner+(outer-inner)*u),y+u*(.435-y)*.24,lift+r)
                        for u,r in ((0,0),(.21,.007),(.42,-.004),(.76,.009),(1,0))]
                       for y,inner,outer,lift in ((.349,.032,.079,.027),(.377,.023,.063,.044),
                                                  (.413,.011,.039,.045),(.433,.006,.021,.033))])
    shell(cell,'white',[(y,0,.134,w,w) for y,w in ((.397,.013),(.41,.019),(.431,.016),(.44,.01))],8)


def build(parts):
    skirt(parts.setdefault('Base',({},[])))
    jacket(parts.setdefault('Jacket',({},[])))
    for side,sign in (('R',-1),('L',1)):
        leg(parts,side,sign)
        for name in ('Upper','Lower'):
            sleeve(parts.setdefault(name+side,({},[])),sign,name=='Upper')
