# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/scoreplate.py
#  Description: Draw the engraved High Street scoreboard and role insignia at twice UI resolution.
# ======================================================================================================================

from pathlib import Path
from PIL import Image, ImageDraw

def bake():
    scale = 4
    image = Image.new('RGBA', (928*scale, 530*scale))
    draw = ImageDraw.Draw(image)
    def coords(lst):
        return [round((n+40*(i%2))*scale) for i,n in enumerate(lst)]
    def line(points, color, width=1):
        draw.line(coords(points), color, width=round(width*scale), joint='curve')
    def poly(points, color):
        draw.polygon(coords(points), color)
    def bevel(x,y,w,h,r,fill,edge):
        p=[x+r,y,x+w-r,y,x+w,y+r,x+w,y+h-r,x+w-r,y+h,x+r,y+h,x,y+h-r,x,y+r,x+r,y]
        poly(p,fill)
        line(p,edge)
    def gem(x,y,r,c):
        poly([x-r,y,x,y-r,x+r,y,x,y+r],c)
        poly([x-r,y,x,y-r,x,y],'#fff0bb')
        poly([x-r,y,x,y+r,x,y],'#926239')
    def ring(x,y,r,c,edge):
        draw.ellipse(coords([x-r,y-r,x+r,y+r]),c,edge,width=scale)
    def gradient(x,y,w,h,a,b):
        for i in range(w):
            t=i/w
            color=tuple(round(v*(1-t)+u*t) for v,u in zip(bytes.fromhex(a),bytes.fromhex(b)))
            draw.rectangle(coords([x+i,y,x+i+1,y+h]),color)
    gold,light,ink,brass='#c09958','#ffe3a2','#06111c','#675134'
    bevel(2,14,924,475,22,'#03080f','#221c16')
    bevel(4,16,920,471,20,ink,gold)
    bevel(9,21,910,462,17,'#0b1a25',brass)
    for side in range(2):
        x=16+454*side
        tint=['#64e5f5','#ff8877'][side]
        deep=['#114560','#572136'][side]
        def mirror(points):
            return [928-v if i%2==0 and side else v for i,v in enumerate(points)]
        for n in range(3):
            line(mirror([6+n*3,71,6+n*3,38+n*2,28+n*2,16+n*3,203,16+n*3]),[gold,brass,brass][n])
        poly(mirror([17,60,17,40,32,25,399,25,429,60]),deep)
        for n in range(9):
            line(mirror([206+n*19,27,231+n*19,58]),'#2e4b56' if not side else '#603141',.5)
        line(mirror([17,60,386,60,405,41,435,41]),tint,1.5)
        for offset in (0,7,14):
            gem(374+offset if not side else 554-offset,60,2.7,gold)
        # A pair of crenellated gatehouses bookend the score.
        for dx in (0,8):
            poly(mirror([31+dx,51,32+dx,41,30+dx,39,30+dx,35,32+dx,35,33+dx,37,35+dx,35,
                         37+dx,35,37+dx,39,35+dx,41,36+dx,51]),light)
        line(mirror([29,52,46,52]),gold,2)
        for r in range(5):
            y=90+r*66
            gradient(x,y,442,63,['103448','3c2234'][side],['091721','140f1b'][side])
            if r==2 and not side:
                gradient(x,y,442,63,'14506a','112635')
                line([x,y,x+442,y],gold)
                line([x,y+62,x+442,y+62],brass)
            line([x,y+63,x+442,y+63],'#30404a')
            for a in (173,255,294):
                line([x+a,y+13,x+a,y+50],'#364047',.75)
            bevel(x+6,y+7,49,49,4,ink,gold)
            line([x+7,y+14,x+7,y+11,x+10,y+8,x+24,y+8],light)
            # Different position marks beside the summoner line.
            glyphs=[[0,11,0,0,11,0,8,3,3,3,3,8],[6,12,0,2,4,5,5,0,7,6,12,2],
                    [0,9,9,0,12,0,12,3,3,12,0,12],[0,11,8,11,11,8,11,0,8,3,8,8,3,8],
                    [0,1,6,4,12,1,10,6,7,6,6,12,4,6,2,6]]
            poly([v+(x+62 if i%2==0 else y+37) for i,v in enumerate(glyphs[r])],tint)
            for n in range(6):
                a=x+298+24*n
                bevel(a,y+20,22,22,2,'#040c13','#534432')
                line([a+3,y+21,a+18,y+21],'#887048',.6)
                line([a+7,y+35,a+15,y+27],'#192631',1)
        for y in (90,420):
            gem(x,y,3,gold)
    line([464,70,464,425],brass)
    for r in range(6):
        gem(464,89+66*r,4,gold)
    for i in range(3):
        x=16+i*300
        bevel(x,431,296,46,9,'#08121d','#514634')
        col=['#f49353','#9dd5de','#ba90fe'][i]
        cx,cy=x+27,454
        ring(cx,cy,16,ink,gold)
        # Dragon wings, armoured eye and a three-pronged river crown.
        for side in (-1,1):
            shape=[[0,7,3,-6,13,-9,10,-3,8,-4,7,2,5,0,4,6],
                   [0,9,4,7,11,-7,5,-4,0,-10],[0,8,7,7,12,-8,5,-2,0,-11]][i]
            poly([v+cy if j%2 else v*side+cx for j,v in enumerate(shape)],col)
        gem(cx,cy,3,light)
    bevel(349,-35,230,50,21,ink,gold)
    for side in (-1,1):
        col='#65ebff' if side==-1 else '#ff8b81'
        x=464+side*89
        ring(x,-14,15,ink,brass)
        for wing in (-1,1):
            points=[0,7,3,-6,12,-9,10,-3,7,-4,7,2,5,0,4,6]
            poly([v-14 if i%2 else x+v*wing for i,v in enumerate(points)],col)
        gem(x,-14,3,light)
    # Clock medallion with mirrored feathered shoulders.
    for side in (1,-1):
        for i in range(3):
            x=464+side*(97-10*i)
            y=16+10*i
            poly([x,y,x-side*50,y,x-side*37,y+8,x-side*10,y+8],gold)
            line([x,y,x-side*50,y],light)
    bevel(403,8,122,60,26,ink,gold)
    bevel(407,12,114,52,23,'#0c202d',brass)
    for y in (8,68):
        gem(464,y,7,gold)
    for x in (415,513):
        gem(x,38,4,gold)
    out=Path(__file__).resolve().parents[1]/'Assets/Match/Roster.png'
    temp=out.with_suffix('.png.tmp')
    image.resize((1856,1060),Image.Resampling.LANCZOS).save(temp,format='PNG')
    temp.replace(out)

if __name__=='__main__':
    bake()
