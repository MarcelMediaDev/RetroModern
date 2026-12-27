# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/table_metal.py
#  Description: Hand-cut brass frames and enamel instruments for the Crazy Wheel broadcast overlay.
# ======================================================================================================================

from PIL import Image, ImageDraw

from tickets import ellipse, foil, shape, star


S = 3
BRASS = '#824519 #f1ae44 #fffcc6 #9f5520 #ffe395 #fffacd #b76e27 #ffdc70'
LIP = '#fffec8 #ffa637 #7f3f17 #fff59f #cc7b22'
FACE = '#364467 #1f2842 #161832 #0e1127 #111934'
BERRY = '#8f275f #4b153c #2b102e #190e24 #3f1134'
AQUA = '#246378 #123145 #0b2133 #081725 #112f35'
ROYAL = '#4652a8 #1b2d66 #121b44 #0b102a #18264c'


def corners(w, h, edge, cut, y=0):
    x0, y0 = edge, edge+y
    x1, y1 = w-edge, h-edge+y
    return [(x0+cut,y0),(x1-cut,y0),(x1,y0+cut),(x1,y1-cut),
            (x1-cut,y1),(x0+cut,y1),(x0,y1-cut),(x0,y0+cut)]


def frame(w, h, tone=FACE, cut=10):
    # Three independent reflections on the horizontal plating, inside
    # bevel and lacquer. Keep an opaque face even on the brightest sets.
    w, h, cut = w*S-1, h*S-10, cut*S
    a = Image.new('RGBA', (w+1,h+10))
    d = ImageDraw.Draw(a)
    d.polygon(corners(w,h,1,cut,9),'#040619bf')
    d.polygon(corners(w,h,0,cut,5),'#5d2b14')
    d.polygon(corners(w,h,0,cut),'#21081e')
    for gap,colour,side in [(2,BRASS,True),(7,'#5b341b #c8832f #79421e',False),
                            (9,LIP,False),(11,'#090e20 #050716',False),(15,tone,False)]:
        path = corners(w,h,gap,max(4,cut-gap*.6))
        shape(a,lambda p:p.polygon(path,255),colour,side)
    d.line((cut+9,16,w-cut-9,16),'#697397',2)
    d.line((cut+8,h-14,w-cut-8,h-14),'#404159',2)
    for x in (cut+12,w-cut-12):
        star(d,x,5,5,'#fffbdd')
    return a


def divider(art, x, inset):
    x, y = x*S, inset*S
    end = art.height-y-8
    d = ImageDraw.Draw(art)
    d.line((x-3,y,x-3,end),'#080615',4)
    d.line((x+3,y,x+3,end),'#665242',3)
    d.line((x,y,x,end),'#eecc80',2)
    for level in (y,end):
        d.polygon([(x-5,level),(x,level-9),(x+5,level),(x,level+9)],'#ffeeb6')


def dial(art, x, y, r, tone):
    x,y,r = x*S,y*S,r*S
    for margin,colour in [(0,'#040419 #58391a'),(4,BRASS),(10,'#3b1c12 #96531d'),(13,tone)]:
        k = r-margin
        ellipse(art,(x-k,y-k,x+k,y+k),colour,margin==4)


def rail(art, x, y, w, tint):
    x,y,w = x*S,y*S,w*S
    d = ImageDraw.Draw(art)
    d.line((x,y+3,x+w,y+3),'#10102a',5)
    d.line((x,y,x+w,y),tint,2)
    for end in (x,x+w):
        star(d,end,y,7,tint)


def wallet(save):
    art = frame(266,54)
    for x in (29,74):
        dial(art,x,26,20,ROYAL)
    divider(art,100,13)
    save('switches',art)
    art = frame(674,78)
    for x in (130,544):
        divider(art,x,13)
    for x in range(178,497,53):
        dial(art,x,38,26,'#040a18 #222945')
    save('tray',art)
    art = frame(154,40,FACE,8)
    save('feedPlate',art)
    for rows in (1,2,3):
        art = frame(276,21+39*rows,FACE,10)
        for i in range(rows):
            for j in range(7):
                dial(art,27+37*j,29+39*i,17,'#07091b #222945')
        save('record' if rows==3 else 'record'+str(rows),art)
    art = frame(276,76,ROYAL)
    dial(art,39,36,29,FACE)
    divider(art,190,15)
    save('bonusPlate',art)
    for name,w in (('entry',124),('mini',84)):
        save(name,frame(w,54,FACE,8))


def lane(save):
    # The physical board has thirteen narrow feed openings. Match the
    # amber pulse on the machine and show all the neighbours in order.
    for lane in range(13):
        art = frame(244,86,BERRY)
        dial(art,34,30,22,FACE)
        for j in range(13):
            x,y = (20+17*j)*S,62*S
            foil(art,(x-21,y-18,x+21,y+17),7,'#20071d #85375e')
            shade = '#fffdd5 #ffd043' if j==lane else '#7f3764 #c25988'
            shape(art,lambda d:d.rounded_rectangle((x-17,y-15,x+17,y+12),6,255),shade)
            if j==lane:
                d = ImageDraw.Draw(art)
                d.polygon([(x-14,y-30),(x+14,y-30),(x,y-15)],'#fffaa3')
                star(d,x,y,10,'#fff')
        save('chute'+str(lane+1),art)


def launch(save):
    art = frame(278,306,ROYAL,19)
    rail(art,22,70,234,'#dca757')
    for y in (111,189,267):
        for x in (13,265):
            ellipse(art,(x*S-7,y*S-8,x*S+7,y*S+8),LIP)
    save('console',art)
    art = frame(272,82,ROYAL)
    dial(art,42,39,32,FACE)
    save('mission',art)

    halo = Image.new('RGBA',(232*S,64*S))
    d = ImageDraw.Draw(halo)
    outline = corners(halo.width-1,halo.height-10,5,30)
    d.line(outline+outline[:1],'#fffba8',8,'curve')
    for x,y in ((56,16),(169,8),(214,56)):
        star(d,x*S,y*S,17,'#fffbe8')
    save('rocketGlow',halo)


def build(save):
    wallet(save)
    lane(save)
    launch(save)
