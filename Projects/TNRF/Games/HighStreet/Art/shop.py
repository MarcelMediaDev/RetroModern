# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/shop.py
#  Description: Paint market stock and assemble a separate, reusable in-match trading canvas.
# ======================================================================================================================

from pathlib import Path
import io
import json
import uuid
from PIL import Image, ImageDraw, ImageFont

def uid(key):
    return uuid.uuid5(uuid.NAMESPACE_URL, 'tnrf/high-street/'+key).hex

def write(path, data):
    if not path.exists() or path.read_bytes()!=data:
        tmp=path.with_suffix(path.suffix+'.tmp')
        tmp.write_bytes(data)
        tmp.replace(path)

def texture(folder, name, img):
    path=folder/(name+'.png')
    buf=io.BytesIO()
    img.resize((img.width//2,img.height//2),Image.Resampling.LANCZOS).save(buf,'PNG')
    write(path,buf.getvalue())
    key=uid('Match/'+path.name)
    meta=path.with_suffix('.png.meta')
    if meta.exists():
        assert json.loads(meta.read_text())['data']['id']==key
    else:
        write(meta,json.dumps(dict(format='rm.meta',version=1,data=dict(id=key,importer='texture',
            importerVersion=1,settings=dict(srgb=False),subAssets={})),indent=2).encode())
    return key

def stock_cells(root):
    # Pack each atlas cell into a standalone texture with an inset for filtering.
    cells=[]
    for number,count in [(1,8),(2,2)]:
        atlas=Image.open(root/f'Stock{number}.png').convert('RGB')
        stride=atlas.width/count
        assert atlas.width==atlas.height
        for row in range(count):
            for col in range(count):
                cells.append(atlas.crop((round(col*stride)+3,round(row*stride)+3,
                                         round((col+1)*stride)-3,round((row+1)*stride)-3)))
    return cells

def stock(folder,root):
    cells=stock_cells(root)
    pictures=[texture(folder,f'Gear{i+1}',cell.resize((256,256),Image.Resampling.LANCZOS))
              for i,cell in enumerate(cells[:18])]
    gear=Image.open(root/'Stock3.png').convert('RGB')
    for i in range(18):
        x,y=i%6,i//6
        w,h=gear.width/6,gear.height/3
        cell=gear.crop((round(x*w)+4,round(y*h)+4,round((x+1)*w)-4,round((y+1)*h)-4))
        pictures.append(texture(folder,f'Gear{i+19}',cell.resize((256,256),Image.Resampling.LANCZOS)))
    starters=Image.open(root/'Stock4.png').convert('RGB')
    stride=starters.width//3
    for i in range(3):
        cell=starters.crop((i*stride+4,4,(i+1)*stride-4,starters.height-4))
        pictures.append(texture(folder,f'Gear{i+37}',cell.resize((256,256),Image.Resampling.LANCZOS)))
    kits={}
    for i,key in enumerate('binlid forklift hedge badger kettle pylon warden dart lollipop seer'.split()):
        kit=Image.open(folder/'Kit.png').convert('RGBA')
        assert kit.size==(1100,220)
        for j in range(5):
            x,y,size=(151,24,31) if not j else (190+(j-1)*46,17,40)
            kit.paste(cells[18+i*5+j].resize((2*size,2*size),Image.Resampling.LANCZOS),(2*x,2*y))
        kits[key]=texture(folder,'Kit_'+key,kit.resize((2200,440),Image.Resampling.NEAREST))
    return pictures,kits

def panel(folder):
    img=Image.new('RGBA',(1824,1040))
    d=ImageDraw.Draw(img)
    def box(x,y,w,h,c,b=None):
        d.rectangle((2*x,2*y,2*(x+w)-1,2*(y+h)-1),c,b,2)
    def label(x,y,text,size=14,c='#c9ae75',anchor='lm'):
        d.text((2*x,2*y),text,c,ImageFont.truetype(str(folder/'Cinzel-Bold.ttf'),size*2),anchor=anchor)
    box(2,15,62,491,'#061921f8','#ae8b51')
    box(5,18,54,28,'#102832')
    box(5,458,54,44,'#10313b','#85734c')
    for x in (19,30,41):
        d.line((2*(x-3),975,2*x,981,2*(x+3),975),fill='#94ecdc',width=3)
    box(59,1,852,518,'#03151def','#b1955b')
    box(62,4,846,512,None,'#364447')
    box(560,5,347,510,'#07202bdd')
    box(558,4,1,512,'#796644')
    box(63,43,494,1,'#365054')
    box(77,55,330,30,'#061015','#61563f')
    box(417,55,125,30,'#13272a','#61563f')
    for y in (73,70,67):
        d.ellipse((854,2*y,876,2*y+10),fill='#b67b29',outline='#ebc16f',width=2)
    d.ellipse((178,126,198,146),outline='#c0ab81',width=3)
    d.line((195,143,204,152),fill='#c0ab81',width=3)
    label(578,24,'BUILDS INTO')
    label(883,23,'\xd7',23,'#cbb994','mm')
    for i in range(6):
        box(579+i*49,45,39,39,'#07151d','#374445')
        box(12,58+i*65,37,37,'#05111a','#957040')
    for i in range(6):
        box(78+i*43,463,38,38,'#031018','#514b37')
    box(63,450,494,1,'#375154')
    for i,title in enumerate(('SELL','UNDO')):
        box(345+i*100,465,94,34,'#142531','#786541')
        label(392+i*100,482,title,14,'#e5d2a5','mm')
    box(574,316,316,1,'#3c5054')
    box(575,466,314,36,'#04171f','#937947')
    for x in (60,910):
        d.polygon([(2*x,2),(2*(x+(14 if x==60 else -14)),2),(2*x,30)],fill='#b59552')
    return img

def card(active):
    img=Image.new('RGB',(592,864))
    d=ImageDraw.Draw(img)
    for y in range(864):
        t=1-abs(y/432-1)
        c=(34+int(t*42),35+int(t*29),30) if active else (12+int(t*15),26+int(t*14),35+int(t*12))
        d.line((0,y,591,y),fill=c)
    d.rectangle((0,0,591,863),outline='#f6cd60' if active else '#4b5558',width=6 if active else 3)
    d.line((35,638,556,638),fill='#67624e',width=3)
    d.polygon([(296,604),(330,638),(296,672),(262,638)],fill='#051821',outline='#ba9c64',width=4)
    d.polygon([(296,620),(304,638),(296,656),(288,638)],fill='#efcb83')
    return img

def install(level,root):
    folder=Path(root).parent/'Assets/Match'
    pictures,kits=stock(folder,Path(root))
    cards=[texture(folder,'Offer'+str(i),card(i)) for i in range(2)]
    back=texture(folder,'Exchange',panel(folder))
    objects=level['data']['objects']
    refs={}
    def add(name,parent,rect,kind,parts,active=True):
        refs[name]=uid('shop/'+name)
        components=dict(Metadata=dict(name='Guild'+name,active=active),Transform=dict(
            position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]))
        components[kind]=parts
        if rect:
            x,y,w,h,*anchor=rect
            a,b=anchor or (0,0)
            components['UiRect']=dict(anchorX=a,anchorY=b,pivotX=0,pivotY=0,x=x,y=y,width=w,height=h,stretch=False)
        objects.append(dict(id=refs[name],parent=refs.get(parent),components=components))
    def image(name,parent,rect,key,active=True):
        add(name,parent,rect,'UiImage',dict(texture=key,smooth=True,tint=[1,1,1],opacity=1),active)
    def txt(name,x,y,w,size,c,align='Left',parent='Window',h=28):
        add(name,parent,(x,y,w,h),'UiText',dict(font=uid('Match/Lato-Bold.ttf'),size=size,
            color=[(i/255)**2.2 for i in bytes.fromhex(c)],text='',align=align,opacity=1,shadow=True))
    owned={uid('shop/Canvas')}
    while True:
        ids={o['id'] for o in objects if o.get('parent') in owned}
        if ids<=owned:break
        owned.update(ids)
    objects[:]=[o for o in objects if o['id'] not in owned]
    add('Canvas',None,None,'UiCanvas',dict(scaleMode='FitScreen',referenceHeight=720,sortOrder=15,interactionPrompt=False))
    # Runtime collects textures from scene properties before Lua swaps them.
    for key,tex in kits.items():
        image('Load_'+key,'Canvas',(0,0,1,1),tex,False)
    image('LoadOffer','Canvas',(0,0,1,1),cards[1],False)
    for i,pic in enumerate(pictures[21:],22):
        image('LoadStock'+str(i),'Canvas',(0,0,1,1),pic,False)
    for i in range(6):
        n=str(i+1)
        slot='Kit'+n
        image(slot,'Canvas',(185+28*(i%3),-79+28*(i//3),23,23,.5,1),pictures[0],False)
        add('Veil'+n,slot,(0,0,23,23),'UiPanel',dict(color=[.001,.006,.012],opacity=.77),False)
        txt('Timer'+n,0,0,23,13,'ffffff','Center',slot,23)
        add('KeyPlate'+n,slot,(-1,-1,10,11),'UiPanel',dict(color=[.005,.009,.012],opacity=.92),False)
        txt('Hotkey'+n,-1,-1,10,11,'ffe5ad','Center',slot,11)
        txt('Count'+n,11,11,12,12,'ffffff','Center',slot,12)
    image('Window','Canvas',(-456,-288,912,520,.5,.5),back,False)
    def line(name,x,y,w,h,c=(.16,.17,.13)):
        add(name,'Window',(x,y,w,h),'UiPanel',dict(color=list(c),opacity=1))
    gold='dfc28a'
    pale='ede2c7'
    for i,key in enumerate(('Rec','All','Sets')):
        txt(key,66+i*162,9,162,15,pale,'Center')
    line('Tab',78,41,140,2,(.09,.8,.83))
    txt('Query',111,56,265,15,'b4c8cb')
    txt('Clear',379,56,27,17,gold,'Center')
    txt('Heading',78,88,415,14,pale)
    txt('Gold',441,56,92,16,'ffdc8a','Right')
    txt('Bank',3,18,56,12,pale,'Center')
    txt('Switch',3,456,56,12,'a5f8e7','Center')
    for i in range(6):
        n=str(i+1)
        line('FilterBox'+n,78+i*78,92,74,24,(.007,.026,.036))
        txt('Filter'+n,78+i*78,90,74,13,pale,'Center')
    line('FilterBar',78,115,74,2,(.07,.74,.63))
    for name,x in [('Previous',78),('More',455)]:
        line(name+'Box',x,414,87,28,(.015,.055,.07))
        txt(name,x,414,87,13,pale,'Center')
    txt('Page',168,414,284,14,'cfdcda','Center')
    for i in range(6):
        image('Rail'+str(i+1),'Window',(14,60+i*65,33,33),pictures[i])
        txt('Tag'+str(i+1),4,91+i*65,53,13,gold,'Center')
    for i in range(3):
        n=str(i+1)
        x=78+158*i
        image('Card'+n,'Window',(x,117,148,216),cards[0])
        for prefix,y,size,c in [('Title',125,15,'ffd28c'),('Value',219,16,'ffdc89'),('Role',244,14,pale),('Note',286,13,'c3cdd0'),('Hint',302,13,'e2cfac')]:
            txt(prefix+n,x,y,148,size,c,'Center')
        image('Offer'+n,'Window',(x+41,155,66,66),pictures[0])
    txt('Common',78,336,460,14,pale)
    line('Select',0,0,48,48,(.94,.58,.15))
    line('Focus',0,0,48,48,(.1,.78,.82))
    line('Slot',0,461,42,42,(.88,.6,.19))
    for i,pic in enumerate(pictures[:21]):
        image('Stock'+str(i+1),'Window',(0,0,44,44),pic)
        txt('Cost'+str(i+1),0,0,60,14,'f4d69a','Center')
    for i in range(6):
        image('Bag'+str(i+1),'Window',(80+i*43,465,34,34),pictures[0],False)
        txt('BagCount'+str(i+1),17,18,17,13,'ffffff','Center','Bag'+str(i+1),16)
        txt('BagKey'+str(i+1),0,0,14,12,'ffdf9d','Center','Bag'+str(i+1),13)
        image('Next'+str(i+1),'Window',(581+i*49,47,35,35),pictures[0],False)
    for i,(x,y,w,h) in enumerate([(731,162,2,5),(650,166,164,2),(650,166,2,10),(812,166,2,10),
                                  (650,232,2,4),(610,235,82,2),(610,235,2,10),(690,235,2,10),
                                  (812,232,2,4),(772,235,82,2),(772,235,2,10),(852,235,2,10)]):
        line('Link'+str(i+1),x,y,w,h)
    for i,(x,y,size) in enumerate([(732,93,49),(651,176,36),(813,176,36),(611,245,33),(691,245,33),(773,245,33),(853,245,33)]):
        image('Tree'+str(i+1),'Window',(x-size//2,y,size,size),pictures[0])
        txt('Quote'+str(i+1),x-35,y+size-2,70,13,gold,'Center')
    image('Hero','Window',(577,329,44,44),pictures[0])
    txt('Name',633,323,255,18,'ffcc79')
    txt('Price',633,346,240,15,gold)
    txt('Stats',578,373,314,14,'a3ecd9')
    txt('Effect',578,394,315,14,'f2d5a4')
    txt('Flavour',578,414,314,13,'afbec2')
    txt('Status',578,436,310,14,'ecce91','Center')
    add('Button','Window',(577,468,310,32),'UiPanel',dict(color=[.01,.17,.17],opacity=1))
    txt('Action',577,470,310,16,'fff0cd','Center')
    target=Path(root).parent/'Scripts/Lua/ShopRefs.lua'
    header=(target.parent/'HudRefs.lua').read_text().split('return {')[0].replace('HudRefs.lua','ShopRefs.lua').replace('Art/hud.py','Art/shop.py')
    body='return {\n'+''.join(f'    {key}="{value}",\n' for key,value in refs.items())
    body+='    kits='+'{'+','.join(f'{k}="{v}"' for k,v in kits.items())+'}'+',\n'
    body+='    cards={'+','.join(f'"{v}"' for v in cards)+'},\n'
    write(target,(header+body+'    icons={'+','.join(f'"{v}"' for v in pictures)+'}\n}\n').encode())
    return refs

if __name__=='__main__':
    install({'data':{'objects':[]}},Path(__file__).parent)
