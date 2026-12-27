# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/debt_prizes.py
#  Description: Draw the four enamel prize emblems for the Debt365 desktop catalogue.
# ======================================================================================================================

from math import sin, cos, pi, tau, radians
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter


OUTPUT = Path(__file__).resolve().parents[3] / 'Interfaces/Desktop/art'
S = 3
SIZE = 360*S, 300*S
BRASS = '72240a f89406 fff473 fffff5 ffbd16 b85306 ffa60c fffff7 ffc825 8a2404'
GOLD = 'fffece ffe845 fca014 ad3802 743005 e89709 ffff80'
COPPER = '3e0611 801a06 b34d04 e48807 ffdf43 ffa718 941d02 560d03'
YELLOW = 'fffaaa ffce0d f98c05 df4400 85120b'
NICKEL = '223447 8198ac f5ffff 9aacc8 415377 0d1225 536a9a e8feff 7a89aa 1c2647'
STEEL = 'cbdcf1 647896 475472 1b2343 0a0f22 6f85a4'
BLUE = 'f5ffff 7dfdff 16d5ff 048de7 18389f 061446'
RED = '761829 f10e21 ff6241 ffc198 ff1917 cd0424 750017 2c021c'
IVORY = '8680aa fff4c7 ffffff fffedf ecbea5 a6696e 592345'
BERRY = 'ffe4ff ff6bed ff00a9 de005f 83002c'
DARK = '240723'
BLACK = '070f21'
LIGHT = 'fffecb'


def colours(ramp):
    return [tuple(bytes.fromhex(c)) for c in ramp.split()]


def paint(mask, ramp, axis='v', blur=0):
    if blur:
        mask = mask.filter(ImageFilter.GaussianBlur(blur*S))
    box = mask.getbbox()
    if not box:
        return
    x,y,x2,y2 = box
    mask = mask.crop(box)
    rgb = colours(ramp)
    if len(rgb)==1:
        layer = Image.new('RGBA',mask.size,rgb[0])
    else:
        u = np.linspace(0,1,x2-x,dtype=np.float32)[None,:]
        v = np.linspace(0,1,y2-y,dtype=np.float32)[:,None]
        if axis=='r':
            t = np.hypot(u-.34,v-.25)*1.08
        elif axis=='o':
            t = (np.arctan2(v-.5,u-.5)/tau+.65)%1
        elif axis=='h':
            t = u+v*.0
        elif axis=='d':
            t = u*.57+v*.43
        elif axis=='b':
            t = .50+.5*(v-u)
        else:
            t = v+u*.0
        channel = np.linspace(0,1,len(rgb))
        layer = Image.fromarray(np.stack([np.interp(t,channel,c) for c in zip(*rgb)],axis=-1).astype('uint8'))
    layer.putalpha(mask)
    canvas.alpha_composite(layer,(x,y))


class Die:
    def __init__(self,x=0,y=0,angle=0,w=1,h=1):
        self.x,self.y = x,y
        self.c,self.s = cos(radians(angle)),sin(radians(angle))
        self.w,self.h = w,h

    def at(self,x,y):
        return self.x+x*self.w*self.c-y*self.h*self.s, self.y+x*self.w*self.s+y*self.h*self.c

    def path(self,points):
        return [(round(x*S),round(y*S)) for x,y in (self.at(*p) for p in points)]

    def fill(self,points,ramp,axis='v',opacity=255,blur=0):
        mask = Image.new('L',SIZE)
        ImageDraw.Draw(mask).polygon(self.path(points),opacity)
        paint(mask,ramp,axis,blur)

    def stroke(self,points,width,colour,opacity=255):
        path = self.path(points)
        ImageDraw.Draw(canvas).line(path,(*colours(colour)[0],opacity),round(S*width),joint='curve')

    def disc(self,x,y,r,ramp,axis='v',opacity=255,blur=0):
        self.fill([(x+r*a,y+r*b) for a,b in CIRCLE],ramp,axis,opacity,blur)

    def arc(self,x,y,r,start,end,width,colour):
        self.stroke([(x+r*cos(a),y+r*sin(a)) for a in np.linspace(radians(start),radians(end),52)],width,colour)

    def star(self,x,y,r,points=5,inner=.49,angle=-90):
        return [(x+r*cos(a)*f,y+r*sin(a)*f)
                for j in range(2*points) for a,f in
                [(pi*j/points+radians(angle),inner if j%2 else 1)]]

    def medallion(self,x,y,r):
        self.disc(x,y+4,r+1,DARK)
        for scale,ink in ((1,BRASS),(.953,GOLD),(.902,COPPER),(.865,BRASS),(.842,YELLOW)):
            self.disc(x,y,r*scale,ink,'o' if ink==BRASS else 'd')
        self.arc(x,y,.97*r,201,265,2.3,'ffffeb')
        self.arc(x,y,.91*r,22,65,1.8,'ffed57')

    def gem(self,x,y,r):
        outline = self.star(x,y,r)
        self.fill(self.star(x,y+3,r*1.07),DARK)
        self.fill(self.star(x,y,r*1.06),LIGHT)
        for i in range(10):
            shades=('fffad7','fa9f00','ca5808','ff9907','ffd21a','fff88c','e67304','ffbf0c','fff194','fffedb')
            self.fill([(x,y),outline[i],outline[(i+1)%10]],shades[i])

    def spark(self,x,y,w):
        self.disc(x,y,.63*w,'fff693',opacity=144,blur=.24*w)
        self.fill(self.star(x,y,w,4,.15),'ffffff')
        self.fill(self.star(x,y,w*.45,4,.10,-45),'fffbd4')


CIRCLE = [(cos(tau*i/120),sin(tau*i/120)) for i in range(120)]
scene = Die()


def bolts(d,r,n,size):
    for i in range(n):
        x,y = r*cos(i*tau/n),r*sin(i*tau/n)
        d.disc(x,y+1,size+1,BLACK)
        d.disc(x,y,size,'ffffff c3eaef 364683 00051f','r')


def pearl(x,y,r):
    scene.disc(x,y+5,r,'14051a',opacity=170,blur=3)
    scene.disc(x,y,r,'ffffff effdff e1e6ff ab89f5 6639aa f9c6ff','r')
    scene.arc(x,y,r*.97,100,265,1.3,'fffde4')
    scene.disc(x-r*.37,y-r*.39,r*.18,'ffffff')


def payday():
    for x,y,n,r in ((251,198,8,77),(81,203,5,64),(269,237,3,67)):
        pile=Die(x,y,-4 if x==81 else 5,1,.41)
        for i in range(n):
            h=-i*16/.41
            pile.disc(0,h+34,r+1,DARK)
            pile.disc(0,h+29,r,BRASS,'h')
            pile.fill([(-r,h+28),(r,h+28),(r,h),(-r,h)],BRASS,'h')
            for j in range(20):
                a=pi*j/20
                u,v=r*cos(a),h+r*sin(a)
                pile.stroke([(u,v),(u,v+27)],1.5,'ac4503')
            pile.disc(0,h,r,GOLD)
            pile.arc(0,h,r,0,180,2.5,'fff49c')
        pile.medallion(0,h,r)
        pile.gem(0,h,.61*r)

    d = Die(133,158,26,.87,1)
    d.disc(6,8,121,'120620',opacity=210,blur=7)
    for x in range(19,0,-3):
        d.disc(x,0,119,BRASS)
    for i in range(-16,17):
        a=i*pi/34
        x,y=119*cos(a),119*sin(a)
        d.stroke([(x,y),(x+18,y)],1.9,'984600')
    d.medallion(0,0,120)
    d.disc(0,0,100,'ffec50 ffca08 ef8200 b04a00','r')
    for i in range(12):
        a=i*pi/6
        d.fill([(cos(a+t)*r,sin(a+t)*r) for t,r in ((-.17,56),(0,96),(.17,56))],
               'fff8a8 ffc124 d46600','d')
    d.disc(0,0,70,COPPER)
    d.disc(0,0,67,BRASS,'o')
    d.disc(0,0,59,'933202 d15b00 ff9900','d')
    d.gem(0,0,54)
    for x,y,r in ((80,59,34),(216,67,15),(316,95,26),(63,221,18),(160,268,19)):
        scene.spark(x,y,r)

def pink():
    pearl(75,65,38)
    pearl(267,227,39)
    pearl(311,200,17)
    d = Die(177,150,-16)
    def ticket(k,y):
        w,h = 134-k,85-k
        return [(-w+9,-h+y),(w-9,-h+y),(w,-h+9+y),(w,h-9+y),(w-9,h+y),
                (-w+9,h+y),(-w,h-9+y),(-w,-h+9+y)]
    d.fill(ticket(0,15),DARK,opacity=195,blur=6)
    d.fill(ticket(0,9),'330129 83042d b43f0c 5e0a35','h')
    d.fill(ticket(0,5),BRASS,'h')
    d.fill(ticket(0,1),DARK)
    d.fill(ticket(0,0),BRASS,'d')
    d.fill(ticket(6,0),'56001f d7005f ff7bcf','h')
    d.fill(ticket(9,0),'fff1fc ff8adf fc0095 b80057 64062a','d')
    d.fill([(-122,74),(0,-14),(122,74)],'920036')
    d.fill([(-122,74),(0,-9),(122,74)],GOLD,'h')
    d.fill([(-118,74),(0,-3),(118,74)],'ffa5d3 fe1487 a80452','d')
    flap=[(-127,-71),(-118,-78),(119,-78),(127,-71),(12,29),(0,33),(-12,29)]
    d.fill([(x,y+8) for x,y in flap],DARK,opacity=190,blur=4)
    d.fill([(x,y+4) for x,y in flap],DARK)
    d.fill(flap,BRASS,'h')
    d.fill([(-120,-73),(120,-73),(9,23),(0,26),(-9,23)],BERRY)
    d.fill([(-120,-73),(70,-73),(-87,-46)],'fffef7',opacity=130)
    d.stroke([(-111,-68),(0,17),(111,-68)],1.5,'ffb8f9')
    d.stroke([(-122,62),(-122,-45)],2.1,'ffd5f6')
    for i in (-1,1):
        d.fill([(i*7,34),(i*20,88),(i*34,75),(i*56,78),(i*36,24)],BRASS)
        d.fill([(i*14,36),(i*23,80),(i*33,69),(i*49,71),(i*34,25)],'520026 da052e 7b002e')
    d.disc(0,22,48,DARK,opacity=200,blur=4)
    d.fill(d.star(0,17,50,22,.91),GOLD,'o')
    d.medallion(0,17,43)
    d.disc(0,17,35,'ffa665 e70523 b00024 430424','r')
    d.gem(0,17,29)
    pearl(39,223,24)
    pearl(87,247,34)
    pearl(139,250,14)
    pearl(332,128,19)
    for x,y,w in ((38,107,22),(78,224,17),(315,46,19),(255,240,22),(145,134,18)):
        scene.spark(x,y,w)


def vault():
    d = Die(162,146,-12,.86,1)
    for x in (47,40,33,26,19,12,5):
        d.disc(x,6,137,DARK)
        d.disc(x,3,135,NICKEL)
    d.arc(40,4,134,-71,-30,2,LIGHT)
    for angle in (-29,23):
        k=Die(287,150+angle*2,-12)
        k.fill([(-18,-26),(24,-26),(29,-19),(29,21),(21,29),(-18,29)],BLACK)
        k.fill([(-18,-23),(24,-23),(26,-20),(26,22),(22,24),(-18,24)],BRASS,'h')
        k.fill([(-18,-18),(26,-18),(26,18),(-18,18)],NICKEL,'h')
    d.disc(0,2,137,DARK)
    for r,shade,axis in [(135,BRASS,'o'),(130,NICKEL,'o'),(123,BLACK,'v'),(121,STEEL,'d'),
                         (99,'050b23','v'),(94,BRASS,'o'),(89,BLACK,'v'),(85,NICKEL,'o'),(78,STEEL,'v')]:
        d.disc(0,0,r,shade,axis)
    d.arc(0,0,128,196,280,3,'e8ffff')
    bolts(d,110,20,6)
    for i in range(40):
        k=i*pi/20
        d.stroke([(r*cos(k),r*sin(k)) for r in (73,63 if i%5==0 else 69)],2.3,'9ed6fa')
    d.disc(-7,5,69,BLACK)
    d.disc(-8,-1,67,GOLD)
    d.disc(-8,-1,61,BRASS,'o')
    d.disc(-8,-1,52,'852506 f9b328')
    d.disc(-8,-1,49,'10132f 3c4863','d')
    for j in range(5):
        angle = j*tau/5-.8
        def arm(r,b):
            return (-8+r*cos(angle)-b*sin(angle),-1+r*sin(angle)+b*cos(angle))
        spoke = [arm(12,-10),arm(58,-8),arm(58,8),arm(12,10)]
        d.fill([(x,y+4) for x,y in spoke],DARK)
        d.fill(spoke,BRASS,'h' if abs(sin(angle))>.7 else 'v')
        d.stroke([arm(13,-6),arm(57,-4)],2.5,LIGHT)
        x,y=arm(60,0)
        d.disc(x,y+2,11,DARK)
        d.disc(x,y,10,'fffce5 ffe965 f88700 721b02','r')
    d.medallion(-9,-2,29)
    d.disc(-9,-2,20,'b4fdff 227281 03254c 100d1e','r')
    d.disc(-9,-6,7,BLACK)
    d.fill([(-10,-6),(-15,9),(-3,9),(-8,-6)],BLACK)
    for x,y,w in ((94,42,28),(224,47,12),(290,118,21),(141,88,15),(98,230,16),(197,257,20)):
        scene.spark(x,y,w)


def rocket():
    d = Die(190,143,-40,.96,.96)
    def shell(points,ramp,axis='v',rim=2.8):
        d.fill(points,ramp,axis)
        d.stroke(points+[points[0]],rim,DARK)

    flame=[(-91,-21),(-131,-22),(-122,-14),(-190,-17),(-163,-9),(-218,1),
           (-158,10),(-184,16),(-123,16),(-138,25),(-95,22)]
    d.fill(flame,'ff2921',opacity=215,blur=7)
    d.fill(flame,'e62108 ff2d02 ffc000 fff91b','h')
    d.fill([(-99,-14),(-163,-11),(-138,-5),(-199,1),(-128,7),(-156,12),(-93,14)],
           'ffac00 fffd28 fffff1','h')
    d.fill([(-99,-8),(-166,0),(-100,9)],'ffffff')
    for side in (-1,1):
        def wing(points):
            return [(x,y*side) for x,y in points]
        shell(wing([(-82,20),(-131,74),(-125,81),(-75,70),(-24,62),(13,38),(0,18)]),RED)
        d.fill(wing([(-122,76),(-80,63),(-33,57),(-17,44),(-79,57)]),GOLD)
        d.stroke(wing([(-122,71),(-95,41),(-82,32)]),3,'ffce7a')
    shell([(-110,-29),(-97,-32),(-62,-18),(-62,18),(-97,32),(-110,29)],NICKEL)
    shell([(-117,-34),(-106,-34),(-106,34),(-117,34)],BRASS)
    shell([(-88,-27),(-64,-34),(8,-48),(52,-44),(97,-30),(166,-2),(168,2),
           (92,34),(38,47),(-18,46),(-63,36),(-88,27)],IVORY)
    d.fill([(-72,-32),(6,-44),(69,-36),(130,-14),(80,-8),(-74,-17)],'fffeed',opacity=170)
    shell([(85,-35),(124,-25),(156,-12),(171,-3),(174,2),(146,17),(110,28),(85,35),
           (71,19),(68,0),(71,-18)],RED)
    d.fill([(90,-29),(137,-17),(160,-8),(113,-17),(88,-19)],'ffefc6')
    shell([(81,-36),(91,-32),(80,-19),(77,-1),(81,20),(91,32),(81,36),
           (68,19),(64,0),(68,-18)],BRASS,rim=1.8)
    shell([(-77,-30),(-57,-37),(-67,-13),(-67,15),(-57,37),(-77,30),(-84,12),(-84,-13)],BRASS,rim=1.8)
    d.disc(19,4,39,DARK,opacity=170,blur=4)
    d.medallion(19,0,38)
    d.disc(19,0,32,BLACK)
    d.disc(19,0,28,BLUE,'r')
    d.arc(19,0,24,21,95,3,'89f7ff')
    d.disc(10,-10,6,'ffffff')
    d.disc(22,-16,3,'ffffff')
    shell([(-32,-4),(-63,-12),(-127,-10),(-150,-4),(-137,6),(-62,11),(-32,4)],RED)
    d.stroke([(-131,-6),(-76,-8),(-44,-4)],2.5,LIGHT)
    for x,y,r in ((42,111,12),(83,57,22),(21,205,8),(261,239,17),(318,175,13)):
        scene.fill(scene.star(x,y,r*1.1),COPPER)
        scene.fill(scene.star(x,y-2,r),GOLD)
    for x,y,r in ((112,74,12),(261,76,18),(296,203,14),(132,225,17),(64,170,13)):
        scene.spark(x,y,r)


if __name__=='__main__':
    OUTPUT.mkdir(exist_ok=True,parents=True)
    for i,draw in enumerate((payday,pink,vault,rocket),1):
        canvas=Image.new('RGBA',SIZE)
        draw()
        target=OUTPUT/f'debt-prize{i}.png'
        temp=target.with_suffix('.png.tmp')
        canvas.resize((360,300),Image.Resampling.LANCZOS).save(temp,'PNG')
        temp.replace(target)
        print(target,flush=True)
