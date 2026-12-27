# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/tactical.py
#  Description: Build the terrain chart, team portraits and reusable navigation overlays.
# ======================================================================================================================

import runpy
import numpy as np
from pathlib import Path
from PIL import Image, ImageDraw, ImageOps


def chart(root):
    with np.load(root/'Banks.npz') as banks:
        v,u=(np.indices((736,736))+.5-368)*212/688
        x,y=np.rint(512+2*(u-v)).astype(int),np.rint(512-2*(u+v)).astype(int)
        edge=np.maximum(abs(u),abs(v))
        ground=(banks['gap'][y,x]<0)&(edge<98)
        wet=banks['wet'][y,x]>0
    pixels=np.zeros((*u.shape,3),dtype=float)
    pixels[:]=[10,24,29]
    pixels[edge<99]=[13,35,33]
    pixels[ground]=[65,87,66]
    pixels[ground & ((abs(u+v)<10)|(edge>79))]=[154,137,102]
    pixels[wet & (edge<98)]=[39,119,147]
    pixels[ground & (u-v>114)]=[108,79,74]
    pixels[ground & (v-u>114)]=[69,99,116]
    pixels*=np.clip(1.09-.15*(edge/100)**2,.9,1.1)[:,:,None]
    img=Image.fromarray(pixels.astype('uint8'))
    d=ImageDraw.Draw(img)
    for inset,col,width in [(0,'#020b10',8),(7,'#a58450',4),(15,'#40504c',3)]:
        a,b=inset,735-inset
        d.line([(a+21,a),(b-21,a),(b,a+21),(b,b-21),(b-21,b),(a+21,b),(a,b-21),(a,a+21),(a+21,a)],col,width)
    return img


def badge(folder,key,color):
    img=Image.new('RGBA',(160,160))
    d=ImageDraw.Draw(img)
    for pad,c in [(0,'#020a10'),(6,color),(15,'#181316')]:
        d.ellipse((pad,pad,159-pad,159-pad),fill=c)
    mask=Image.new('L',(120,120))
    ImageDraw.Draw(mask).ellipse((0,0,119,119),255)
    face=ImageOps.fit(Image.open(folder/f'Select-{key}.png').convert('RGB'),mask.size,Image.Resampling.LANCZOS)
    img.paste(face,(20,20),mask)
    d.arc((7,7,152,152),206,302,'#fff3c4',4)
    return img


def fort(role,c):
    img=Image.new('RGBA',(96,96))
    d=ImageDraw.Draw(img)
    points=[(10,10),(28,10),(28,27),(39,27),(39,10),(57,10),(57,27),(68,27),(68,10),
            (86,10),(86,40),(69,52),(74,73),(84,73),(84,86),(12,86),(12,73),(22,73),(27,52),(10,40)]
    if role!='Tower':
        points=[(48,5),(89,48),(48,91),(7,48)]
    d.polygon(points,c)
    d.line(points+[points[0]],'#07101a',10,joint='curve')
    if role=='Core':d.ellipse((30,30,66,66),'#fff7b8','#271825',6)
    return img


def install(level,root):
    tools=runpy.run_path(str(root/'shop.py'))
    uid,write,texture=map(tools.get,('uid','write','texture'))
    folder=root.parent/'Assets/Match'
    objects=level['data']['objects']
    objects[:]=[o for o in objects if not o['components']['Metadata']['name'].startswith('Tactical')]
    parent=uid('hud/Chart')
    target=next(o for o in objects if o['id']==parent)
    target['components']['UiImage']['texture']=texture(folder,'TacticalChart',chart(root))
    refs={}
    def add(key,box,kind,active=True,**props):
        x,y,w,h=box
        refs[key]=uid('tactical/'+key)
        components=dict(Metadata=dict(name='Tactical'+key,active=active),
            Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
            UiRect=dict(anchorX=0,anchorY=0,pivotX=0,pivotY=0,x=x,y=y,width=w,height=h,stretch=False))
        components[kind]=dict(opacity=1,**props)
        objects.append(dict(id=refs[key],parent=parent,components=components))
    def image(key,box,tex,active=False):
        add(key,box,'UiImage',active,texture=tex,smooth=True,tint=[1,1,1])
    def panel(key,box,color,active=True):
        add(key,box,'UiPanel',active,color=color)
    def label(key,box,size):
        add(key,box,'UiText',text='',font=uid('Match/Lato-Bold.ttf'),color=[1,.85,.55],size=size,shadow=True,align='Center')
    tables=[]
    for side,c in [('blue','#3ebaff'),('red','#ff473a')]:
        pictures={}
        for key in 'binlid forklift hedge badger kettle pylon warden dart lollipop seer'.split():
            tex=texture(folder,'Tactical'+side+key,badge(folder,key,c))
            image('Pre'+side+key,(0,0,1,1),tex)
            pictures[key]=tex
        tables.append(side+'={'+','.join(f'{k}="{v}"' for k,v in pictures.items())+'}')
        for role,start,end,size in [('Tower',1,11,10),('Inhibitor',12,14,9),('Core',15,15,14)]:
            marker=texture(folder,'Tactical'+side+role,fort(role,c))
            for i in range(start,end+1):
                image('Site'+str(i+(15 if side=='red' else 0)),(0,0,size,size),marker)
    for i in range(1,97):
        panel('Trail'+str(i),(0,0,2,2),[.37,1,.74],False)
    dest=Image.new('RGBA',(96,96))
    d=ImageDraw.Draw(dest)
    d.ellipse((8,8,87,87),outline='#052527',width=21)
    d.ellipse((12,12,83,83),outline='#81ffcb',width=11)
    image('Goal',(0,0,10,10),texture(folder,'TacticalGoal',dest))
    for i in range(1,10):
        image('Scout'+str(i),(0,0,19,19),tex)
    image('SelfFace',(0,0,23,23),tex)
    for i in range(4):
        x,n=8+44*i,str(i+1)
        image('Ally'+n,(x,-54,36,36),tex,True)
        panel('Trim'+n,(x,-20,36,12),[.48,.31,.11])
        panel('Track'+n,(x+1,-19,34,10),[.002,.007,.012])
        panel('Life'+n,(x+2,-18,32,4),[.18,.79,.11])
        panel('Power'+n,(x+2,-13,32,3),[.018,.38,1])
        panel('Badge'+n,(x+24,-33,15,13),[.009,.013,.018])
        label('Rank'+n,(x+24,-33,15,13),11)
        label('Dead'+n,(x,-49,32,22),15)
    lua=root.parent/'Scripts/Lua'
    header=(lua/'ShopRefs.lua').read_text().split('return {')[0].replace('ShopRefs','TacticalRefs').replace('shop.py','tactical.py')
    fields=[f'{key}="{value}"' for key,value in refs.items()]+tables
    write(lua/'TacticalRefs.lua',(header+'return {\n    '+',\n    '.join(fields)+'\n}\n').encode())

