# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-19
#  File:        Projects/TNRF/Games/HighStreet/Art/towers.py
#  Description: Shared defence positions for the High Street terrain and route bake.
# ======================================================================================================================

# Blender XY in metres. Outer, inner and gate towers on each road,
# followed by the paired guards at the council. Opponents rotate half a turn.
# Distance along X and signed offset across the lane. The outer lanes
# run along |x| + |y| = 89. Their four-unit offsets are 2.83 m normal.
MID = [(18,3),(40,-3)]
FLANK = [(23,-4),(45,4)]
def flank(bank):
    return [(-x,bank*(89-x+offset)) for x,offset in FLANK]+[(-65,24*bank)]

CENTRE = [(-x,y) for x,y in MID]+[(-62,0)]
GUARDS = [(-77,4),(-77,-4)]
HOME = flank(1)+CENTRE+flank(-1)+GUARDS

# Use road tangents so alternating verge offsets never skew the statues.
# The paired guards fan out by 15 degrees either side of the central road.
HEADINGS = {pos:0 for pos in CENTRE}
for side in (-1,1):
    HEADINGS.update({pos:45*side for pos in flank(side)})
for pos in GUARDS:
    HEADINGS[pos] = 15 if pos[1]>0 else -15
HEADINGS.update({(-x,-y):angle+180 for (x,y),angle in HEADINGS.items()})
INHIBITORS = [(x*s,y*s) for s in (1,-1) for x,y in [(-70,19),(-69,0),(-70,-19)]]
for lane in (MID,FLANK):
    assert all(a[1]*b[1]<0 for a,b in zip(lane,lane[1:]))
TOWERS = HOME + [(-x, -y) for x, y in HOME]
assert set(HEADINGS)==set(TOWERS)
# Chamber centre, direction of the open throat and mineral variety.
CAMPS = [(s*x,s*y,s*a,s*b,k) for s in (1,-1) for x,y,a,b,k in
         [(-32,19,0,1,0),(-14,23,1,0,1),(-27,-30,0,1,3)]]
CORE = 84
SPAWN = 96
WALL = 39
WALL_START, WALL_END = 10, 34
