# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/hud_art.py
#  Description: Bake the illustrated field kit, instrument bezels and tactical map from the arena clearance fields.
# ======================================================================================================================

from pathlib import Path
from math import cos,sin,tau
import json,uuid
import numpy as np
from PIL import Image, ImageDraw
from towers import TOWERS, CAMPS, INHIBITORS, CORE

game=Path(__file__).resolve().parents[1]
out=game/'Assets'/'Match'
out.mkdir(exist_ok=True)
client=game.parents[1]/'Interfaces'
def asset(name,raw):
    file=out/name
    uid=uuid.uuid5(uuid.NAMESPACE_URL,'tnrf/high-street/Match/'+name).hex
    font=name.endswith('.ttf')
    meta=dict(format='rm.meta',version=1,data=dict(id=uid,importer='font' if font else 'texture',
        importerVersion=1,settings={} if font else dict(srgb=False),subAssets={}))
    for dest,data in [(file,raw),(out/(name+'.meta'),json.dumps(meta,indent=2).encode())]:
        tmp=dest.with_suffix(dest.suffix+'.tmp')
        tmp.write_bytes(data)
        tmp.replace(dest)

asset('Lato-Bold.ttf',(client/'Fonts/Lato-Bold.ttf').read_bytes())
(game/'Art'/'Lato-OFL.txt').write_bytes((client/'Fonts/OFL.txt').read_bytes())

# Supersampled heraldic plates with etched metal edges.
S=4
ink='#040d14'
slate='#132733'
bronze='#7d5a31'
gold='#cf9e52'
ivory='#ffe9a6'
teal='#1fc3c8'
def start(w,h):
    global img,d
    img=Image.new('RGBA',(w*S,h*S))
    d=ImageDraw.Draw(img)
def save(name):
    import io
    buf=io.BytesIO()
    img.resize((img.width//2,img.height//2),Image.Resampling.LANCZOS).save(buf,format='PNG')
    asset(name+'.png',buf.getvalue())
def coords(xy):return [round(S*u) for u in xy]
def rect(x,y,w,h,c):d.rectangle(coords([x,y,x+w,y+h]),fill=c)
def oval(x,y,w,h,c):d.ellipse(coords([x-w,y-h,x+w,y+h]),fill=c)
def poly(xy,c):d.polygon(coords(xy),fill=c)
def line(xy,c,width=1):d.line(coords(xy),fill=c,width=round(S*width),joint='curve')
def plate(x,y,w,h,k,c,edge):
    pts=[x+k,y,x+w-k,y,x+w,y+k,x+w,y+h-k,x+w-k,y+h,x+k,y+h,x,y+h-k,x,y+k,x+k,y]
    poly(pts,c)
    line(pts,edge)
def gem(x,y,r,c):
    poly([x-r,y,x,y-r,x+r,y,x,y+r],c)
    poly([x-r,y,x,y-r,x,y],ivory)

def icon(x,y,size,key):
    plate(x-2,y-2,size+4,size+4,1,bronze,gold)
    rect(x-1,y-1,size+2,size+2,ink)
    base,glow={'P':('#114442','#74d377'),'Q':('#293240','#de7a32'),'W':('#172c63','#0fd7ff'),
               'E':('#133348','#5de5af'),'R':('#401535','#e6483c'),'D':('#633221','#ffbe26'),'F':('#450e20','#ee4519')}[key]
    rect(x,y,size,size,base)
    def p(c,*xy):poly([(y if i%2 else x)+u*size/40 for i,u in enumerate(xy)],c)
    def o(c,u,v,r):oval(x+u*size/40,y+v*size/40,r*size/40,r*size/40,c)
    p(glow,1,38,17,13,38,1,28,23)
    p(glow,10,39,31,27,37,11,37,32)
    if key=='Q':
        p(ink,2,31,21,12,10,9,25,3,37,7,36,20,27,25,29,15,8,39)
        p('#a1bece',3,33,27,9,31,12,7,38)
        p('#fff0c6',4,32,28,8,29,11,4,35)
        p('#ffe8b5',12,9,26,4,36,7,35,18,29,22,31,12)
        p('#c47836',25,9,36,7,31,12)
    elif key=='W':
        p('#67eeff',20,1,37,8,33,26,20,39,7,26,3,8)
        p('#174560',20,4,34,10,30,25,20,35,10,25,6,10)
        for r,c in [(13,ink),(12,'#e4fbff'),(10,'#5597ad'),(8,'#244a6d'),(5,'#b7e8ee'),(3,'#416e84')]:o(c,20,18,r)
        p(ivory,10,10,18,5,22,6,15,12)
    elif key=='E':
        p('#defddd',0,29,18,17,12,15,34,5,28,17,38,11,25,25,9,36,15,26)
        p('#1b596d',5,29,27,14,20,23)
        p('#aaf4ee',0,20,12,9,8,16)
        p('#1b4244',15,39,38,20,31,31)
    elif key=='R':
        p('#ffd263',1,19,11,25,6,5,18,18,23,0,26,17,39,7,31,25,39,18,28,38,11,38)
        p(ink,6,17,35,17,30,35,11,35)
        p('#fff2ac',2,16,11,13,16,7,25,7,29,13,38,16,38,18,2,18)
        p('#fc9a36',10,21,14,21,18,36,13,33)
        p('#ff4a23',19,21,23,21,21,37)
        p('#fc9a36',27,21,31,21,28,33,24,36)
    elif key=='D':
        p('#ffffad',0,19,16,16,22,1,24,15,40,16,24,22,17,39,14,23)
        p('#fff',31,1,21,16,30,17,6,38,16,23,10,22)
    elif key=='F':
        p('#ff7f1e',8,32,4,12,13,19,19,1,31,20,35,12,35,29,24,38,14,37)
        p('#ffef65',11,30,13,21,17,25,21,10,29,28,24,36,17,37)
        p('#fffded',16,30,21,22,25,31,21,36)
    else:
        for r,c in [(15,ink),(13,'#a0d974'),(10,'#264734')]:o(c,20,20,r)
        p('#d5ffbd',16,9,24,9,24,16,31,16,31,24,24,24,24,31,16,31,16,24,9,24,9,16,16,16)

start(550,110)
plate(1,20,548,98,9,ink,bronze)
plate(4,23,542,94,7,slate,gold)
plate(6,25,538,91,6,ink,bronze)
plate(138,6,318,109,11,slate,gold)
plate(142,10,310,108,9,ink,bronze)
line([151,7,444,7],ivory,.7)
for i in range(3):
    y=40+i*25
    oval(20,y,8,8,slate)
    if i==0:poly([13,y+6,20,y-5,27,y-7,25,y-1,15,y+7],ivory);line([13,y-1,20,y+6],gold,2)
    elif i==1:poly([13,y,20,y-6,18,y-2,26,y-2,20,y+7,21,y+2,13,y+2],teal)
    else:
        oval(20,y,6,6,'#567577');oval(20,y,4,4,ink);oval(20,y,2,2,ivory)
    line([32,y+11,54,y+11],'#26414b',.7)
for r,c in [(46,ink),(44,gold),(43,'#493821'),(41,'#244858'),(39,ivory),(38,ink)]:oval(102,56,r,r,c)
for i in range(10):
    a=i*tau/10
    gem(102+42*cos(a),56+42*sin(a),1.8,gold)
for r,c in [(13,ink),(12,gold),(10,ink)]:oval(102,92,r,r,c)
for i,k in enumerate('QWER'):icon(190+i*46,17,40,k)
icon(151,24,31,'P')
for i,k in enumerate('DF'):icon(378+i*38,22,31,k)
for y in [67,86]:
    plate(148,y,302,18,2,'#071317','#5a5943')
for i in range(6):
    x,y=459+i%3*28,30+i//3*28
    plate(x,y,25,25,2,'#0f1c24','#465766')
    line([x+1,y+21,x+1,y+1,x+24,y+1],'#020609',1.4)
    gem(x+12,y+12,2,'#2a3f44')
for y in [97,94,91]:
    oval(474,y,6,2.5,bronze); oval(474,y-1,6,2,ivory); oval(474,y-1,4,1,gold)
save('Kit')

from scoreplate import bake
bake()
for name,w,h in [('Score',251,32),('Tip',330,102)]:
    start(w,h)
    plate(1,1,w-2,h-2,8,ink,gold)
    plate(4,4,w-8,h-8,6,'#0a1a23','#4c4840')
    line([12,1,w-12,1],ivory,.7)
    for x in [4,w-4]:gem(x,h/2,3,gold)
    if name=='Score':
        for x in [75,171]: line([x,7,x,h-7],bronze)
        line([14,5,35,5],teal,2);line([45,5,66,5],'#ef6353',2)
    else:
        line([16,33,w-16,33],bronze)
    save(name)
start(21,21)
for r,c in [(10,ink),(9,gold),(7,'#25424a')]:oval(10,10,r,r,c)
rect(5,9,10,2,ivory);rect(9,5,2,10,ivory)
save('Up')
from accolade import bake as bake_accolade
bake_accolade()
start(20,20)
oval(10,10,9,9,ink)
oval(10,10,7,7,gold)
oval(10,10,5,5,'#0b2534')
for i in range(4):
    a=i*tau/4
    line([10+4*cos(a),10+4*sin(a),10+10*cos(a),10+10*sin(a)],ivory,2)
save('Aim')
start(20,20)
poly([0,2,7,3,16,12,19,11,12,19,11,16,2,8],ink)
poly([2,3,6,4,15,13,13,15,3,7],'#ff7257')
line([3,4,14,14],ivory)
line([11,17,17,11],gold,2)
save('Sword')
start(40,40)
oval(20,20,19,19,ink)
oval(20,20,18,18,ivory)
oval(20,20,16,16,gold)
oval(20,20,14,14,'#49251d')
poly([16,9,24,9,22,22,18,22],ivory)
oval(20,28,2.6,2.6,ivory)
save('Ping')
start(184,184)
plate(0,0,184,184,6,ink,bronze)
plate(3,3,178,178,4,'#101d22',gold)
banks=dict(np.load(game/'Art'/'Banks.npz'))
for i in range(172*S):
    v=i/(172*S)*212-106
    for j in range(172*S):
        u=j/(172*S)*212-106
        x,y=round(512+2*(u-v)),round(512-2*(u+v))
        c='#182f32'
        if max(abs(u),abs(v))<98:
            c='#465045' if banks['gap'][y,x]<0 else '#203b35'
            if banks['wet'][y,x]>0:c='#327f93'
            if banks['gap'][y,x]<0 and (abs(u+v)<10 or max(abs(u),abs(v))>79):c='#968366'
            if abs(u-v)>114 and banks['gap'][y,x]<0:c='#586167'
        img.putpixel((6*S+j,6*S+i),tuple(bytes.fromhex(c[1:]))+(255,))
def dot(x,y,r,c):
    u,v=92+(x-y)*172/212,92+(-y-x)*172/212
    oval(u,v,r+1,r+1,ink)
    oval(u,v,r,r,c)
    oval(u-.3,v-.5,r*.5,r*.5,ivory)
for x,y,*_ in CAMPS:dot(x,y,1.7,'#c2bb77')
for x,y in TOWERS+INHIBITORS+[(-CORE,0),(CORE,0)]:dot(x,y,5 if abs(x)==CORE else 2.5,teal if x<0 else '#fe554e')
save('Chart')


