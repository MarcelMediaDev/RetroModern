# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/debt_slots.py
#  Description: Illustrate the six fictional slot jackets for Debt365 at twice their desktop size.
# ======================================================================================================================

from math import cos, sin, tau, pi
from pathlib import Path
from random import Random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import debt_prizes as ink
from debt_prizes import Die, S, DARK, LIGHT, BRASS, GOLD, NICKEL, BLACK, BLUE, scene, OUTPUT
from tickets import gradient


TNRF = Path(__file__).resolve().parents[3]
FONTS = TNRF / 'Interfaces/Fonts'
HEAVY = FONTS / 'Lato-Bold.ttf'
SERIF = FONTS / 'PTSerif-Bold.ttf'
SIZE = (400*S,280*S)
CREAM = 'fffec3 fffefd ffffc2 fdc64b ee6606'
ICE = 'ffffff ddfbff 61fcff 33beff 5375ee'
BRIGHT = 'ffffff fff6fc ffb8e8 f44eb2 b91162'
SKIN = 'fff1bd ffc884 ff8c6c d64146 82233b'
CHERRY = 'ffb356 ff4219 d50615 af003a 530029'
SODA = 'fffffa fffbce ffd694 e09b74 c96a53'
OCEAN = 'b8ffff 41f6ff 039beb 084299 191456'
SILK = 'd49fff 8e62d9 43258a 1a0d47'
GREEN = 'd6ff4e 4dff31 00aa64 006551 003129'
CLOUD = 'ffffff dffffd acccee 74649f 362f65'


def egg(x,y,w,h,ink1,axis='r',rim=0,angle=0,edge=DARK):
    d = Die(x,y,angle,1,h/w)
    if rim:
        d.disc(0,0,w+rim,edge)
    d.disc(0,0,w,ink1,axis)


def path(points):
    out=[]
    for pt in points:
        if len(pt)==2:
            out.append(pt)
        else:
            a,b=out[-1]
            u,v,x,y=pt
            for i in range(1,17):
                t = i/16
                s = 1-t
                out.append((a*s*s+2*s*t*u+x*t*t,b*s*s+2*s*t*v+y*t*t))
    return out


def fill(points,colour,axis='v',rim=2.7,edge=DARK):
    poly=path(points)
    scene.fill(poly,colour,axis)
    if rim:
        scene.stroke(poly+[poly[0]],rim,edge)


def line(points,w,colour):
    scene.stroke(path(points),w,colour)


def word(text,x,y,width,height,face=HEAVY,colour=CREAM,angle=0,italic=0,depth=0,
         shadow='490621',stroke=6,outline='ffdb5c'):
    # Fit a whole word before casting its outline. The extrusion therefore
    # stays the same thickness on narrow and wide characters.
    font = ImageFont.truetype(str(face),210)
    label=Image.new('L',(250*(len(text)+1),380))
    ImageDraw.Draw(label).text((30,4),text,font=font,fill=255,stroke_width=stroke)
    label=label.crop(label.getbbox())
    skew=round(italic*label.height)
    if skew:
        label=label.transform((label.width+skew,label.height),Image.Transform.AFFINE,
                              (1,italic,-skew,0,1,0),Image.Resampling.BICUBIC)
        label=label.crop(label.getbbox())
    label=label.resize((int(S*width),int(S*height)),Image.Resampling.LANCZOS)
    if angle:
        label=label.rotate(angle,expand=True,resample=Image.Resampling.BICUBIC)
    xx,yy=round(x*S-label.width*.5),round(y*S-label.height*.5)
    def imprint(mask,colour,off=0):
        if ' ' in colour:
            ink.canvas.paste(gradient(mask.size,' '.join('#'+c for c in colour.split())),(xx,yy+off),mask)
        else:
            ink.canvas.paste('#'+colour,(xx,yy+off,xx+mask.width,yy+mask.height+off),mask)
    if depth:
        pad=S*10
        xx-=pad
        yy-=pad
        stamp=Image.new('L',(label.width+2*pad,label.height+2*pad))
        stamp.paste(label,(pad,pad))
        base=stamp.filter(ImageFilter.MaxFilter(13))
        border=base.filter(ImageFilter.MaxFilter(13))
        imprint(border.filter(ImageFilter.GaussianBlur(9)),'15041f',depth*S+9)
        imprint(border,shadow,depth*S+3)
        imprint(border,outline,depth*S)
        imprint(border,outline)
        imprint(base.filter(ImageFilter.MaxFilter(7)),shadow)
        imprint(base,shadow,depth*S)
        imprint(stamp,shadow,6)
        imprint(stamp,'fffcce',-3)
        imprint(stamp,colour)
    else:
        imprint(label,colour)


def sky(index,colours,origin,highlight,rays=15):
    ink.SIZE=SIZE
    rng=Random(index)
    h,w=SIZE[1],SIZE[0]
    y,x=np.ogrid[0:h,0:w]
    dy,dx=(y/S-origin[1])/160,(x/S-origin[0])/230
    r=np.hypot(dy,dx)
    a=np.arctan2(dy,dx)
    palette=ink.colours(colours)
    t=np.linspace(0,1.35,len(palette))
    rgb=np.stack([np.interp(r,t,channel) for channel in zip(*palette)],-1)
    # A broad glow, engraved fan and outer halftone all converge on the hero.
    wave=np.sin(a*rays+.55*r)
    screen=np.clip((np.cos(x*.30)*np.cos(y*.30)-.66)*3.0,0,1)
    value=(np.clip(5*wave,0,1)*.084+.032*wave+.13*screen)*np.minimum(r,1)
    rgb+=np.asarray(ink.colours(highlight)[0])*value[:,:,None]
    ink.canvas=Image.fromarray(np.clip(rgb,0,255).astype('uint8')).convert('RGBA')
    for i in range(34):
        u,v=rng.randint(-4,404),rng.randint(0,238)
        r=rng.uniform(1,4)
        scene.disc(u,v,r,highlight,opacity=rng.randint(65,205))
        if i%3==0:
            scene.disc(u,v,r*2,highlight,opacity=64,blur=2)


def finish(index,glints):
    for x,y,r in glints:
        scene.spark(x,y,r)
    final=ink.canvas.convert('RGB').resize((400,280),Image.Resampling.LANCZOS)
    temp=OUTPUT/f'debt-slot{index}.png.tmp'
    final.save(temp,'PNG')
    temp.replace(temp.with_suffix(''))
    print('Engraved',index,flush=True)


def grin(x,y,w):
    d=Die(x,y,0,w,w)
    d.fill([(-1,-.15),(-.3,.01),(.35,-.02),(1,-.24),(.8,.41),(.47,.69),(.1,.79),(-.37,.77),(-.72,.45)],'320827 7c0b39')
    d.fill([(-.59,.52),(-.2,.43),(.23,.4),(.63,.46),(.39,.62),(.03,.71),(-.29,.69)],'fa4c73 ff978b')
    d.fill([(-.89,-.07),(-.23,.07),(.44,.02),(.88,-.16),(.72,.12),(.27,.27),(-.21,.35),(-.71,.21)],CLOUD)


def eye(x,y,w,h,look=0):
    egg(x,y,w,h,'ffffff ffffff fffbe7 9466ac',rim=2)
    egg(x+look,y+1,w*.59,h*.73,'081340 351857 00acdf','v',1.8)
    egg(x+look,y,w*.43,h*.57,'0e0922')
    scene.disc(x+look-w*.2,y-h*.38,w*.24,'ffffff')
    scene.disc(x+look+w*.31,y+h*.25,w*.12,'ffffff')


def crown(x,y,scale=1):
    d=Die(x,y,-7,scale,scale)
    d.fill([(-60,27),(-84,-20),(-37,-5),(-37,-27),(-13,-7),(0,-37),(21,-9),(47,-24),
            (41,-3),(78,-15),(57,29)],BRASS,'h')
    d.fill([(-61,10),(-27,6),(30,6),(63,13),(60,29),(27,25),(-31,25),(-60,29)],GOLD)
    d.stroke([(-60,8),(-20,4),(20,4),(61,9)],3,LIGHT)
    for i in (-84,-37,0,47,78):
        j={-84:-20,-37:-27,0:-37,47:-24,78:-15}[i]
        d.disc(i,j,6,GOLD,'r')
    for i in (-40,-22,21,40):
        d.disc(i,17,4,'ffffff ffdf38 993200','r')
    d.disc(0,10,15,GOLD)
    d.disc(0,10,11,'fffefb fb2266 a0003a 440427','r')
    d.disc(-3,5,3,'ffffff')


def chips():
    sky(1,'ffde40 f53813 880b38 350b37',(208,118),'ffa80c')
    for x,y,a in ((34,51,40),(351,102,-26),(34,160,65),(302,39,-15)):
        d=Die(x,y,a,.70,1)
        d.medallion(0,0,27)
        d.gem(0,0,17)
    for x,y,r in ((80,85,15),(325,163,18),(371,33,14)):
        scene.gem(x,y,r)
    rng=Random(201)
    for i in range(13):
        x=114+14*i
        u=x+(x-200)*.45+rng.randint(-9,9)
        y=rng.randint(42,76)
        fill([(x-8,128),(u-11,y+5),(u-3,y-3),(u+11,y),(x+13,130)],'fffcdc ffc732 ff7700 9b2704','h')
        fill([(u-11,y+5),(u-3,y-3),(u+11,y),(u+1,y+8)],'fffede ffc733',rim=0)
        line([(u+2,y+8),(x+5,109)],2,'ffdf29')
    fill([(85,88),(197,125,313,89),(285,221),(120,225)],'580415 ff1f10 ff541f e40d07 820017','h',4)
    line([(88,90),(197,126,310,91)],7,'ffb607')
    line([(89,88),(197,124,310,89)],2,'fff9b9')
    crown(200,49,.92)
    for x in (165,233):
        eye(x,130,20,21,5)
        line([(x-18,108),(x-3,95,x+13,104)],6,'591018')
    grin(201,157,34)
    egg(201,152,13,9,SKIN,rim=1)
    word('KING',113,216,141,54,SERIF,CREAM,5,.08,6)
    word('CHIPS',296,217,155,49,SERIF,CREAM,-2,.08,6)
    egg(199,211,17,18,CHERRY,rim=2,edge=LIGHT)
    word('of',199,210,21,17,SERIF,'ffffff',5,.1)
    finish(1,[(27,28,13),(117,44,17),(230,38,9),(75,192,16),(350,182,11),(365,102,10)])

def bingo_ball(x,y,r,value,colour,angle):
    egg(x,y,r,r,colour,rim=2,edge='451347')
    egg(x-.07*r,y-.11*r,r*.66,r*.66,'ffffff ffffff f0efff 9a83b5',rim=1.5)
    scene.arc(x,y,r*.92,187,253,r*.06,'ffffff')
    word(value,x-.08*r,y-.1*r,r*(.87 if len(value)>1 else .55),r*.75,HEAVY,'19102c',angle)


def nan():
    sky(2,'fff8ab ff70ba 9b17b6 200747',(198,108),'f9c8ff',20)
    for x,y,r,k,c,a in ((358,38,31,'7',GREEN,-17),(314,95,38,'9',CREAM,18),
                        (55,91,44,'22',CHERRY,22),(95,36,21,'6',ICE,-12)):
        bingo_ball(x,y,r,k,c,a)
    egg(200,226,122,59,'ffbbdf e13687 75106f',rim=4)
    egg(201,104,104,71,'352151',rim=4)
    for j in range(11):
        a=pi*j/10
        x,y=200+93*cos(a),113-70*sin(a)
        egg(x,y,30,30,CLOUD,rim=2,edge='593476')
        scene.arc(x,y,19,183,374,4,'ffffff')
    for x in (108,288):
        egg(x,137,15,26,SKIN,rim=3)
        ink.pearl(x,165,14)
    egg(200,114,90,83,SKIN,rim=3,edge='5e1a42')
    egg(198,164,62,39,SKIN)
    for x,y,r in ((128,65,29),(266,59,32),(222,47,37),(174,47,36)):
        egg(x,y,r,r,CLOUD,rim=2,edge='765aa1')
        scene.arc(x,y,r*.62,170,370,4,'ffffff')
    for x in (143,251):
        scene.disc(x,145,19,'ff327d',opacity=197,blur=7)
    eye(163,117,18,21,2)
    line([(143,91),(158,76,177,88)],6,'714030')
    line([(210,92),(226,80,247,88)],5,'714030')
    line([(214,123),(228,103,247,114)],6,'3c1234')
    for x in (160,231):
        scene.disc(x,117,32,'fff6b3',opacity=26)
        scene.arc(x,117,32,0,360,8,'731152')
        scene.arc(x,117,32,177,356,5,'f50469')
        scene.arc(x,117,32,205,279,2,'fffbdc')
    line([(191,115),(195,113,201,115)],5,'931154')
    for x,s in ((128,-1),(263,1)):
        fill([(x,112),(x+22*s,90),(x+20*s,113),(x,124)],CHERRY,'v',1.8)
        scene.gem(x+12*s,106,6)
    egg(197,138,15,11,'ffefcf ff9471 e03554',rim=2,edge='b23940')
    egg(194,165,24,12,'ec2c72 861334')
    grin(194,157,30)
    for i in range(13):
        a=pi*i/12
        ink.pearl(200+83*cos(a),181+26*sin(a),9)
    bingo_ball(329,163,48,'88',CHERRY,-14)
    bingo_ball(69,179,39,'3',BLUE,17)
    word('BINGO',132,220,192,54,HEAVY,CREAM,6,.13,6,'4f0b53',10,'f39efc')
    word('NAN',303,214,134,62,HEAVY,BRIGHT,5,.12,6,'400047',10,'fff292')
    finish(2,[(53,50,13),(178,20,13),(127,105,12),(266,115,16),(348,75,14),(312,190,11),(48,207,13)])


def skyline(ox,y,shade,seed):
    rng=Random(seed)
    for j in range(21):
        x=ox+j*23
        h=rng.randint(24,109)
        fill([(x,y),(x,y-h),(x+24,y-h),(x+24,y)],shade,rim=0)
        for k in range(3):
            for l in range(int((h-5)/10)):
                if rng.random()<.5:
                    line([(x+4+k*7,y-h+6+10*l),(x+7+k*7,y-h+6+10*l)],3,'ffc64d')


def fine():
    sky(3,'ffefad 52c6fd 004bce 040931',(204,79),'18aeff',22)
    skyline(-8,205,'324e92 0a153d',24)
    for x,c in ((303,CHERRY),(14,BLUE)):
        fill([(x,164),(x+6,123),(x+12,117),(x+62,117),(x+69,123),(x+78,164)],c,'h')
        line([(x+8,140),(x+69,140)],4,'ffffff')
        scene.disc(x+34,138,17,'fffede',opacity=150,blur=11)
    fill([(95,198),(121,156),(240,131),(321,199),(312,240),(92,243)],'346cc3 10256e 0a153c')
    fill([(148,164),(226,209),(252,148)],CLOUD)
    fill([(203,166),(228,159),(220,201),(207,186)],'353a62 060b28')
    egg(235,108,78,79,SKIN,rim=3)
    egg(309,128,17,22,SKIN,rim=3)
    line([(176,92),(183,122)],11,'592034')
    fill([(141,80),(214,50),(311,72),(297,112),(220,97),(184,102)],'162748 0d0c19',rim=0)
    for x in (190,252):
        egg(x,118,29,22,'524781 2d2045 0b1228',angle=-7,rim=3)
        line([(x-19,108),(x,101,x+17,105)],3,'caeafe')
        line([(x-6,106),(x-19,119)],4,'859cc1')
    line([(211,112),(223,107,229,114)],6,BLACK)
    line([(281,116),(309,108)],5,BLACK)
    for s in (-1,1):
        fill([(218,131),(219+s*39,130,218+s*48,157),(218+s*26,150),
              (218+s*19,155),(218,145)],'663532 2a0b2a')
    egg(216,130,15,12,SKIN,rim=1.5)
    line([(203,163),(220,153,235,158)],5,'6f2336')
    fill([(133,52),(225,-12,330,27),(304,88),(149,97)],'3f9bff 1a387d 060c2c','d',4)
    fill([(149,69),(307,56),(306,82),(154,97)],BLACK)
    for row in range(2):
        for j in range(13):
            if (j+row)%2==0:
                x,y=151+j*12,70+row*10-j
                fill([(x,y),(x+12,y-1),(x+13,y+9),(x+1,y+10)],CLOUD,rim=0)
    fill([(152,86),(306,75),(272,92),(148,131,131,94)],'372a61 06091e 0b1540',rim=3)
    line([(135,99),(155,119,266,91)],3,'718de8')
    scene.medallion(213,57,29)
    scene.gem(213,56,17)
    # Oversized yellow parking notice, with a no-parking roundel.
    d=Die(106,116,-16)
    d.fill([(-52,-69),(46,-69),(52,-63),(52,68),(-52,68)],BLACK)
    d.fill([(-48,-66),(48,-66),(48,64),(-48,64)],'fff947 ffab03','d')
    d.disc(0,-18,38,'ffffff')
    d.disc(0,-18,34,CHERRY)
    d.disc(0,-18,26,'0e226d')
    d.stroke([(-22,-41),(20,4)],9,'ff3121')
    for k in range(4):
        d.stroke([(-31,28+7*k),(32,28+7*k)],4,BLACK)
    for i in range(3):
        egg(48-i,129+15*i,21,10,SKIN,rim=2,angle=-15)
    word('FINE',114,221,146,60,HEAVY,CREAM,4,.23,6,'0c0a32',11,'ffc810')
    word('TIME',282,211,160,61,HEAVY,ICE,4,.23,6,'060923',11,'b9fdff')
    finish(3,[(213,30,16),(27,114,10),(357,132,20),(111,161,12),(316,56,8),(85,198,12)])


def clover(x,y,r):
    d=Die(x,y,-19,r,r)
    d.stroke([(-.45,.99),(-.08,.4),(0,0)],max(2,.13*r),'ffde31')
    for i in range(4):
        a=i*pi/2
        u,v=.51*cos(a),.51*sin(a)
        for j in (-1,1):
            h,k=u-v*j*.31,v+u*j*.31
            d.disc(h,k,.39,GREEN,'r')
            d.disc(h-.09,k-.15,.08,'e0ff78')
        d.stroke([(0,0),(u,v)],max(1,.05*r),'a4ed35')
    d.disc(0,0,.17,GOLD)


def pint():
    sky(4,'ffff99 52de42 008852 00282f',(187,109),'adff66',18)
    for x,y,r in ((52,69,37),(319,37,26),(360,166,45),(117,120,35),(43,199,16),(377,66,13)):
        clover(x,y,r)
    for x,y,r,a in ((75,139,34,20),(281,165,34,-26),(31,36,18,-55)):
        d=Die(x,y,a,.74,1)
        d.medallion(0,0,r)
        d.gem(0,0,r*.63)
    line([(250,84),(342,38,333,104),(323,167,245,177)],31,'642d08')
    line([(250,84),(342,38,333,104),(323,167,245,177)],24,'ffb32e')
    line([(250,78),(347,32,337,103),(327,161,248,171)],7,LIGHT)
    d=Die(179,133,-12)
    d.fill([(-91,-75),(90,-75),(86,82),(79,90),(-77,90),(-85,83)],BRASS,'h')
    d.fill([(-83,-61),(82,-61),(78,71),(-77,71)],'fff8b8 fffdf1 905300 fdbf25 f8db5d 9b4000 fff6a5','h')
    d.fill([(-73,-63),(74,-63),(70,67),(-69,67)],'882300 f18b06 fff956 ea6d05 7b240a','h')
    for i in range(4):
        x=-68+35*i
        d.fill([(x,-51),(x+28,-51),(x+25,50),(x+20,58),(x+7,57),(x+4,45)],
               'fad32a ffa00b a02c00','d')
        d.stroke([(x+3,-48),(x+5,40)],2.7,'fff47e')
    rng=Random(41)
    for i in range(37):
        x,y=rng.randrange(-67,66),rng.randrange(-57,48)
        d.disc(x,y,rng.uniform(1,4),'ffee9d ff8f00')
    d.stroke([(-85,-71),(-83,70)],5,'ffffff')
    d.stroke([(-76,75),(80,75)],4,'fffebb')
    egg(179,133,52,53,DARK,rim=4,edge='fff0ab')
    d.medallion(0,0,53)
    d.disc(0,0,44,'19703e 084c2b 002e20','r')
    clover(179,131,36)
    for x,y,w,h in ((90,91,22,30),(100,107,10,41),(244,62,24,19),(115,76,38,30),
                    (213,43,33,25),(183,31,30,21),(146,47,30,27),(162,64,36,19),
                    (200,56,28,24),(247,58,12,31)):
        egg(x,y,w,h,'ffffff fffce2 ffe9a8 e2ab53')
    for x,y,r in ((115,31,9),(139,17,5),(260,24,11),(93,42,5),(272,54,6)):
        ink.pearl(x,y,r)
    word('PINT',111,218,148,53,SERIF,'ffffef fffceb 94ffc9 16d59c',5,.1,7,'05251e',7,'ffe267')
    word('GOLD',284,218,166,56,SERIF,CREAM,-3,.08,7,'2d1104',7)
    egg(197,201,19,17,'2aae30 005127',rim=3,edge=LIGHT)
    word('of',197,200,23,18,SERIF,'ffffff',7,.12)
    finish(4,[(88,113,14),(60,47,12),(222,105,12),(338,88,21),(306,192,11),(165,249,13)])


def wheel(x,y,r):
    for u in (-.58,.58):
        line([(x,y),(x+r*u,y+r*1.6)],6,'f65a58')
    for a in range(12):
        u,v=x+r*cos(a*tau/12),y+r*sin(a*tau/12)
        line([(x,y),(u,v)],2,'fff8be')
    for k,c in ((1,'fb456c'),(.93,'fff8be')):
        scene.arc(x,y,r*k,0,360,4,c)
    for j in range(12):
        a=j*tau/12
        scene.disc(x+r*cos(a),y+r*sin(a),.095*r,'ffecb7 ff0053')
    scene.disc(x,y,.13*r,GOLD)


def flake():
    sky(5,'fff488 65fcff 09b1ea 047bbf',(212,105),'ffffff',14)
    for x,y,r in ((335,95,38),(295,91,23),(376,86,18),(89,65,17),(20,69,28)):
        scene.disc(x,y,r,'ffffff',opacity=220)
    fill([(0,116),(400,116),(400,280),(0,280)],'2ff9fd 0098e1 117cce',rim=0)
    wheel(62,121,59)
    for i in range(10):
        x=i*48
        fill([(x,185),(x+19,153),(x+44,185),(x+44,243),(x,243)],'ff4f62' if i%2 else 'fffbed',rim=0)
    fill([(301,153),(346,212),(324,157),(360,206),(349,156),(382,181),(370,160)],'ffffc2',rim=0)
    # Crisp wafer curls, diamond grooves and a striped chocolate stick.
    fill([(127,151),(275,151),(226,249),(174,249)],'ffbc2f ffd764 ffea94 a75009','h',3)
    for i in range(5):
        line([(133+21*i,163),(191+9*i,231)],3,'bc5c13')
        line([(266-i*21,163),(209-i*9,231)],3,'a9440a')
    for x in (285,296):
        f=Die(x,70,37)
        f.fill([(-7,-63),(3,-63),(8,-56),(7,67),(-7,67)],'562329 c36d38 61301c 240c16','h')
        f.stroke([(-4,-56),(-4,52)],1.8,'fe9c65')
    fill([(110,165),(99,142,127,115),(94,88,148,75),(128,52,174,45),
          (171,27,208,12),(211,26,239,34),(264,50,247,61),(286,74,268,98),
          (315,113,281,160),(260,186,110,165)],SODA,'r',4)
    fill([(139,92),(190,43,265,77),(204,64,128,104)],'fffceb',rim=0)
    fill([(146,72),(182,42,241,54),(181,56,146,72)],'fff6d7',rim=0)
    egg(198,134,84,41,SODA)
    rng=Random(99)
    for i in range(32):
        x,y=rng.randrange(152,252),rng.randrange(43,94)
        line([(x,y),(x+rng.randint(-7,7),y+5)],3.6,rng.choice(('ff087e','e67312','00c9df','cd0a40')))
    # Slanted black sunglasses, reflected sky stripe and a cherry.
    line([(103,99),(286,91)],8,'170925')
    for x,y in ((154,105),(241,101)):
        fill([(x-34,y-5),(x+32,y-10),(x+28,y+33,x,y+34),(x-32,y+34,x-34,y-5)],
             '073996 17083a 090520',rim=6,edge='180b22')
        line([(x-30,y+1),(x+25,y-4)],3,'ffbc1b')
        fill([(x-22,y+5),(x,y+2),(x-14,y+21),(x-19,y+18)],'83ebff 163384',rim=0)
    grin(201,140,29)
    egg(156,42,20,21,CHERRY,rim=2)
    line([(156,33),(144,16,118,15)],4,'33781e')
    line([(143,37),(149,28)],5,LIGHT)
    egg(109,173,18,29,SODA,angle=25)
    word('FLAKE',145,216,220,62,HEAVY,BRIGHT,4,.16,7,'571435',11,'fffdd3')
    word('99',307,209,95,82,HEAVY,CREAM,6,.18,7,'8a1539',11,'ffefe9')
    finish(5,[(75,59,12),(127,99,14),(304,53,12),(323,176,14),(74,207,14)])


def pigeon():
    sky(6,'ffdc84 ec7742 ac2870 470d5e',(229,145),'f1a5b9')
    skyline(-3,226,'7a2c6f 2d1456',228)
    # Westminster clock silhouetted against the sunset.
    fill([(32,205),(34,93),(30,90),(37,68),(43,67),(53,36),(59,22),(65,47),
          (72,68),(80,68),(85,92),(80,96),(82,198)],'321150 a44370 381239','h',1.8)
    line([(58,19),(58,5)],2.3,'3c0f53')
    for x in (41,50,59,68,77):
        line([(x,130),(x,190)],3,'ffb067')
    scene.disc(57,97,18,'ffedb0 ffc152','r')
    line([(57,85),(57,97),(68,99)],3,'561343')
    for x,y,r in ((326,78,12),(290,31,10),(108,59,8),(348,155,17),(322,125,6)):
        scene.gem(x,y,r)
    egg(203,202,121,63,'a498c2 313159 201c43',rim=4)
    fill([(131,90),(135,152,100,183),(150,214,309,191),(277,171,271,94)],'382058 18b99b 111969','d')
    egg(202,111,81,69,'bcc3dd 7160a3 434375 231758','r',3)
    # Silk top hat with a mulberry band.
    hat=Die(201,63,-9)
    hat.fill([(-60,-48),(58,-48),(49,9),(-51,9)],'0b0821 615c92 100b32 231b51 09072c','h')
    egg(194,16,59,9,'7d73ab 1e143f',angle=-8,rim=2)
    hat.fill([(-53,-13),(51,-13),(49,8),(-51,8)],'950032 f26060 8f062e 270526','h')
    egg(201,67,94,14,'786ca3 261d4b 110f2a',angle=-8,rim=3)
    hat.gem(-6,-4,14)
    eye(162,110,28,27,-4)
    eye(235,102,28,29,-5)
    line([(258,116),(280,190,312,119)],4,'ffc51c')
    scene.arc(235,102,35,0,360,9,'8f3b12')
    scene.arc(235,101,35,0,360,6,'ffcc32')
    scene.arc(235,101,35,175,255,3,'ffffed')
    fill([(183,113),(149,118,109,146),(137,153,173,156),(208,153,205,135),(206,120,183,113)],ink.YELLOW,'r',3)
    line([(110,146),(175,144,202,138)],3,'9d2f14')
    egg(173,120,14,8,CLOUD)
    for s in (-1,1):
        d=Die(197,172,-8,s,1)
        d.fill([(0,0),(44,-19),(38,18),(0,6)],CHERRY,'d')
        d.stroke([(5,3),(27,3)],3,'ff7e45')
    scene.disc(197,172,11,'ff8b2c b00324 5c0621','r')
    word('LORD',116,219,156,55,SERIF,CREAM,5,.08,6,'361033',7,'ffd77a')
    word('PIGEON',286,216,172,53,SERIF,'ffffff fffbde fce2ff b099ff',-2,.09,6,'310d35',7,'ffdf4c')
    finish(6,[(201,59,12),(209,82,14),(67,116,8),(294,196,12),(358,135,11),(79,195,14)])


if __name__=='__main__':
    OUTPUT.mkdir(parents=True,exist_ok=True)
    for draw in (chips,nan,fine,pint,flake,pigeon):
        draw()
