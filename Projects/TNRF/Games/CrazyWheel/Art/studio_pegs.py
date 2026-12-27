# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_pegs.py
#  Description: Build the Pink Slip pegboard, rolled marquee and fifteen letter trays for the Crazy Wheel studio.
# ======================================================================================================================

from math import cos, pi, sin, tau

import bpy

import bonuses
from studio_cashier import _frame, _shell


def _marquee():
    # Trace one end of the ticket. Two scallops wrap each wax seal before the
    # upper edge rises over the title. Reflect the contour across the centre.
    edge = [(0, -.259)]
    for a, b, c in (
        ((.39,-.259), (.81,-.19), (1.053,-.208)),
        ((1.25,-.335), (1.49,-.3), (1.57,-.13)),
        ((1.79,-.11), (1.79,.11), (1.57,.13)),
        ((1.488,.318), (1.235,.37), (1.046,.191)),
        ((.78,.176), (.485,.315), (0,.315)),
    ):
        start = edge[-1]
        for i in range(1, 9):
            t = i/8
            u = 1-t
            edge.append(tuple(u**3*h+3*u*u*t*j+3*u*t*t*k+t**3*m for h,j,k,m in zip(start, a, b, c)))
    return edge + [(-x,z) for x,z in edge[-2:0:-1]]


def _circle(radius, sides):
    return [(radius*cos(tau*i/sides), radius*sin(tau*i/sides)) for i in range(sides)]


def build(collection, clay):
    def mount(label, data, x, y, z):
        item = bpy.data.objects.new("Pink Slip | "+label, data)
        item.location = (x,y,z)
        collection.objects.link(item)
        return item

    def form(label, sections, hollow=False):
        data = _shell(label, sections, clay, hollow)
        data.name = "Pink Slip | "+label
        return data

    def plate(label, w, h, r, depth, edge):
        return form(label, [(y, _frame(w-2*d,h-2*d,r-d)) for y,d in
                            ((depth,0), (edge,0), (.24*edge,.33*edge), (0,edge))])

    # One continuous double roll returns from the outside of the casting to the
    # recess around the board. The low plinth counterbalances the deep trays.
    shell = form("Frame", [
        (y,_frame(width,height,r)) for y,width,height,r in (
            (.523,4.91,2.41,.238), (.503,4.96,2.46,.263), (.47,4.99,2.49,.278),
            (.003,4.99,2.49,.278), (-.055,4.965,2.465,.265), (-.097,4.91,2.41,.238),
            (-.106,4.854,2.354,.21), (-.086,4.79,2.29,.178), (-.058,4.765,2.265,.166),
            (-.058,4.444,2.114,.14), (-.082,4.41,2.08,.123), (-.091,4.374,2.044,.105),
            (-.076,4.33,2.0,.083), (-.039,4.30,1.97,.068), (.523,4.30,1.97,.068),
        )], hollow=True)
    mount("Double rolled casting", shell, 0,0,1.394)
    mount("Board", plate("Board",4.42,2.08,.098,.44,.012), 0,.103,1.394)
    mount("Pedestal", plate("Pedestal",4.856,.204,.077,.89,.031), 0,-.337,.102)
    mount("Foot rail", plate("Foot rail",4.76,.068,.029,.055,.012), 0,-.365,.092)

    # Offset alternate rows by half a pitch. The last fourteen pins sit above the splits.
    pitch = .278
    pin = form("Peg", [(y, _circle(radius,10)) for y,radius in
                       ((.004,.048), (-.015,.048), (-.027,.031),
                        (-.149,.031), (-.16,.038), (-.17,.029))])
    for row in range(8):
        n = 14+row%2
        for i in range(n):
            mount(f"Peg {row+1}.{i+1:02d}", pin, (i-(n-1)/2)*pitch, .103, .787+.202*row)
    lamp = form("Lens", [(y,_circle(radius,12)) for y,radius in
                         ((.004,.058), (-.024,.061), (-.036,.047),
                          (-.037,.038), (-.053,.031), (-.066,.014))])
    for side, sign in (("Left",-1), ("Right",1)):
        for i in range(10):
            mount(f"{side} lamp {i+1:02d}", lamp, sign*2.3, -.058, .467+.206*i)

    # Cross sections in the YZ plane. Gravity takes the prize down the back
    # slope into a shallow, upturned pocket just behind each letter slot.
    tray = [(-.564,.336), (-.534,.291), (.112,.291), (.112,.515),
            (.092,.515), (-.303,.396), (-.458,.396), (-.495,.495),
            (-.52,.516), (-.552,.505), (-.564,.481)]
    half = 7.5*pitch+.017
    body = form("Return chute", [(half,tray), (-half,tray)])
    mount("Letter return", body, 0,0,0).rotation_euler.z = pi/2
    fin = [(-.52,.357), (.106,.357), (.106,.709), (-.11,.709), (-.285,.69),
           (-.4,.653), (-.484,.587), (-.52,.504)]
    divider = form("Fin", [(.015,fin), (-.015,fin)])
    # Each small trim needs just two segments per corner. Sink the rear flange
    # into the return chute, leaving the slot visibly lower than the rolled lip.
    def rim(w, h, r):
        return [p for i,p in enumerate(_frame(w,h,r)) if i%9 in (0,4,8)]

    tag = form("Slot bezel", [(.027, rim(.238,.104,.037)), (.008, rim(.238,.104,.037)),
                              (0, rim(.221,.087,.029)), (0, rim(.181,.044,.019)),
                              (.007, rim(.168,.034,.015)), (.027, rim(.168,.034,.015))], hollow=True)
    for i in range(16):
        x = (i-7.5)*pitch
        mount(f"Divider {i+1:02d}", divider, x,0,0).rotation_euler.z = pi/2
        if i < 15:
            mount(f"Tray {i+1:02d}", tag, x+pitch/2,-.58,.418)

    outline = _marquee()
    banner = form("Marquee", [(y, [(x*sx, z*sz) for x,z in outline]) for y,sx,sz in
                              ((.198,.978,.911), (.158,1,1), (-.151,1,1),
                               (-.184,.992,.96), (-.198,.983,.908),
                               (-.198,.973,.866), (-.179,.966,.813))])
    mount("Scalloped header", banner, 0,0,2.776)
    letter = bonuses.build("Pink Slip", clay)
    letter.name = "Pink Slip | Sealed envelope"
    for side, sign in (("Left",-1), ("Right",1)):
        token = mount(side+" seal", letter, 1.324*sign,-.175,2.78)
        token.scale = (.00348,)*3
        token.rotation_euler = (pi/2, sign*.147, 0)
    title = bpy.data.curves.new("Pink Slip | Raised lettering", 'FONT')
    title.body = "PINK SLIP"
    title.align_x, title.align_y = 'CENTER', 'CENTER'
    title.size, title.shear, title.space_character = .359, .16, 1.1
    title.extrude, title.bevel_depth = .019, .0045
    title.resolution_u, title.bevel_resolution = 5, 2
    title.materials.append(clay)
    mount("PINK SLIP", title, 0,-.19,2.783).rotation_euler.x = pi/2
