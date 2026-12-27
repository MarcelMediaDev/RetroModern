# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/match.py
#  Description: Install roster, objective plates, portraits and nine animated champion rigs.
# ======================================================================================================================

import copy
import json
import runpy
from pathlib import Path

root=Path(__file__).resolve().parent
pack=runpy.run_path(str(root/'packed.py'))
guid,save=pack['guid'],pack['save']
ids='binlid forklift hedge badger kettle pylon warden dart lollipop seer'.split()
hud=runpy.run_path(str(root/'hud.py'))

layers=('Aura','Left','Right','Seal','Type','Flash','Dust')
TICKS=hud['TICKS']
finals=['Final'+team+layer for team in ('Win','Loss') for layer in layers]

def ending_art():
    runpy.run_path(str(root/'finale.py'))['bake'](root.parent/'Assets/Match',save,guid)
    return '    ending={'+','.join(name+'="'+guid('Match/'+name+'.png')+'"' for name in finals)+'},\n'

def event_art():
    # Declare dynamic banner textures as scene dependencies before the first kill.
    for icon in ('Core','Inhibitor','Wave','dragon','herald','baron',*finals):
        name='BannerAsset'+icon
        yield dict(id=guid('match/'+name),parent=guid('match/Board'),components=dict(
            Metadata=dict(name=name,active=False),
            Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
            UiRect=dict(anchorX=0,anchorY=0,pivotX=0,pivotY=0,x=0,y=0,width=1,height=1,stretch=False),
            UiImage=dict(texture=guid('Match/'+icon+'.png'),smooth=True,tint=[1,1,1],opacity=1)))

def install(level,root):
    game=root.parent
    objects=level['data']['objects']
    src={o['id']:o for o in objects}
    refs={}
    created=[]
    portraits={}
    for name in ids:
        path=game/'Assets/Match'/('Select-'+name+'.png')
        portraits[name]=guid('Match/'+path.name)
        save(path,(game.parent.parent/'Interfaces/Desktop/art/lr'/('av-'+name+'.png')).read_bytes())
        save(path.with_suffix('.png.meta'),dict(format='rm.meta',version=1,data=dict(
            id=portraits[name],importer='texture',importerVersion=1,settings=dict(srgb=False),subAssets={})))
    def add(key,parent=None,rect=None,active=True,**parts):
        assert key not in refs
        refs[key]=guid('match/'+key)
        if rect:
            x,y,w,h,*anchor=rect
            ax,ay=anchor or (0,0)
            parts['UiRect']=dict(anchorX=ax,anchorY=ay,pivotX=0,pivotY=0,x=x,y=y,width=w,height=h,stretch=False)
        transform=parts.pop('Transform',dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]))
        created.append(dict(id=refs[key],parent=refs.get(parent,parent),components=dict(
            Metadata=dict(name=key,active=active),Transform=transform,**parts)))
    bones={'Torso':'','Head':'Torso','ArmL':'Torso','ArmR':'Torso','Weapon':'ArmR',
           'LegL':'','LegR':'','Cape':'Torso','Footing':''}
    for i in range(1,10):
        base='Bot'+str(i)
        add(base,active=False)
        for part,parent in bones.items():
            parts=copy.deepcopy(src[guid('actor/'+part)]['components'])
            parts.pop('Metadata')
            if part=='Footing' and i>4: parts['MeshRenderer']['mesh']=guid('mesh/Attack')
            add(base+part,base+parent,**parts)
    def panel(key,parent,rect,color,opacity=1,active=True):
        add(key,parent,rect,active,UiPanel=dict(color=hud['color'](color),opacity=opacity))
    def label(key,parent,rect,size,color='f1e7cd',text='',align='Center'):
        face='Match/PTSerif-Bold.ttf' if key=='Pick10Title' else 'Match/Lato-Bold.ttf'
        add(key,parent,rect,UiText=dict(font=guid(face),size=size,color=hud['color'](color),
                                     text=text,align=align,opacity=1,shadow=True))
    def image(key,parent,rect,texture,active=True):
        add(key,parent,rect,active,UiImage=dict(texture=texture,smooth=True,tint=[1,1,1],opacity=1))
    add('Overlay',UiCanvas=dict(scaleMode='FitScreen',referenceHeight=720,sortOrder=11,interactionPrompt=False))
    base='Overlay'
    for i in range(1,19):
        k='Plate'+str(i)
        if i<=9:
            panel(k,base,(0,0,100,13),'01090d',.95,False)
            panel(k+'Border',k,(-1,-1,102,1),'85e4ff' if i<=4 else 'ff937d')
            panel(k+'Trail',k,(2,2,96,7),'f4e3bf')
            panel(k+'HP',k,(2,2,96,7),'cc3044')
            for n in range(1,TICKS+1):
                panel(k+'Tick'+str(n),k,(0,2,1,4),'01090d',.85,False)
            panel(k+'Flash',k,(2,2,96,7),'ffffff',0,False)
            panel(k+'Mana',k,(2,10,96,2),'1a9eff')
            panel(k+'LevelFrame',k,(-18,-3,18,18),'07131f')
            label(k+'Level',k,(-18,-3,18,18),15,'ffd383')
            label(k+'Name',k,(-20,-21,140,18),15,'fff7e2')
        else:
            panel(k,base,(0,0,100,10),'04101a',1,False)
            panel(k+'HP',k,(2,2,96,6),'cc3044')
            label(k+'Name',k,(-42,-20,184,19),14)
        panel(k+'Dot',guid('hud/Chart'),(0,0,7,7),'dfc462',1,False)
    for i in range(1,31):
        panel('Def'+str(i),base,(0,0,86,8),'040d14',1,False)
        panel('Life'+str(i),'Def'+str(i),(2,2,82,4),'da535d')
    add('Board',UiCanvas=dict(scaleMode='FitScreen',referenceHeight=720,sortOrder=16,interactionPrompt=False))
    panel('Tab','Board',(-459,-245,918,490,.5,.5),'b49151',1,False)
    panel('Slate','Tab',(2,2,914,486),'04131e',.995)
    label('Banner','Tab',(200,9,518,31),22,'eed5a0','THE HIGH STREET')
    for j,title in enumerate(['The Borough','The Opposition']):
        x=14+450*j
        accent=['58e1d7','ff837b'][j]
        label('Side'+str(j),'Tab',(x,13,438,24),18,accent,title,'Right' if j else 'Left')
        panel('Edge'+str(j),'Tab',(x,45,440,2),accent)
        for col,offset,width in [('CHAMPION',8,163),('K / D / A',175,80),('CS',257,38),('BUILD',300,134)]:
            label(col+str(j),'Tab',(x+offset,48,width,23),12,'acbdc1',col)
        for r in range(5):
            k='Row'+str(j*5+r+1)
            panel(k,'Tab',(x,72+r*65,440,61),['102933','2b202b'][j])
            panel(k+'Edge',k,(0,0,3,61),accent)
            image(k+'Face',k,(8,8,44,44),portraits[ids[j*5+r]])
            label(k+'Hero',k,(58,6,117,25),16,'fff2ce','','Left')
            label(k+'Name',k,(58,31,118,22),12,'b4c7c8','','Left')
            label(k+'Stats',k,(174,8,82,44),16)
            label(k+'Farm',k,(256,8,40,44),15,'ead19a')
            for n in range(6):
                dx=300+n*23
                panel(k+'Slot'+str(n),k,(dx,20,21,21),'040e15')
                image(k+'Item'+str(n),k,(dx,20,21,21),guid('Match/Gear1.png'),False)
    panel('Track','Tab',(14,404,890,1),'856333')
    for j in range(3):
        label('Timer'+str(j),'Tab',(14+j*297,410,296,32),17,'ffda8c')
    label('Hint','Tab',(14,447,890,30),15,'bbd5d3')
    panel('Picker','Board',(-454,-192,908,384,.5,.5),'c5a269',1,False)
    panel('Ink','Picker',(2,2,904,380),'081926')
    label('Heading','Picker',(0,12,908,40),26,'f5dcab','CHOOSE YOUR CHAMPION')
    for i,name in enumerate(ids):
        k='Pick'+str(i+1)
        panel(k,'Picker',(18+175*(i%5),68+134*(i//5),170,127),'143042')
        image(k+'Face',k,(46,6,78,78),portraits[name])
        label(k+'Title',k,(0,84,170,22),17)
        label(k+'Role',k,(0,106,170,18),12,'89cace')
    label('Choice','Picker',(0,338,908,32),16,'eed5a0')
    label('Event','Board',(-350,54,700,40,.5,0),23,'ffe7af')
    label('Result','Board',(-420,-68,840,136,.5,.5),60,'ffe0a2')
    art=list(event_art())
    created.extend(art)
    owned=set(refs.values())|{o['id'] for o in art}
    objects[:]=[o for o in objects if o['id'] not in owned]+created
    for i in range(1,31):
        refs['Fort'+str(i)]=guid('match/Fort'+str(i))
    header=(game/'Scripts/Lua/HudRefs.lua').read_text().split('return {')[0].replace('HudRefs','MatchRefs').replace('Art/hud.py','Art/match.py')
    data='return {\n'+''.join(f'    ["{k}"]="{v}",\n' for k,v in refs.items())
    data+='    portraits={'+','.join(f'{k}="{v}"' for k,v in portraits.items())+'},\n'
    layout=runpy.run_path(str(root/'towers.py'))
    data+=ending_art()
    data+='    defences={\n'
    for sign in (1,-1):
        for x,y in layout['HOME']+layout['INHIBITORS'][:3]+[(-layout['CORE'],0)]:
            data+=f'        {{{x*sign},{-y*sign}}},\n'
    save(game/'Scripts/Lua/MatchRefs.lua',(header+data+'    }\n}\n').encode())

if __name__=='__main__':
    scene=root.parent/'Scenes/HighStreet.rmscene'
    level=json.loads(scene.read_bytes())
    install(level,root)
