# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/debt_sports.py
#  Description: Illustrate the Debt365 sport picker, fictional club badges and empty betting slip.
# ======================================================================================================================

from math import cos, sin, pi, tau

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageOps

from debt_studio import save, shades


S = 4
INK = "#101b34"
WHITE = "#fffff4"
BLUE = "#efffff #49cfff #1269e0 #173785"
GILT = "#9a3d05 #ffc51b #fffdd2 #ffce26 #c25906 #ffab07 #fff67d #c35000"
GOLD = "#ffffd5 #ffd637 #eb8507 #9c3700"
RED = "#ff9a60 #ff2843 #bc0324 #580623"


def path(*segments):
    """A pair is a corner. Six values draw a cubic from the previous point."""
    pts = []
    for p in segments:
        if len(p) == 2:
            pts.append(p)
        else:
            a, b = pts[-1]
            c, d, e, f, g, h = p
            for i in range(1, 21):
                t, u = i/20, 1-i/20
                pts.append((a*u**3+3*c*t*u**2+3*e*t*t*u+g*t**3, b*u**3+3*d*t*u**2+3*f*t*t*u+h*t**3))
    return pts


def ring(x, y, r, n=64, start=-pi/2, inner=1):
    return [(x+r*k*cos(start+i*tau/n), y+r*k*sin(start+i*tau/n))
            for i in range(n) for k in [1 if i%2 == 0 else inner]]


def px(seq):
    return tuple(round(v*S) for v in seq)


class Art:
    def __init__(self, w=96, h=96):
        self.im = Image.new("RGBA", px((w, h)))

    def paint(self, mask, palette, axis):
        box = mask.getbbox()
        if not box:
            return
        mask = mask.crop(box)
        if " " in palette:
            w, h = mask.size
            u = np.linspace(0, 1, w)[None, :]
            v = np.linspace(0, 1, h)[:, None]
            if axis == "r":
                t = np.hypot(u-.32, v-.24)*1.19
            else:
                t = u if axis == "x" else v
            patch = Image.fromarray(shades(t, palette).astype("uint8")).resize(mask.size)
            patch.putalpha(mask)
            self.im.alpha_composite(patch, box[:2])
        else:
            self.im.paste(palette, box, mask)

    def shape(self, pts, colour, axis="y", edge=None, width=1):
        mask = Image.new("L", self.im.size)
        ImageDraw.Draw(mask).polygon([px(p) for p in pts], 255)
        self.paint(mask, colour, axis)
        if edge:
            self.line(pts+[pts[0]], edge, width)

    def line(self, pts, colour, width):
        ImageDraw.Draw(self.im).line([px(p) for p in pts], colour, max(1, round(width*S)), "curve")

    def box(self, bounds, radius, colour, axis="y"):
        mask = Image.new("L", self.im.size)
        ImageDraw.Draw(mask).rounded_rectangle(px(bounds), round(radius*S), 255)
        self.paint(mask, colour, axis)

    def disc(self, x, y, r, colour, axis="r"):
        self.shape(ring(x,y,r), colour, axis)

    def place(self, layer, x=0, y=0, angle=0, shadow=0):
        part = layer.im.rotate(angle, Image.Resampling.BICUBIC, expand=True) if angle else layer.im
        pos = px((x, y))
        if shadow:
            shade = Image.new("RGBA", part.size, "#001621")
            shade.putalpha(part.getchannel("A").filter(ImageFilter.GaussianBlur(shadow*S)).point(lambda a:a*.64))
            self.im.alpha_composite(shade, px((x+shadow*.6, y+shadow*1.3)))
        self.im.alpha_composite(part, pos)


def football(a):
    a.disc(48, 48, 42, "#ffffff #ffffff #d5edff #789ecf #193b63")
    core = ring(45, 44, 16, 5, -1.33)
    outer = ring(48, 48, 39, 5, -1.33)
    base = ring(48, 48, 30, 5, -1.33)
    # Five foreshortened leather patches surround the face panel.
    for i, (x, y) in enumerate(outer):
        t = -1.33+i*tau/5
        def local(u,v):
            return (x+u*cos(t)-v*sin(t), y+u*sin(t)+v*cos(t))
        a.line([core[i], base[i]], "#41506a", 1.6)
        a.line([local(-4, 9), local(-4, 13), local(-6, 22)], "#41506a", 1.35)
        a.line([local(-4, -9), local(-4, -13), local(-6, -22)], "#41506a", 1.35)
        patch = [base[i],local(-5,-10),local(1,-11),local(3,0),local(1,11),local(-5,10)]
        a.shape(patch,"#485674 #14263e #020c21")
    a.shape(core, "#526487 #1e3452 #061327", edge="#091931", width=1.3)
    a.line(core[:2], "#7389a3", 1.3)


def horse(a):
    a.shape(path((61,15),(41,5,19,16,10,34),(24,29),(10,39,5,49,4,61),(16,52),
                 (10,63,9,74,11,83),(28,74),(20,89),(56,76),(44,43)),
            "#ffb757 #a73d18 #492035 #191932", edge="#381c2b")
    a.shape(path((14,27),(29,14,46,15,54,17),(34,11,19,20,14,27)), "#ffc76b")
    a.shape(path((56,16),(67,4),(66,25),(87,49),(84,61),(74,65),(53,49),(51,57),
                 (19,83),(20,46,30,22,56,16)), "#ffd16f #b2441b #47202d", edge="#4a1f25")
    a.shape(path((21,80),(21,47,33,18,53,16),(46,4),(58,9),(63,20),(74,30),(77,39),
                 (91,52),(87,62),(81,65),(74,64),(71,57),(53,51),(42,54,51,73,64,80),
                 (42,90),(24,87)), "#ffcf84 #e77a34 #a83a1d #422039", "r", "#44212b", 1.5)
    a.shape(path((23,76),(25,37,39,21,53,18),(32,42,37,49,23,76)), "#ffda90 #cf6634")
    a.shape(path((40,82),(50,74),(41,49,49,56,51,44),(34,49,32,68,40,82)), "#b83c20 #652236")
    a.shape([(49,7),(57,16),(53,16)], "#74283a")
    a.shape([(62,21),(73,30),(78,41),(90,52),(86,57),(73,42)], "#fff6d1 #ffad6e")
    a.shape([(56,31),(66,30),(64,35),(60,35)], "#1d1629")
    a.disc(62,32,1.15,WHITE)
    a.disc(84,54,2.4,"#48192b")
    a.line([(77,61),(84,60),(87,58)], "#582331", 1.3)
    for strap in [[(44,21),(56,47),(73,54)],[(55,45),(70,25)],[(70,56),(81,44)]]:
        a.line(strap,INK,4.5)
        a.line(strap,"#eca638",1.6)
    a.disc(55,46,5,GOLD)
    a.disc(55,46,2.5,INK)
    a.line(path((56,47),(57,76,82,62,77,54)), "#f7a537", 2.1)


def tennis(a):
    a.disc(48,48,42,"#ffffaf #f6ff31 #c6ec07 #7db400 #276a35")
    for seam in [path((10,31),(48,58,61,26,80,21)), path((24,82),(32,55,66,39,89,57))]:
        a.line(seam,"#679827",6.2)
        a.line(seam,"#fffde6",4.7)
    a.line(path((22,20),(28,14,34,12,41,11)),"#ffffdf",2.4)


def darts(a):
    a.disc(43,53,39,"#ffffff #bccfe0 #394b64 #95b3cb","y")
    a.disc(43,53,37,INK)
    for r, pair in [(31,("#e8283c","#15bd91")),(27,("#182743","#ffe4b0")),
                    (19,("#e8283c","#15bd91")),(15,("#182743","#ffe4b0"))]:
        points=ring(43,53,r,20,-pi*.55)
        for i,p in enumerate(points):
            a.shape([(43,53),p,points[(i+1)%20]], pair[i%2])
    for p in ring(43,53,34.3,20):
        a.disc(*p,1,WHITE)
    a.disc(43,53,7,"#13b28c")
    a.disc(43,53,4.2,"#ff3834")
    a.shape([(42,54),(55,38),(80,14),(84,19),(58,43)], "#cdeefe #f6ffff #35557f", edge=INK)
    a.line([(56,38),(75,19)], "#34bbff", 2)
    a.shape([(68,26),(69,14),(81,4),(82,18),(92,20),(81,30)], RED, edge="#802137")
    a.shape([(68,26),(82,18),(92,20),(80,24)], "#ff9775")
    a.line([(71,18),(79,10)], "#ffb6a0", 1.5)


def cricket(a):
    bat=Art(32,96)
    bat.box((12,2,20,51),3,"#103b5d #029784 #81ffdd #03796b #0f325d","x")
    for y in range(6,33,4):
        bat.line([(12,y),(20,y+1)], "#0a594f", 1.2)
    bat.shape([(5,39),(12,32),(20,32),(27,39),(27,88),(21,92),(6,92)],
              "#fffddb #f1ad4c #9a502b",edge="#653524")
    bat.shape([(5,39),(12,32),(19,32),(23,39),(23,92),(5,92)],
              "#f2aa4b #ffe299 #fffcd4 #f2b05a","x")
    bat.line([(8,41),(8,89)],"#ffeeba",1.6)
    bat.box((5,45,23,64),1,INK)
    for y in (44,49,63):
        bat.shape([(5,y),(14,y+3),(23,y),(23,y+3),(14,y+6),(5,y+3)],"#f94438")
    bat.shape(ring(14,56,5,8,inner=.44),WHITE)
    a.place(bat,3,1,-39)
    a.disc(69,69,21,"#ff9475 #ef1b27 #a00020 #560327")
    for x in (80,83):
        a.line(path((x,53+(x-80)),(x-15,53,x-27,66,x-26,82+(x-80))),"#ffe7a2",1.15)
    a.line(path((72,52),(66,53,61,56,59,59)),"#ffd4c0",1.3)


def boxing(a):
    def glove():
        g=Art(49,77)
        g.box((8,50,42,74),5,"#6e0025 #ff182b #ff6350 #cf0d27 #540525","x")
        g.box((9,55,41,69),2,"#c6cace #fffeee #cb9c91","x")
        g.box((15,58,34,66),1,INK)
        g.shape([(18,64),(25,59),(32,60),(25,63)],WHITE)
        g.shape(path((9,52),(3,44,2,31,3,20),(4,6,11,2,24,2),(44,2,48,12,46,32),
                     (42,48),(39,53),(33,55,19,56,9,52)),RED,"r","#610b29",1.5)
        g.line(path((6,24),(6,8,15,5,25,6)), "#ffb991", 2)
        g.shape(path((42,21),(25,15,20,27,22,35),(29,48),(32,54,45,49,46,39),(48,28,46,23,42,21)),
                "#ff463d #d30924 #680127","r","#870f24",1)
        g.line(path((23,31),(30,24,34,25,39,25)), "#ff846a", 1.6)
        g.line(path((8,43),(12,48,21,50,27,49)), "#900a28", 2.5)
        return g
    back=glove()
    back.im=ImageOps.mirror(back.im)
    a.place(back,32,4,13)
    a.place(glove(),0,8,-19,1.3)


def controller(a):
    for x in [15,60]:
        a.box((x,15,x+21,36),5,INK)
    outline=path((22,18),(36,18),(40,21),(56,21),(60,18),(74,18),(86,20,88,35,92,64),
                 (95,83,83,86,75,78),(62,64),(34,64),(21,78),(12,86,1,82,4,64),
                 (8,35,10,20,22,18))
    a.shape(outline,"#5676a7 #112142 #2e3569 #07112a",edge=INK,width=1.5)
    a.shape([(x,y-(y-18)*.1) for x,y in outline],"#ffffff #d9e7fc #96aed3 #485e94")
    a.line(path((9,53),(13,28,12,21,25,21)),WHITE,2)
    a.box((37,23,59,34),3,"#263454 #132843")
    a.box((41,32,55,34),1,"#48e7ff")
    for x in (34,62):
        a.disc(x,54,10,"#526f95 #fff6f6","y")
        a.disc(x,54,8.9,INK)
        a.disc(x,53,6.2,"#617e96 #13203a")
    a.box((14,32,34,39),1,INK)
    a.box((20.5,25.5,27.5,45.5),1,INK)
    a.line([(15,33),(21,33),(21,27)], "#507195", 1)
    for x,y,col in [(72,27,GOLD),(64,35,BLUE),(80,35,RED),(72,43,"#9cfff6 #02bf76 #027059")]:
        a.disc(x,y,5,INK)
        a.disc(x,y-.4,3.9,col)


def trophy(a):
    for side in [-1,1]:
        grip=path((22,22),(1,19),(6,42,22,52,29,51),(27,43),(12,39,10,26,13,25),(26,27))
        a.shape([(48+side*(x-48)*.92,y) for x,y in grip],GILT,edge="#ae5305")
    a.box((41,47,55,73),3,GILT,"x")
    a.shape(path((20,13),(76,13),(73,41,66,55,48,60),(30,55,23,41,20,13)),GILT,"x","#d77e00")
    a.box((18,9,78,16),3,GOLD)
    a.line([(22,11),(74,11)],WHITE,1.5)
    a.shape(ring(48,33,14,10,inner=.49),"#fffcce #ffe246",edge="#b25709",width=1.6)
    a.box((38,58,58,63),2,GOLD)
    a.shape([(42,66),(54,66),(66,74),(30,74)],GILT,"x")
    a.box((26,72,70,88),2,"#62423d #221322")
    a.box((22,85,74,90),1,GILT,"x")
    a.box((35,75,61,83),1,"#fffbd1 #ffa622")
    a.line([(39,79),(57,79)], "#ad5e18", 1.5)
    a.shape(ring(31,14,11,8,inner=.22),WHITE)


def sports():
    sheet=Art(8*96,96)
    for i,draw in enumerate([football,horse,tennis,darts,cricket,boxing,controller,trophy]):
        cell=Art()
        draw(cell)
        sheet.place(cell,i*96)
    save(sheet.im,"sports",8*96)


def crests():
    # Each club has a different field and charge. Avoid lettering at list scale.
    sheet=Art(12*96,96)
    pointed=path((10,17),(48,5),(86,17),(84,55,76,76,48,91),(20,76,12,55,10,17))
    flat=path((10,8),(86,8),(86,48),(86,67,74,82,48,91),(22,82,10,67,10,48))
    banner=[(9,8),(27,16),(48,5),(69,16),(87,8),(82,64),(48,91),(14,64)]
    roundel=ring(48,48,42)
    ivory,yellow,red,blue="#fffcda","#ffd53e","#e82039","#0c4097"
    kits=[(pointed,red,ivory),(roundel,"#1ca7dc",ivory),(banner,"#211836",yellow),
          (flat,"#13603e",ivory),(roundel,"#5a3288","#ffd566"),(pointed,blue,ivory),
          (flat,"#fc8e25",INK),(banner,"#8f1044",ivory),(pointed,"#0c5459","#8cffff"),
          (roundel,red,ivory),(flat,"#142642",yellow),(roundel,"#1c73bf",ivory)]
    for i,(border,bg,fg) in enumerate(kits):
        a=Art()
        a.shape(border,WHITE)
        def inset(k,colour):
            a.shape([(48+(x-48)*k,48+(y-48)*k) for x,y in border], colour)
        inset(.90,bg)
        if i==0:
            for x in (30,48,66):
                a.shape([(x-6,36),(x+6,36),(x+6,58),(x,80-abs(48-x)),(x-6,58)],fg)
            a.shape(ring(48,24,10,10,inner=.47),yellow)
        elif i==1:
            inset(.72,fg)
            inset(.63,bg)
            for y in (42,55):
                a.line([(25,y),(36,y-6),(48,y),(60,y-6),(71,y)],fg,6)
        elif i==2:
            inset(.79,fg)
            a.shape([(26,33),(48,43),(70,33),(63,48),(48,55),(33,48)],bg)
            a.shape([(34,54),(48,60),(62,54),(48,73)],bg)
        elif i==3:
            a.box((16,15,80,29),0,fg)
            a.shape([(48,32),(26,54),(37,54),(23,66),(43,66),(43,76),
                     (53,76),(53,66),(73,66),(59,54),(70,54)],fg)
        elif i==4:
            for p in ring(48,48,31,12):
                a.disc(*p,2.5,fg)
            a.shape([(25,34),(38,43),(48,28),(58,43),(71,34),(64,57),(32,57)],fg)
            a.line([(33,63),(63,63)],fg,5)
        elif i==5:
            a.shape([(19,43),(67,17),(81,22),(80,34),(26,63)],fg)
            a.shape(ring(54,60,14,8,inner=.4),yellow)
        elif i==6:
            a.shape([(17,16),(48,16),(48,47),(17,47)],fg)
            a.shape([(48,47),(79,47),(75,64),(48,82)],fg)
            for x,y in [(63,31),(34,59)]:
                a.shape(ring(x,y,11,8,inner=.42),fg)
        elif i==7:
            a.shape([(24,31),(35,31),(35,37),(42,37),(42,29),(54,29),(54,37),
                     (61,37),(61,31),(72,31),(72,45),(67,45),(67,63),(29,63),(29,45),(24,45)],fg)
            a.box((41,48,55,68),7,bg)
            a.disc(48,20,5,yellow)
        elif i==8:
            a.shape([(44,14),(65,18),(49,40),(69,40),(35,76),(44,51),(26,51)],fg)
        elif i==9:
            inset(.70,fg)
            a.shape(ring(48,48,31,12,inner=.59),bg)
            a.disc(48,48,11,fg)
            a.disc(48,48,6,bg)
        elif i==10:
            for x in (28,48,68):
                a.shape(ring(x,25,8,10,inner=.52),fg)
            a.shape([(32,36),(46,48),(46,66),(23,54)],fg)
            a.shape([(64,36),(50,48),(50,66),(73,54)],fg)
        else:
            inset(.73,fg)
            inset(.61,bg)
            a.shape(ring(48,48,24,10,inner=.47),fg)
        sheet.place(a,i*96)
    save(sheet.im,"crests",12*96)


def ticket(colour):
    paper=Art(110,138)
    edge=[(13,10),(97,10),(97,123)]
    for x in range(94,12,-6):
        edge.extend([(x,127),(x-3,123)])
    paper.shape(edge,"#fffdeb #f2f0d9 #c2dbd2",edge="#f7ffeb")
    paper.box((18,15,92,39),1,colour)
    paper.shape(ring(31,27,10,10,inner=.49),"#ffdb38")
    for y,x in [(23,84),(30,72)]:
        paper.box((45,y,x,y+3),.6,"#f5fff2")
    for y in (46,62,78):
        paper.box((20,y,30,y+10),1,colour)
        paper.box((21.5,y+1.5,28.5,y+8.5),.5,"#f5fff2")
        paper.line([(36,y+2),(66,y+2)],"#457377",2.8)
        paper.line([(36,y+8),(55,y+8)],"#90a9a1",2.4)
        paper.box((73,y,90,y+9),1,colour)
    for x in range(18,91,6):
        paper.line([(x,96),(x+3,96)],"#699d97",1.4)
    for i,width in enumerate([2,1,2,3,1,1,2,2,1,3,1,2,1,1,3,1,1,2]):
        x=20+4*i
        paper.box((x,103,x+width,117),0,"#234e52")
    return paper


def slip():
    a=Art(288,168)
    for x,y,r in [(40,84,11),(245,76,9),(227,114,5),(54,22,4),(100,12,5)]:
        a.shape(ring(x,y,r,8,inner=.28),"#92d1b6")
    a.place(ticket("#18619a #304678"),41,3,15,3.7)
    a.place(ticket("#0caa77 #015e57"),87,-2,-12,4)
    pen=Art(42,150)
    pen.box((11,8,31,31),5,"#cb3246 #ff9988 #f95053 #c62a3d","x")
    pen.box((11,26,31,111),1,"#ac4302 #ff9702 #fff259 #e26801","x")
    for x,c in [(11,"#ffd636"),(17,"#ffee6a"),(25,"#e88403")]:
        pen.shape([(x,29),(x+6,29),(x+6,111),(x+3,115),(x,111)],c)
    for y in (20,24,28):
        pen.box((10,y,32,y+4),1,"#668494 #fffded #a0d8d7 #305168","x")
        pen.line([(11,y),(31,y)],"#1e434e",.75)
    pen.shape([(11,111),(14,115),(17,111),(21,115),(25,111),(28,115),(31,111),(21,141)],
              "#e79d68 #ffedc2 #bc672b","x")
    pen.shape([(18,132),(24,132),(21,141)],INK)
    a.place(pen,121,16,-40,3.7)
    save(a.im,"slip",288)


if __name__ == "__main__":
    sports()
    crests()
    slip()
