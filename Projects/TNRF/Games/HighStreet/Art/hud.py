# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/hud.py
#  Description: Install the arena instrument canvas and generate references for the gameplay overlay.
# ======================================================================================================================

from pathlib import Path
import uuid

# Champion health bars mark every 100 health, enough for 3600.
TICKS=36

def uid(name):
    return uuid.uuid5(uuid.NAMESPACE_URL,'tnrf/high-street/'+name).hex

def color(s):
    return [(u/255/12.92 if u<11 else ((u/255+.055)/1.055)**2.4) for u in bytes.fromhex(s)]

def install(level,root):
    objects=level['data']['objects']
    # Remove only the authored canvas and its descendants before a live rebuild.
    old={uid('hud/Canvas')}
    while True:
        children={o['id'] for o in objects if o.get('parent') in old}
        if children<=old:break
        old.update(children)
    objects[:]=[o for o in objects if o['id'] not in old]
    refs={}
    def add(name,parent=None,rect=None,active=True,**parts):
        assert name not in refs
        refs[name]=uid('hud/'+name)
        if rect:
            x,y,w,h,*anchor=rect
            ax,ay=anchor or (0.,0.)
            parts['UiRect']=dict(anchorX=ax,anchorY=ay,pivotX=0.,pivotY=0.,x=x,y=y,width=w,height=h,stretch=False)
        objects.append(dict(id=refs[name],parent=refs.get(parent),components=dict(
            Metadata=dict(name=name,active=active),Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),**parts)))
    def picture(name,parent,rect,file,active=True):
        add(name,parent,rect,active,UiImage=dict(texture=uid('Match/'+file+'.png'),smooth=True,tint=[1,1,1],opacity=1))
    def panel(name,parent,rect,tint,opacity=1,active=True):
        add(name,parent,rect,active,UiPanel=dict(color=color(tint),opacity=opacity))
    def text(name,parent,rect,size,tint='fff6d9',label='',align='Center'):
        add(name,parent,rect,UiText=dict(font=uid('Match/Lato-Bold.ttf'),size=size,color=color(tint),
            text=label,align=align,opacity=1,shadow=True))
    base='Canvas'
    add(base,UiCanvas=dict(scaleMode='FitScreen',referenceHeight=720,sortOrder=12,interactionPrompt=False))
    # Pool plates by viewport occupancy rather than building a canvas per wave.
    for i in range(1,43):
        k='Crew'+str(i)
        panel(k,base,(0,0,42,9),'06121c',1,False)
        panel(k+'Inset',k,(1,1,40,7),'08131d')
        panel(k+'Chipped',k,(2,2,38,5),'ffdfac')
        panel(k+'Health',k,(2,2,38,5),'4ddfee')
        panel(k+'Shine',k,(2,2,38,1),'ffffff',.38)
    for i in range(4):
        k='Unit'+str(i)
        panel(k,base,(0,0,100,13),'01090d',.95,False)
        panel(k+'Border',k,(-1,-1,102,1),'d9c384' if i==0 else 'ff937d')
        if i==0:panel(k+'Trail',k,(2,2,96,7),'f4e3bf')
        panel(k+'Hp',k,(2,2,96,7),'70e554' if i==0 else 'ec4942')
        if i==0:
            for n in range(1,TICKS+1):
                panel(k+'Tick'+str(n),k,(0,2,1,4),'01090d',.85,False)
            panel(k+'Flash',k,(2,2,96,7),'ffffff',0,False)
            panel('OverMana',k,(2,10,96,2),'1a9eff')
            panel('OverLevelFrame',k,(-18,-3,18,18),'07131f')
            text('OverLevel',k,(-18,-3,18,18),15,'ffd383')
            text('PlayerName',k,(-20,-21,140,18),15,'fff7e2','Sir Binlid')
        else:text(k+'Label',k,(-20,-19,140,18),15,'ffe8ca')
    for i in range(8):
        text('Hit'+str(i+1),base,(-200,-200,90,36),26)
    for i in range(1,13):
        text('Strike'+str(i),base,(-200,-200,96,36),20,'ff933f')
        text('Bounty'+str(i),base,(-200,-200,104,36),22,'ffda4c')
        text('Training'+str(i),base,(-200,-200,104,22),15,'e0c1ff')
    picture('Ping',base,(0,0,40,40),'Ping',False)
    picture('Score',base,(-339,5,330,32,1,0),'Score')
    text('Kills','Score',(12,3,37,24),18,'66e9dd')
    text('Versus','Score',(42,4,15,22),13,'948971','vs')
    text('Deaths','Score',(52,3,37,24),18,'ff947b')
    text('Kda','Score',(98,3,78,24),16)
    text('FarmLabel','Score',(174,3,20,24),13,'d9ae65','CS')
    text('Farm','Score',(193,3,31,24),16,'ffdf96')
    text('Time','Score',(226,3,92,24),16)
    picture('Chart',base,(-188,-188,184,184,1,1),'Chart')
    for i in range(1,19):panel('Front'+str(i),'Chart',(0,0,4,4),'00faff',1,False)
    for i in range(4):panel('Side'+str(i),'Chart',(0,0,1,1),'ffffff',.86)
    for i in range(3):picture('Blip'+str(i+1),'Chart',(0,0,12,12),'Enemy')
    picture('Marker','Chart',(0,0,20,20),'Sir')
    picture('MapPing','Chart',(0,0,24,24),'Ping',False)
    picture('Kit',base,(-275,-110,550,110,.5,1),'Kit')
    for j,key in enumerate(('Damage','Rate','Reach')):
        text(key,'Kit',(28,30+25*j,34,20),14)
    picture('Face','Kit',(66,20,72,72),'Sir')
    panel('Badge','Kit',(93,83,18,17),'081422')
    text('Level','Kit',(91,82,22,19),17,'fff3c1')
    panel('Experience','Kit',(68,105,68,3),'c787ff')
    for i in range(2):panel('Stack'+str(i+1),'Kit',(152+i*16,60,13,3),'ace66c')
    for key,y,tint in [('Hp',69,'219952'),('Mana',88,'1679cb')]:
        panel(key+'Trail','Kit',(150,y,298,14),'ea984c' if key=='Hp' else '68daf4',.83)
        panel(key,'Kit',(150,y,298,14),tint)
        panel(key+'Edge','Kit',(150,y,298,2),'9fef75' if key=='Hp' else '77cbff')
        if key=='Hp':panel('Shield','Kit',(150,y,0,14),'b2ecfb')
        text(key+'Label','Kit',(150,y-2,298,17),15,'ffffff')
    text('Gold','Kit',(486,84,51,21),16,'ffd780')
    for i,key in enumerate('QWERDF'):
        x,y,w=(190+46*i,17,40) if i<4 else (378+38*(i-4),22,31)
        panel(key+'Shade','Kit',(x,y,w,w),'020c18',.81,False)
        panel(key+'Flare','Kit',(x,y,w,w),'fff3b0',.32,False)
        panel(key+'Sweep','Kit',(x,y,w,2),'a4fff5',.94,False)
        text(key+'Cooldown','Kit',(x,y-1,w,w),19)
        panel(key+'Box','Kit',(x+w-12,y+w-12,13,13),'090f12',.97)
        text(key+'Label','Kit',(x+w-12,y+w-13,13,14),13,'fff4c7',key)
        if i<4:
            for j in range(3 if key=='R' else 5):
                panel(key+'Rank'+str(j+1),'Kit',(x+1+j*8,61,6,3),'efb849')
            picture(key+'Up','Kit',(x+10,-9,21,21),'Up',False)
    panel('CastRail',base,(-112,-143,224,6,.5,1),'09151c',.92,False)
    panel('CastGold','CastRail',(1,1,222,4),'9c7745')
    panel('CastTrack','CastRail',(2,1,220,4),'102b33')
    panel('CastFill','CastRail',(2,1,0,4),'24c8ce')
    panel('CastGlint','CastRail',(2,0,3,6),'fff4cc')
    text('CastName','CastRail',(-18,-23,260,21),16,'fff2d3')
    text('Notice',base,(-180,-159,360,32,.5,1),22,'ffe698')
    picture('Tip',base,(-165,-236,330,102,.5,1),'Tip',False)
    text('Title','Tip',(16,6,298,26),18,'ffe396','','Left')
    text('Detail','Tip',(16,36,298,42),16,'e3ede8','','Left')
    text('Cost','Tip',(16,78,298,17),14,'76d3e6','','Left')
    picture('Roster',base,(-238,-140,476,234,.5,.5),'Roster',False)
    text('RosterName','Roster',(0,5,476,26),18,'ffdfa3','T H E   H I G H   S T R E E T')
    for label,x,w in [('TRAINING GROUNDS',56,143),('CS',202,32),('HEALTH',235,104),('K / D / A',344,115)]:
        text('Column'+str(x),'Roster',(x,39,w,20),14,'99b8bb',label)
    for i in range(4):
        k='Row'+str(i)
        panel(k,'Roster',(16,65+40*i,444,35),'143f47' if not i else '3a2027')
        picture(k+'Portrait',k,(7,3,29,29),'Enemy' if i else 'Sir')
        text(k+'Name',k,(45,5,170,25),17,'fee4a1' if not i else 'ffe5dd','','Left')
        if i==0:text('RosterFarm',k,(186,5,32,25),16,'ffdf96')
        text(k+'Vitals',k,(219,5,104,25),16)
        text(k+'Kda',k,(328,5,115,25),16)
    picture('Aim',base,(0,0,20,20),'Aim',False)
    picture('Attack',base,(0,0,24,24),'Sword',False)
    return refs

if __name__=='__main__':
    root=Path(__file__).parent
    refs=install({'data':{'objects':[]}},root)
    target=root.parent/'Scripts/Lua/HudRefs.lua'
    header="""-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/HudRefs.lua
--  Description: Generated scene bindings for the match canvas. Rebuild with Art/hud.py.
-- =====================================================================================================================
"""
    tmp=target.with_suffix('.tmp')
    tmp.write_text(header+'\nreturn {\n'+''.join(f'    {k}="{v}",\n' for k,v in refs.items())+'}\n')
    tmp.replace(target)

