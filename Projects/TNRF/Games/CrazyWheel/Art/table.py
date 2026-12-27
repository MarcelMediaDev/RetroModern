# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/table.py
#  Description: Build the broadcast overlay and install the table sprites into a standalone rehearsal.
# ======================================================================================================================

"""Run tickets.py, table_art.py and table_sounds.py before installing into a staged project."""

import argparse
import json
from pathlib import Path
import uuid

from PIL import Image, ImageDraw, ImageFilter

import broadcast_art
import table_metal

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[4] / "Build/CrazyWheelStudioPreview/BetArt"
GOLD = 'ffe19d'


def uid(name):
    return uuid.uuid5(uuid.NAMESPACE_URL, 'CrazyWheel/Table/'+name).hex


def colour(rgb):
    return [n/3294.6 if n<11 else ((n/255+.055)/1.055)**2.4 for n in bytes.fromhex(rgb)]


def put(path, data):
    if path.is_file() and data == path.read_bytes():
        return
    scratch = path.with_suffix(path.suffix+'.tmp')
    scratch.write_bytes(data)
    scratch.replace(path)


def encode(data):
    return (json.dumps(data, indent=2, ensure_ascii=False)+'\n').encode()


def plates():
    OUT.mkdir(exist_ok=True,parents=True)
    def save(name, image):
        image.save(OUT/(name+'.png'))

    shade = Image.new('RGBA',(2,384))
    d = ImageDraw.Draw(shade)
    for j in range(384):
        v=j/383
        d.line((0,j,1,j),(15,6,19,int(241*(v*v*(3-2*v))**.7)))
    save('shade',shade)
    glass=Image.new('RGBA',(416,76))
    d=ImageDraw.Draw(glass)
    d.rounded_rectangle((2,3,414,75),38,(0,0,0,180))
    d.rounded_rectangle((2,1,414,71),38,(15,11,24,126),'#fffaeb9c',2)
    d.rounded_rectangle((6,5,410,67),35,outline='#fff3c12b',width=2)
    d.line((38,6,378,6),'#fff6d45b',2)
    save('glass',glass)
    table_metal.build(save)
    for name,stroke in [('glint','#ffe66f'),('shadow','#050010de')]:
        a=Image.new('RGBA',(360,210))
        d=ImageDraw.Draw(a)
        d.rounded_rectangle((26,26,334,184),6,stroke if name=='shadow' else None,stroke,11)
        a=a.filter(ImageFilter.GaussianBlur(10))
        if name=='glint':
            ImageDraw.Draw(a).rectangle((25,25,335,185),outline='#fffabc',width=5)
        save(name,a)
    # Always refresh the on-air sprites before install reads the staging
    # directory, even if it contains an earlier rehearsal's art.
    broadcast_art.build(OUT)


def install(game):
    folder=game/'Assets/Table'
    folder.mkdir(parents=True,exist_ok=True)
    scene=game/'Scenes/CrazyWheel.rmscene'
    level=json.loads(scene.read_bytes())
    objs=level['data']['objects']
    refs={}
    tex={}
    def import_file(source,kind):
        dest=folder/source.name
        meta=dest.with_name(dest.name+'.meta')
        key=uid('Assets/'+dest.name)
        if meta.exists():
            assert json.loads(meta.read_bytes())['data']['id']==key, 'Unexpected sidecar '+str(meta)
        else:
            settings={'srgb':False} if kind=='texture' else {}
            put(meta,encode(dict(format='rm.meta',version=1,data=dict(id=key,importer=kind,importerVersion=1,
                                                                      settings=settings,subAssets={}))))
        put(dest,source.read_bytes())
        return key
    font=import_file(game/'Interfaces/Fonts/Lato-Bold.ttf','font')
    for f in sorted(OUT.glob('*.png')):
        tex[f.stem]=import_file(f,'texture')
    def node(key,rect=None,parent='Board',**components):
        assert key not in refs
        refs[key]=uid(key)
        if rect:
            x,y,w,h,*anchor=rect
            ax,ay=anchor or (0,0)
            components['UiRect']=dict(x=x,y=y,width=w,height=h,anchorX=ax,anchorY=ay,
                                      pivotX=0,pivotY=0,stretch=False)
        return dict(id=uid(key),parent=uid(parent) if parent else None,components=dict(
            Metadata=dict(name='Table | '+key,active=True),
            Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),**components))
    made=[]
    def add(*args,**kw):
        made.append(node(*args,**kw))
    def image(key,art,x,y,w,h,parent='Board',opacity=1):
        add(key,(x,y,w,h),parent,UiImage=dict(texture=tex[art],tint=[1,1,1],opacity=opacity,smooth=True))
    def text(key,msg,x,y,w,h,size,parent='Board',c='ffffff',align='Center'):
        add(key,(x,y,w,h),parent,UiText=dict(text=msg,font=font,color=colour(c),opacity=1,
                                              align=align,shadow=True,size=size))
    add('Canvas',None,None,UiCanvas=dict(scaleMode='FitScreen',referenceHeight=720,sortOrder=22,interactionPrompt=False))
    add('Board',(-640,-720,1280,720,.5,1),'Canvas')
    image('Shade','shade',-900,313,3080,407)
    add('Corner',(-640,0,1280,57,.5,0),'Canvas')
    image('Provider','provider',1121,13,142,33,'Corner')
    image('FeedButton','feedPlate',14,11,154,40,'Corner')
    image('ChatIcon','feed',22,14,32,32,'Corner')
    text('Chat','Table feed',59,10,104,38,19,'Corner',align='Left')
    image('Logo','logo',98,517,108,108)
    image('Purse','wallet',14,628,276,78)
    for i,title in enumerate(['Balance','Total']):
        x,width = (22,130) if i==0 else (164,118)
        text(title+'Label',['BALANCE','TOTAL BET'][i],x,636,width,23,17,c='f8dd9f')
        text(title,'',x,660,width,36,27)
    image('Record','record',992,488,276,138)
    for i in range(21):
        x,y=1004+i%7*37,502+i//7*39
        image('History'+str(i+1),'mark1',x,y,30,30)
    image('Rules','switches',993,645,266,54)
    image('Audio','sound',1004,653,36,36)
    image('Clean','view',1049,653,36,36)
    image('Info','info',1097,653,36,36)
    text('TableLabel','PAY TABLE',1133,651,113,39,18)
    add('Open',(0,0,1280,720))
    image('Clock','clock',599,365,82,82,'Open')
    image('Arc','arc60',594,360,92,92,'Open')
    image('Tip','arctip',625,353,30,30,'Open')
    text('Count','12',588,364,104,80,54,'Open')
    for i in range(1,9):
        k=str(i)
        x=309+164*((i-1)%2)+344*((i-1)//4)
        y=451+89*((i-1)//2%2)
        add('Card'+k,(x,y,154,79),'Open')
        par='Card'+k
        image('Shadow'+k,'shadow',-13,-8,180,105,par)
        image('Glow'+k,'glint',-13,-13,180,105,par)
        image('Ticket'+k,'ticket'+k,0,0,154,79,par)
    for i,x in enumerate((468,812),1):
        image('Group'+str(i),'group',x-32,503,64,64,'Open')
    add('Rail',(0,0,1280,720),'Open')
    image('Rack','tray',303,631,674,78,'Rail')
    for key,x,label in [('Undo',402,'UNDO'),('Double',878,'DOUBLE')]:
        image(key,key.lower(),x-22,647,44,44,'Rail')
        text(key+'Label',label,313 if x<640 else 904,644,65,50,16,'Rail',align='Right' if x<640 else 'Left')
    image('Halo','halo',0,0,66,66,'Rail')
    for i in range(1,8):
        image('Chip'+str(i),'chip'+str(i),481+53*(i-1)-23,646,46,46,'Rail')
    for i in range(1,9):
        image('Backing'+str(i),'entry',0,0,124,54)
        image('Wager'+str(i),'mark'+str(i),0,0,29,29)
    for i in range(1,9):
        k=str(i)
        image('Stack'+k,'stack4',0,0,36,36)
        text('Stake'+k,'',0,0,36,36,16)
    image('Lock','lockPlate',522,638,236,48)
    image('CueIcon','mark6',0,0,38,38)
    text('LockText','',522,638,236,48,19,c=GOLD)
    add('Feature',(14,545,276,76))
    image('Hot','boostPlate',0,0,276,76,'Feature')
    image('HotIcon','mark1',14,11,50,50,'Feature')
    text('HotTag','',73,10,112,23,15,'Feature',GOLD,'Left')
    text('HotText','',73,31,113,31,21,'Feature',align='Left')
    text('HotValue','',193,10,74,52,26,'Feature',GOLD)
    add('Win',(303,612,674,96))
    image('Frame','receipt',0,0,674,96,'Win')
    image('Winner','mark1',19,17,58,58,'Win')
    text('ResultTitle','',94,14,184,32,22,'Win',GOLD,'Left')
    text('Prize','',94,43,184,32,19,'Win',align='Left')
    for k,label,x in [('Return','RETURNED',285),('Net','NET CHANGE',478)]:
        text(k+'Label',label,x,11,188,25,18,'Win',GOLD)
        text(k+'Value','',x,41,188,41,32,'Win')
    for i in range(1,17):
        image('Spark'+str(i),'arctip',0,0,18,18)
    for i in range(1,9):
        image('Coin'+str(i),'chip2',0,0,24,24)
    image('Hint','hintPlate',410,306,460,48)
    text('TipText','',410,305,460,48,18)
    add('Log',(12,53,286,304),'Corner')
    image('LogGlass','sheet',0,0,286,304,'Log')
    text('FeedTitle','TABLE FEED',17,10,250,33,16,'Log',GOLD,'Left')
    for i in range(8):
        text('Line'+str(i+1),'',17,44+28*i,253,28,15,'Log','ffffff','Left')
    text('Credits','SHOW CREDITS ONLY',7,269,272,23,15,'Log',GOLD)
    add('Guide',(425,88,430,534))
    image('GuideGlass','sheet',0,0,430,534,'Guide')
    text('Title','PAY TABLE',19,15,392,42,26,'Guide',GOLD)
    text('Exit','X',377,16,40,40,19,'Guide')
    for i,(msg,x) in enumerate([('TICKET',58),('POCKETS',199),('PROFIT',325)]):
        text('Heading'+str(i),msg,x,60,80,24,14,'Guide',GOLD,'Left')
    for i in range(1,9):
        key=str(i)
        image('GuideMark'+key,'mark'+key,25,86+(i-1)*34,29,29,'Guide')
        for kind,x in [('Name',61),('Odds',200),('Pays',326)]:
            text(kind+key,'',x,85+(i-1)*34,132,31,17,'Guide','ffffff','Left')
    text('Policy','',15,364,400,148,16,'Guide','f6e1bf')
    for sound,volume in dict(Pick=.44,Land=.60,Group=.54,Undo=.48,Time=.38,Lock=.52,Pay=.56).items():
        key='Bet'+sound
        clip=game/('Assets/Audio/'+key+'.wav.meta')
        guid=json.loads(clip.read_bytes())['data']['id']
        add(key,None,None,AudioSource=dict(sound=guid,volume=volume,pitch=1,loop=False,playOnStart=False,
                                            spatial=False,minDistance=1,maxDistance=25,bus='Effects'))
    # The runtime imports only resources referenced by the scene. Keep the
    # alternate sprite frames in one disabled gallery, outside the draw list.
    linked={o['components']['UiImage']['texture'] for o in made if 'UiImage' in o['components']}
    add('Variants',None,None)
    made[-1]['components']['Metadata']['active']=False
    for name,key in tex.items():
        if key not in linked:
            image('Variant_'+name,name,0,0,1,1,'Variants')
    # Keep the existing Blast Off selector children above the cockpit plate
    # in depth-first canvas order, even after re-running this builder.
    owned=set(refs.values())|{uid('Divider'),uid('Local')}
    owned.update(uid('Variant_'+key) for key in tex)
    index=next((i for i,o in enumerate(objs) if o['id'] in owned),len(objs))
    objs[:]=[o for o in objs if o['id'] not in owned]
    objs[index:index]=made
    assert len({o['id'] for o in objs})==len(objs)
    put(scene,encode(level))
    header=(HERE/'../Scripts/Lua/Show.lua').read_text().splitlines()[:8]
    header[5]='--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/TableRefs.lua'
    header[6]='--  Description: Broadcast scene references generated by Art/table.py.'
    lines=header+['','return {']
    live={k:v for k,v in refs.items() if not k.startswith('Variant')}
    for name,items in [('nodes',live),('pictures',tex)]:
        lines.append('    '+name+'={')
        lines.extend('        ["'+key+'"]="'+value+'",' for key,value in items.items())
        lines.append('    },')
    put(game/'Scripts/Lua/TableRefs.lua',('\n'.join(lines+['}'])+'\n').encode())
    print(len(refs),'table objects,',len(tex),'textures installed in',game)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--project',type=Path,default=HERE.parent)
    plates()
    install(parser.parse_args().project)

