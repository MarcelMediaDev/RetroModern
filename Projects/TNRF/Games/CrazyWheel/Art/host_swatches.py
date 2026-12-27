# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/host_swatches.py
#  Description: Map local pattern coordinates onto the studio presenter's fitted portrait and fabric atlas.
# ======================================================================================================================

"""Atlas coordinates in glTF convention, top left to bottom right."""
RECTS = {
    'skin': (.025,.78,.47,.965), 'hair': (.02,.02,.184,.455),
    'pink': (.018,.52,.48,.72), 'green': (.52,.52,.98,.72),
    'white': (.53,.765,.97,.814), 'gold': (.53,.852,.97,.906),
    'dark': (.55,.932,.95,.983), 'black': (.61,.94,.63,.974),
}


def uv(key,u,v):
    x,y,r,b = RECTS[key]
    return x+u*(r-x), y+v*(b-y)
