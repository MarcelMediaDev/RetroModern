# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/fieldkit.py
#  Description: Bake and bind the High Street field instruments without altering the authored HUD layout.
# ======================================================================================================================

from pathlib import Path
import json
import re
import runpy
import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageOps

root=Path(__file__).resolve().parent
folder=root.parent/'Assets/Match'
shop=runpy.run_path(str(root/'shop.py'))
texture=shop['texture']
uid=shop['uid']
S=4
L=Image.Resampling.LANCZOS

def tiles(file):
    atlas=Image.open(root/file).convert('RGB')
    n=atlas.width//2
    return [atlas.crop((x+6,y+6,x+n-6,y+n-6)) for y in (0,n) for x in (0,n)]

steel,gold,leather,oak=tiles('FieldMaterials.png')
bolt,fire,sword,coins=tiles('FieldSymbols.png')
oak.putalpha(oak.convert('L').point(lambda t:min(255,t*7)))
steel=ImageEnhance.Color(steel).enhance(.6)
leather=ImageEnhance.Brightness(leather).enhance(.66)
metal=['#080605','#50311e','#ffd794',gold,'#603718','#1a100a']
fine=['#090708','#edbf7a','#83431c','#100c09']

def canvas(w,h):
    return Image.new('RGBA',(w*S,h*S))

def frame(im,x,y,w,h,k,fill,edge=metal,step=.85,roundel=False):
    # The nested cut edges catch a different amount of light on each face.
    d=ImageDraw.Draw(im)
    for i,c in enumerate([*edge,fill]):
        p=round(i*step*S)
        a,b=round(x*S)+p,round(y*S)+p
        r,t=round((x+w)*S)-p-1,round((y+h)*S)-p-1
        j=max(0,round(k*S)-p//2)
        pts=[(a+j,b),(r-j,b),(r,b+j),(r,t-j),(r-j,t),(a+j,t),(a,t-j),(a,b+j)]
        def shape(draw,colour):
            if roundel: draw.ellipse((a,b,r,t),colour)
            else: draw.polygon(pts,colour)
        if isinstance(c,Image.Image):
            mask=Image.new('L',im.size)
            shape(ImageDraw.Draw(mask),255)
            tile=ImageOps.fit(c,(r-a+1,t-b+1),L)
            im.paste(tile,(a,b),mask.crop((a,b,r+1,t+1)))
        else: shape(d,c)
        if i==2 or i==len(edge):
            if roundel:
                d.arc((a,b,r,t),205,311,'#ffdfa0' if i==2 else '#040508',2)
                d.arc((a,b,r,t),32,144,'#422512' if i==2 else '#a46f39',3)
            else:
                d.line(pts[4:6],'#452313' if i==2 else '#b98248',2)
                d.line(pts[:2],'#fff0bf' if i==2 else '#02040a',2)

def sprig(im,x,y,size,angle=0,light=1):
    leaf=ImageEnhance.Brightness(oak).enhance(light).resize((size*S,size*S),L).rotate(angle,Image.Resampling.BICUBIC,expand=True)
    im.alpha_composite(leaf,(int(x*S-leaf.width/2),int(y*S-leaf.height/2)))

def disk(im,x,y,r,fill,edge=fine,step=.55):
    frame(im,x-r,y-r,r*2,r*2,0,fill,edge,step,True)

def inset(im,art,x,y,w):
    im.paste(art.resize((w*S,w*S),L),(x*S,y*S))

def kit():
    im=canvas(550,110)
    frame(im,0,18,550,92,10,steel)
    frame(im,136,4,321,106,12,steel)
    frame(im,6,25,65,78,6,steel,fine,.55)
    d=ImageDraw.Draw(im)
    for y,art in [(40,sword),(65,bolt)]:
        disk(im,19,y,9,art,fine,.42)
    disk(im,19,90,8,steel)
    disk(im,19,90,4,'#ffe3a3',fine,.5)
    for y in (52,77):
        d.line((50,y*S,238,y*S),'#936a42',2)
    for x,angle in [(62,35),(142,-35)]:
        sprig(im,x,94,17,angle)
    disk(im,102,56,47,steel,metal,1.05)
    disk(im,102,56,40,'#140e0c',fine,.85)
    for x,y in [(102,12),(58,56),(146,56)]:
        disk(im,x,y,2,'#ffe09c',fine,.32)
    frame(im,66,103,72,7,3,'#130b16',fine,.43)
    for x,y,w in [(151,24,31),(378,22,31),(416,22,31)]+[(190+46*i,17,40) for i in range(4)]:
        frame(im,x-3,y-3,w+6,w+6,4,leather,metal,.52)
    inset(im,bolt,378,22,31)
    inset(im,fire,416,22,31)
    for i in range(4):
        for j in range(3 if i==3 else 5):
            disk(im,194+46*i+j*8,62.5,2.4,'#261505',fine,.31)
    for y in [69,88]:
        frame(im,147,y-2.5,304,19,4,'#060e12',fine,.58)
    for i in range(6):
        x,y=460+i%3*28,31+i//3*28
        frame(im,x-2.5,y-2.5,28,28,4,leather,fine,.63)
        sprig(im,x+11,y+11,15,-30,.36)
    frame(im,458,84,84,21,8,steel,fine,.65)
    disk(im,474,94,8,coins,[],0)
    return im

def panels():
    for name,w,h in [('Score',330,32),('Tip',330,102)]:
        im=canvas(w,h)
        frame(im,0,0,w,h,9,steel,metal,.71)
        d=ImageDraw.Draw(im)
        if name=='Score':
            for x in (93,172,225):
                d.line((x*S,28,x*S,98),'#04070a',6)
                d.line((x*S,28,x*S,98),'#b68a51',3)
            sprig(im,9,16,12,90)
            sprig(im,321,16,12,-90)
        else:
            d.line((65,132,1250,132),'#b98a4f',3)
            sprig(im,310,18,19,-45)
        texture(folder,name,im)
    chart=runpy.run_path(str(root/'tactical.py'))['chart'](root)
    im=canvas(184,184)
    frame(im,0,0,184,184,8,steel,metal,.95)
    # Preserve the 172-unit map viewport and world projection exactly.
    ground=chart.crop((24,24,712,712))
    grain=ImageOps.fit(steel,ground.size).convert('L')
    rgb=np.asarray(ground)*(.89+np.asarray(grain,dtype=float)[:,:,None]/320)
    im.paste(Image.fromarray(np.clip(rgb,0,255).astype('uint8')),(24,24))
    for x,y,a in [(7,7,135),(177,7,-135),(7,177,45),(177,177,-45)]:
        sprig(im,x,y,12,a)
    texture(folder,'TacticalChart',im)

def glass(name,colours):
    im=canvas(64,14)
    y=np.linspace(0,1,im.height)
    rgb=np.array([np.interp(y,[0,.13,.31,.46,.5,.82,1],c) for c in zip(*colours)]).T
    strip=Image.fromarray(rgb.astype('uint8')[:,None,:]).resize(im.size)
    return texture(folder,name,strip)

def scale_overlay():
    # Keep graduations stationary as the resource drains. Leave room for four-digit values.
    im=canvas(298,14)
    d=ImageDraw.Draw(im)
    for x in range(im.width):
        shade=round(62*max(0,min(1,(53-abs(x/S-149))/23)))
        d.line((x,0,x,im.height-1),fill=(1,12,21,shade))
    for i in range(1,10):
        x=round(im.width*i/10)
        for top,bottom in ([(0,7),(48,55)] if 4<=i<=6 else [(0,55)]):
            d.rectangle((x-2,top,x+1,bottom),(0,12,19,88))
            d.rectangle((x+2,top,x+3,bottom),(241,239,204,50))
    return texture(folder,'FieldScale',im)

def typography(level):
    body=uid('Match/SourceSans3-Semibold.ttf')
    serif=uid('Match/Spectral-Bold.ttf')
    display=uid('Match/Cinzel-Bold.ttf')
    headings={'Heading','Side','RosterName','Result','GuildHeading','GuildRec',
              'GuildAll','GuildSets','GuildCommon','GuildAction'}
    names={'PlayerName','PlateName','PickTitle','RowHero','Title','CastName',
           'Event','Notice','GuildName','GuildTitle','Level','Gold'}
    for obj in level['data']['objects']:
        c=obj['components']
        if 'UiText' in c:
            role=re.sub(r'[0-9]+','',c['Metadata']['name'])
            c['UiText']['font']=display if role in headings else serif if role in names else body

def install(level,root):
    typography(level)
    panels()
    base=kit()
    cells=shop['stock_cells'](root)
    for i,key in enumerate('binlid forklift hedge badger kettle pylon warden dart lollipop seer'.split()):
        im=base.copy()
        for j in range(5):
            x,y,w=(151,24,31) if not j else (190+(j-1)*46,17,40)
            inset(im,cells[18+i*5+j],x,y,w)
        texture(folder,'Kit_'+key,im)
        if i==0: texture(folder,'Kit',im)
    hp=glass('FieldHealth',[(32,77,47),(100,181,101),(67,154,79),(52,142,72),(50,140,70),(34,117,61),(18,66,44)])
    mp=glass('FieldMana',[(17,49,83),(88,165,211),(50,132,190),(40,117,180),(39,116,178),(25,91,157),(13,49,94)])
    xp=glass('FieldExperience',[(44,7,86),(239,200,255),(210,113,255),(183,95,254),(122,31,206),(159,53,229),(50,13,88)])
    badge=canvas(48,48)
    disk(badge,24,24,24,leather,metal,1.25)
    medallion=texture(folder,'FieldLevel',badge)
    keycap=canvas(32,32)
    frame(keycap,0,0,32,32,5,leather,fine,1.45)
    cap=texture(folder,'FieldKey',keycap)
    pip=canvas(24,12)
    disk(pip,12,6,6,'#ffe285',fine,.8)
    rank=texture(folder,'FieldRank',pip)
    trim=canvas(72,24)
    frame(trim,0,0,72,24,4,steel,fine,1)
    border=texture(folder,'FieldTrim',trim)
    scale=scale_overlay()
    skins={'HpEdge':scale,'ManaEdge':scale,'Hp':hp,'Mana':mp,'Experience':xp,'Badge':medallion}
    for k in 'QWERDF':
        skins[k+'Box']=cap
        if k in 'QWER':
            for j in range(3 if k=='R' else 5): skins[k+'Rank'+str(j+1)]=rank
    for i in range(1,5):
        for k,v in [('Life',hp),('Power',mp),('Badge',medallion),('Trim',border)]:
            skins['Tactical'+k+str(i)]=v
    for obj in level['data']['objects']:
        c=obj['components']
        name=c['Metadata']['name']
        if name in ('HpEdge','ManaEdge'):
            c['UiRect']['height']=14
        if name in ('HpLabel','ManaLabel'):
            c['UiText'].update(size=12,color=[1,.944,.81])
        if name in skins:
            expected=uid('tactical/'+name[8:] if name.startswith('Tactical') else 'hud/'+name)
            assert obj['id']==expected,name
            c.pop('UiPanel',None)
            c['UiImage']=dict(texture=skins.pop(name),smooth=True,tint=[1,1,1],opacity=1)
    assert not skins,skins

if __name__=='__main__':
    scene=root.parent/'Scenes/HighStreet.rmscene'
    raw=scene.read_bytes()
    level=json.loads(raw)
    def encode():
        data=json.dumps(level,indent=2,ensure_ascii=False).encode()
        if b'\r\n' in raw: data=data.replace(b'\n',b'\r\n')
        return data+raw[len(raw.rstrip()):]
    assert encode()==raw,'Unexpected scene formatting'
    install(level,root)
    texture(folder,"Exchange",shop["panel"](folder))
    shop['write'](scene,encode())
