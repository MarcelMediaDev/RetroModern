# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/blast_stage.py
#  Description: Assemble the sixty enamel sectors, illuminated gold centre and three crowned lamps.
# ======================================================================================================================

"""Run with Python, NumPy and Pillow. The lens looks along +X with +Z to its right."""

from io import BytesIO
from math import cos, sin, tau, pi
from pathlib import Path
import json
import runpy
import uuid

import blast_world
import blast_hub
import numpy as np
from PIL import Image, ImageDraw, ImageFont

GAME = Path(__file__).resolve().parents[1]
ASSETS = GAME / 'Assets'
BUILD = GAME.parents[3] / 'Build/CrazyWheelStudioPreview'
PACK = runpy.run_path(str(GAME.parent / 'HighStreet/Art/packed.py'))
PRIZES = (25,5,40,10,20,5,50,15,10,35,5,100,20,10,50,5,30,15,10,60,15,5,45,20,10,30,5,80,20,10,
          40,5,25,10,60,20,5,30,10,45,15,20,5,50,10,25,5,75,15,20,40,5,15,25,10,100,10,20,5,20)
PIVOT = [6.13, 1.55, 2.28]
cells, manifest = {}, {}


def save(file, data):
    PACK['save'](file, data)


def guid(key):
    return uuid.uuid5(uuid.NAMESPACE_URL, 'tnrf/crazy-wheel/blast/'+key).hex


def metadata(file, importer, settings, parts=()):
    path = file.with_name(file.name+'.meta')
    if path.exists():
        data = json.loads(path.read_bytes())['data']
        assert data['importer']==importer and set(data['subAssets'])==set(parts)
        return data['id']
    assert not file.exists(), f'Restore {path}'
    data = dict(id=guid(file.name), importer=importer, importerVersion=2 if importer=='material' else 1,
                settings=settings, subAssets={k: guid(k) for k in parts})
    save(path, dict(format='rm.meta', version=1, data=data))
    return data['id']


def part(label, art=None):
    name = 'Blast'+label
    mat = 'b49c2e093a1d5d2d896fbe59bdff46b1'
    if art:
        file = ASSETS/'Textures'/(name+'.png')
        ink = metadata(file, 'texture', {'srgb': True})
        stream = BytesIO()
        art().save(stream, 'PNG')
        save(file,stream.getvalue())
        file = ASSETS/'Materials'/(name+'.rmmat')
        mat = metadata(file,'material',{'display': True})
        if not file.exists():
            save(file,dict(format='rm.material',version=2,data=dict(baseColor=[1.,1.,1.],texture=ink,doubleSided=True)))
        assert json.loads(file.read_bytes())['data']['texture']==ink
    manifest[name] = dict(position=PIVOT, material=mat)
    cells[name] = ({},[])
    return cells[name]


def gradient(t, stops):
    u = np.linspace(0,1,len(stops))
    return np.stack([np.interp(t,u,c) for c in zip(*stops)],axis=-1).astype(np.float32)


def rgb(arr):
    return Image.fromarray(np.clip(arr,0,255).astype(np.uint8))


def star(d,x,y,r,ink):
    d.polygon([(x+sin(i*pi/4)*r*(.22 if i%2 else 1),y+cos(i*pi/4)*r*(.22 if i%2 else 1))
              for i in range(8)],fill=ink)


def lettering(txt,w,h,ink='white',font='impact.ttf',pad=0):
    f=ImageFont.truetype('C:/Windows/Fonts/'+font,206)
    x,y,r,b=f.getbbox(txt)
    mask=Image.new('L',(r-x+2*pad,b-y+2*pad))
    ImageDraw.Draw(mask).text((pad-x,pad-y),txt,font=f,fill=255,stroke_width=pad)
    layer=Image.new('RGBA',(w,h),ink)
    layer.putalpha(mask.resize((w,h),Image.Resampling.LANCZOS))
    return layer


# The press sheet holds the sixty tapered pockets in fifteen columns.
# Reusing the white swatch also lets the raised ribs and spokes turn with the dial.
TILE_W, TILE_H, COLUMNS = 184, 860, 15
SHEET_W, SHEET_H = TILE_W*COLUMNS, TILE_H*4+32
STEP = tau/60
WHITE = (.5,(SHEET_H-14)/SHEET_H)
METAL = ((125,43,10),(233,124,27),(255,217,89),(255,255,206),(255,189,54),(132,49,6))
ENAMEL = (
    ('056cd0','2fd6ff'), ('b2140c','ff5034'), ('d46409','ffbd18'),
    ('9b0e85','ff53c9'), ('006442','1bc76c'), ('9e1b0f','ff4425'),
    ('371692','994eff'), ('d84704','ff9021'), ('006998','1adaf7'),
    ('cd4904','ffaf20'), ('9d0851','ff3281'), ('006a35','20d777')
)


def numeral(char,width,height):
    # Bright porcelain inlay over two stamps. The deep edge keeps the gold
    # and amber faces legible when seen through the host's wider camera.
    glyph = Image.new('RGBA',(width+26,height+30))
    font = 'georgiab.ttf' if char!='x' else 'ariblk.ttf'
    for pad,y,c in ((12,5,'#481415'),(10,0,'#763508'),(5,0,'#fff088'),(0,0,'#fffced')):
        layer=lettering(char,width+2*pad,height+2*pad,c,font,pad)
        glyph.alpha_composite(layer,(13-pad,12-pad+y))
    return glyph


def dial():
    sheet=Image.new('RGB',(SHEET_W,SHEET_H),'white')
    y,x=np.mgrid[:TILE_H,:TILE_W].astype('f')
    x=(x+.5)/TILE_W
    y=(y+.5)/TILE_H
    edge=np.minimum(x,1-x)
    shine=.64+.18*np.sin(11*y)+.17*np.cos(6*x+3.3)
    shine+=.105*np.sin(55*x)**2*np.clip(y-.59,0,.6)
    shine+=.22*np.exp(-((x+.42*y-.43)*6)**2)
    sheets=[]
    for low,high in ENAMEL:
        a=gradient(shine,[tuple(bytes.fromhex(c)) for c in (low,high)])
        a+=np.maximum(0,1-np.abs(y-.035-.063*x)*24)[...,None]*53
        ink=rgb(a)
        d=ImageDraw.Draw(ink)
        for inset,colour,line in ((2,'#662413',5),(7,'#ffd868',4),(11,'#b35417',3)):
            d.rounded_rectangle((inset,inset,TILE_W-1-inset,TILE_H-1-inset),18,outline=colour,width=line)
        for y0,r in ((737,17),(791,9)):
            star(d,92,y0,r,'#ffe094')
        d.line((92,712,92,659),fill='#fed077',width=3)
        sheets.append(ink)
    stamps={}
    for i,value in enumerate(PRIZES):
        tile=sheets[(i+2*(i//12))%len(sheets)].copy()
        digits=str(value)
        # All rows use the same optical weight despite the physical taper.
        size={1:190,2:163,3:134}[len(digits)]
        start={1:152,2:97,3:38}[len(digits)]
        for j,char in enumerate(digits+'x'):
            height=size if char!='x' else 93
            top=start+j*(size+25)+(23 if char=='x' else 0)
            width=105 if char=='x' else (77 if char=='1' else 113)
            key=(char,width,height)
            if key not in stamps:
                stamps[key]=numeral(*key)
            layer=stamps[key]
            tile.paste(layer,((TILE_W-layer.width)//2,top-12),layer)
        sheet.paste(tile,((i%COLUMNS)*TILE_W,(i//COLUMNS)*TILE_H))
    return sheet


def vertex(x,y,z,c=(1.,1.,1.),u=.5,v=.5):
    return (x,y,z,-1.,0.,0.,*c,u,v)


def quad(mesh,*corners):
    verts,indices=mesh
    a,b,c,d=[verts.setdefault(v,len(verts)) for v in corners]
    p,q,r,s=(v[:3] for v in corners)
    if p!=q and p!=r and q!=r:
        indices.extend((a,b,c))
    if p!=r and p!=s and r!=s:
        indices.extend((a,c,d))


def disc(mesh,depth,r,n=192):
    centre=vertex(depth,0,0)
    def rim(a):
        x,y=sin(a),cos(a)
        return vertex(depth,y*r,x*r,(1.,1.,1.),.5+x*.5,.5-y*.5)
    for i in range(n):
        quad(mesh,centre,rim((i+1)*tau/n),rim(i*tau/n),centre)


def ink(code,k=1):
    return tuple(min(1,(v/255)**2.2*k) for v in bytes.fromhex(code))


def polar(x,r,a,colour,*uv):
    return vertex(x,r*cos(a),r*sin(a),colour,*uv)


def brass(k,shine=1):
    return tuple(min(1,(v/255)**2.2*shine) for v in METAL[k])


def gilded(mesh,r,w,x,uv=()):
    # Lathed gold with a rolled outer bead and a darker return into the case.
    steps=240
    prev=None
    for j in range(steps+1):
        a=j*tau/steps
        k=.79+.29*cos(2*a-.76)+.56*max(0,cos(6*a-1))**8
        row=[polar(x+w*dx,r+w*dr,a,brass(shade,k),*uv) for dr,dx,shade in
             ((-1,.68,0),(-.89,.23,1),(-.62,.10,2),(-.38,0,3),(.34,.19,4),(.77,.30,1),(1,.61,5))]
        if prev:
            for i in range(1,len(row)):
                quad(mesh,prev[i-1],prev[i],row[i],row[i-1])
        prev=row


def ring(mesh,r0,r1,x0,x1,c0,c1,uv=()):
    for i in range(240):
        a,b=i*tau/240,(i+1)*tau/240
        quad(mesh,polar(x0,r0,a,c0,*uv),polar(x1,r1,a,c1,*uv),
             polar(x1,r1,b,c1,*uv),polar(x0,r0,b,c0,*uv))


def lamp(mesh,r,a,x,size,bright=False,uv=()):
    # A glass lens above a real metal socket. Bulbs switch separately in banks of three.
    def loop(depth,radius,colour):
        return [vertex(x-depth*size,r*cos(a)+radius*size*cos(j*tau/10),
                       r*sin(a)+radius*size*sin(j*tau/10),ink(colour),*uv) for j in range(10)]
    rows=((.52,.97,'ffca53'),(.94,.75,'fffbb0'),(1.12,0,'ffffff')) if bright else (
        (0,1,'8a3609'),(.23,.92,'ffe796'),(.37,.76,'ff8218'),(.62,0,'ffe674'))
    prev=loop(*rows[0])
    for row in rows[1:]:
        current=loop(*row)
        for j in range(10):
            quad(mesh,prev[j-1],current[j-1],current[j],prev[j])
        prev=current


def ribbon(mesh,a,r0,r1,x,w0,w1):
    def piece(r,w,k):
        return vertex(x+abs(k)*.006,r*cos(a)-w*k*sin(a),r*sin(a)+w*k*cos(a),
                      brass(3 if not k else 1 if k<0 else 5),*WHITE)
    for k in (-1,0):
        quad(mesh,piece(r0,w0,k),piece(r1,w1,k),piece(r1,w1,k+1),piece(r0,w0,k+1))


def carousel():
    mesh=part('Dial',dial)
    for i in range(60):
        a=(i-.5)*STEP
        left,top=i%COLUMNS*TILE_W,i//COLUMNS*TILE_H
        def tile(u,v):
            return polar(-.023,.982-.482*v,a+STEP*u,(1.,1.,1.),
                         (left+1+u*(TILE_W-2))/SHEET_W,(top+1+v*(TILE_H-2))/SHEET_H)
        # Subdivide through the taper so the vertical type stays centred.
        for j in range(8):
            for k in range(3):
                quad(mesh,tile(k/3,j/8),tile(k/3,(j+1)/8),tile((k+1)/3,(j+1)/8),tile((k+1)/3,j/8))
        ribbon(mesh,a,.49,.995,-.035,.0024,.0034)
        lamp(mesh,.989,a,-.037,.007,True,WHITE)
    # The inner ring is open. Twelve pairs of polished spokes meet the axle
    # at a slight angle, with a fine floating hoop crossing the spoke pairs.
    for i in range(12):
        a=i*tau/12
        ribbon(mesh,a,.226,.49,-.011,.014,.009)
        ribbon(mesh,a+.044,.232,.495,.002,.0035,.003)
        lamp(mesh,.386,a,-.028,.009,True,WHITE)
    gilded(mesh,.385,.004,-.014,WHITE)
    gilded(mesh,.48,.017,-.048,WHITE)
    gilded(mesh,.501,.009,-.04,WHITE)


def bezel(body):
    # Only the outer moulding and stationary hub cast a backing. The open
    # annulus between them shows the stars through the moving spokes.
    ring(body,.462,1.072,.046,.046,ink('bc4d13'),ink('ffdf4e'))
    ring(body,.976,1.108,-.034,-.044,ink('ed7915'),ink('ffdc5c'))
    ring(body,1.109,1.122,-.043,.086,ink('f78911'),ink('8d2613'))
    ring(body,1.122,1.051,.086,.115,ink('ffbc37'),ink('af4916'))
    ring(body,.462,.462,.048,-.014,ink('883718'),ink('ffea97'))
    for r,w,x in ((.24,.015,-.102),(.265,.014,-.085),(.462,.007,-.023),
                  (.984,.008,-.047),(1.003,.011,-.051),(1.08,.007,-.053),(1.103,.022,-.064)):
        gilded(body,r,w,x)
    ring(body,.234,.279,-.093,-.054,ink('6f2512'),ink('f7b433'))
    ring(body,.279,.258,-.054,.082,ink('ae4a10'),ink('481421'))
    for i in range(48):
        lamp(body,.26,tau*i/48,-.093,.011,True)
    for i in range(120):
        lamp(body,1.096,tau*(i+.5)/120,-.065,.007,True)
    chases=[part('Chase'+str(i)) for i in range(3)]
    for i in range(60):
        a=i*STEP
        lamp(body,1.044,a,-.05,.026)
        lamp(chases[i%3],1.044,a,-.051,.026,True)
        lamp(body,1.045,a+STEP/2,-.049,.007,True)
    hub=part('Hub',lambda: blast_hub.enamel(rgb,gradient))
    blast_hub.build(hub,vertex,quad,disc,ring,ink)


def pointer(index):
    # Three independent enamel pendants with an illuminated lantern crown.
    a=(index-1)*STEP*3
    body=part('Rocket'+str(index))
    light=part('Burn'+str(index))
    dark,mid,bright,hot=(
        ('06492e','00c76b','32ff86','c9ffe5'),
        ('032774','00b2fa','1fd9ff','b7fcff'),
        ('a43409','ff9c0d','ffdd29','fffbc6')
    )[index]
    def point(u,v,x,c,k=1):
        return vertex(x,v*cos(a)-u*sin(a),v*sin(a)+u*cos(a),ink(c,k))
    def facets(mesh,profile):
        prev=None
        for scale,x,c in profile:
            row=[point(u*scale,1.125+(v-1.125)*scale,x,c,k)
                 for u,v,k in ((-.131,1.207,1.2),(-.12,1.219,1.4),(.12,1.219,.9),(.131,1.207,.8),
                               (.009,.992,.99),(0,.985,1),(-.009,.992,1.22))]
            if prev:
                for i in range(len(row)):
                    quad(mesh,prev[i-1],row[i-1],row[i],prev[i])
            prev=row
    # Set the brass chassis back from the three faceted glass faces.
    facets(body,[(.90,.024,'8e3010'),(1,-.119,'ffc942'),(.947,-.143,'fff9ce'),
                 (.90,-.146,'be6717'),(.86,-.150,dark),(.79,-.153,bright),
                 (.746,-.154,mid),(.18,-.166,bright),(.15,-.17,dark),(0,-.173,'ffdf86')])
    facets(light,[(.97,-.151,'fffef3'),(.91,-.156,hot),(.87,-.157,bright)])
    # Fluted bezel and coloured beacon, with a highlight on the left facet.
    def dome(mesh,profiles):
        prev=None
        for y,r,c in profiles:
            row=[]
            for j in range(24):
                t=tau*j/24
                k=.48+.55*max(0,cos(t))+.77*max(0,cos(t+.49))**31
                row.append(point(r*sin(t),y,-.046-r*cos(t),c,k))
            if prev:
                for j in range(24):
                    quad(mesh,prev[j-1],row[j-1],row[j],prev[j])
            prev=row
    dome(body,[(1.202,.079,'852608'),(1.221,.089,'ffbd26'),(1.234,.079,'fffbb3'),(1.24,.068,'a85a13'),
               (1.242,.066,dark),(1.313,.059,mid),(1.333,.049,bright),(1.342,0,hot)])
    dome(light,[(1.24,.068,mid),(1.284,.066,bright),(1.315,.059,hot),(1.334,.051,'ffffff'),(1.344,0,hot)])
    for sign in (-1,1):
        quad(body,point(sign*.11,1.18,-.08,'f6a336'),point(sign*.14,1.11,-.08,'fff1ac'),
             point(sign*.078,1.087,-.08,'b54411'),point(sign*.05,1.152,-.08,'973811'))
        for i in range(3):
            lamp(body,1.095+.031*i,a+sign*(.059+i*.012),-.158,.006,True)
    # A clear lit rail, with its centre completely open to the 3-D numerals.
    for sign in (-1,1):
        for i,j,c in ((.044,.049,bright),(.049,.056,'fffdd8'),(.056,.062,mid)):
            quad(light,polar(-.059,.498,a+i*sign,ink(c)),polar(-.059,.498,a+j*sign,ink(c)),
                 polar(-.059,.977,a+j*sign,ink(c)),polar(-.059,.977,a+i*sign,ink(c)))
    for y,w,c in ((.491,.014,hot),(.974,.01,bright)):
        quad(light,polar(-.06,y,a-.062,ink(c)),polar(-.06,y,a+.062,ink(c)),
             polar(-.06,y+w,a+.062,ink(c)),polar(-.06,y+w,a-.062,ink(c)))


def build():
    assert len(PRIZES)==60 and sum(PRIZES)==1500
    body=part('Orbit')
    blast_world.build(globals(),body)
    carousel()
    bezel(body)
    for i in range(3):
        pointer(i)
    file=ASSETS/'Models/BlastStage.glb'
    metadata(file,'gltf',{'scale':1},['mesh/'+k for k in sorted(cells)])
    PACK['pack'](file,cells)
    BUILD.mkdir(exist_ok=True,parents=True)
    save(BUILD/'BlastStage.json',manifest)
    for key,(verts,indices) in cells.items():
        print(key,len(verts),len(indices)//3)


if __name__=='__main__':
    build()
