# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/orbital_bridge.py
#  Description: Build the curved glass treads, swept railings and running lights between the airlock and launch pad.
# ======================================================================================================================

from math import cos, sin, sqrt, tau


def build(parts, solid, glass, chase):
    """Write into the station meshes in metres. Each bay spans two glass panes."""
    vertex, quad, ink = (parts[k] for k in ("vertex", "quad", "ink"))

    def edge(t):
        # Keep the heel path level. The mouth broadens as it leaves the sill,
        # then opens into a small fan where the bridge meets the round platform.
        u = max(0., (t-9)/3)
        return 1.67-.15*u*u, .755+.135*min(1, t/2)+.164*u*u

    def v(t, y, z, colour, light=1.):
        centre, width = edge(t)
        world_z = centre+width*z
        x = 3.04+.53*t
        if t > 10:
            # Seat the last pane on the champagne lip. All glass, muntins and
            # edge ribbons use the same cross section at the landing.
            x += .5*(t-10)*(1.99-sqrt(1.99**2-(world_z-1.37)**2))
        return vertex(x, y, world_z, ink(colour, light))

    def sided(mesh, orientation, a, b, c, d):
        # Retain outward winding on mirrored pieces for the clay source.
        if orientation < 0:
            quad(mesh, a, d, c, b)
        else:
            quad(mesh, a, b, c, d)

    def ribbon(side, profile, centre_z, centre_y):
        # A longitudinal gradient with narrow highlights gives the handrail
        # its rolled chrome silhouette even when the camera passes underneath.
        prev = None
        for t in range(13):
            k = .87+.13*cos(t*.86)+.22*max(0., sin(t*1.7+side))**4
            row = [v(t, y, side*z, c, k) for z, y, c in profile]
            if prev:
                for i in range(len(row)-1):
                    sided(solid, side, prev[i], prev[i+1], row[i+1], row[i])
            if t in (0, 12):
                centre = v(t, centre_y, side*centre_z, "ecaf56")
                for a, b in zip(row, row[1:]):
                    sided(solid, side if t else -side, centre, a, b, centre)
            prev = row

    # Twelve distinct sheets. Centre UVs keep a consistent transmission
    # across each pane in the additive particle pass. The grooves, reflected
    # white bars and illuminated bevels are separate from the structural ribs.
    lanes = (-.836, -.798, -.44, 0., .44, .798, .836)
    tones = ("31cfea", "155787", "092e53", "121c3b", "15325d", "155787", "31cfea")
    for i in range(12):
        for j, (a, b) in enumerate(zip(lanes, lanes[1:])):
            c, d = tones[j:j+2]
            quad(glass, v(i, 0, a, c), v(i, 0, b, d), v(i+1, 0, b, d), v(i+1, 0, a, c))
            # Thin frames sit at floor level. The first one starts inside the
            # door moulding and the twelfth ends on the landing trim.
            for t, u, low, high in ((i, i+.023, "267793", "abfafa"),
                                    (i+.023, i+.045, "142239", "243955")):
                quad(solid, v(t, 0, a, low), v(t, 0, b, low), v(u, 0, b, high), v(u, 0, a, high))
            quad(solid, v(i, -.053, a, "192345"), v(i, -.053, b, "192345"),
                 v(i, 0, b, "6197b5"), v(i, 0, a, "6197b5"))
            for start, end, strength in ((.26, .36, .52), (.395, .425, 1.)):
                def streak(z, offset, k):
                    return v(i+offset+.21*z, 0, z, "94d6ff", strength*k)
                quad(glass, streak(a, start, .38), streak(b, start, .38),
                     streak(b, end, .035), streak(a, end, .035))

    for s in (-1, 1):
        # Two swept box spars, a recessed cyan strip and a gilt keel.
        ribbon(s, ((.83,-.135,"081333"), (.83,-.025,"154966"), (.84,.002,"a5feff"),
                   (.855,.003,"38ccff"), (.863,.009,"112653"), (.94,.009,"162446"),
                   (.95,.018,"ffce6a"), (1.,.018,"fff5c2"), (1.016,.012,"c96528"),
                   (1.04,-.008,"f4f6ff"), (1.04,-.045,"adbbd9"), (1.018,-.065,"455081"),
                   (1.018,-.088,"13224e"), (1.022,-.09,"71ffff"), (1.022,-.102,"24cefe"),
                   (1.018,-.106,"141943"), (1.,-.146,"291439"), (.97,-.161,"ffd879"),
                   (.955,-.17,"b85d24"), (.83,-.135,"092946")), .94, -.08)
        ribbon(s, ((.93,.755,"482739"), (.91,.769,"fff09a"), (.91,.776,"ffb052"),
                   (.919,.78,"56442d"), (.917,.79,"54f6ff"), (.909,.8,"d4ffff"),
                   (.917,.82,"dc852c"), (.943,.833,"ffdc89"), (.966,.835,"fffadb"),
                   (.996,.826,"e99635"), (1.012,.806,"854318"), (1.012,.79,"ffd685"),
                   (1.006,.774,"f6feff"), (.997,.761,"5688aa"), (.93,.755,"302049")), .964, .795)

        for i in range(12):
            # The inlaid runway arrows and corresponding beacons light in
            # sequence. Offset the inset from its socket to avoid depth ties.
            phase = chase[i % 3]
            for mesh, y, lead, tail, colour in ((solid, .012, .66, .30, "2d739b"),
                                                (phase, .016, .67, .29, "fffbd9")):
                for d in (-1, 1):
                    z = .90+d*.035
                    sided(mesh, -s*d, v(i+tail, y, s*z, colour), v(i+lead, y, s*.90, colour),
                          v(i+lead+.15, y, s*.90, colour), v(i+tail+.15, y, s*z, colour))
            for z, direction in ((.908,s), (1.013,-s)):
                sided(phase, direction, v(i+.18, .79, s*z, "ff983b"), v(i+.18, .81, s*z, "fffff2"),
                      v(i+.86, .81, s*z, "fffff2"), v(i+.86, .79, s*z, "ffb225"))
            # A smoke-blue balustrade with a bright line refracted at its base.
            for bottom, top, c, d in ((.018,.13,"2687aa","123869"), (.13,.68,"123869","0c1b3b"),
                                      (.68,.69,"57d4fd","3ab1d8"), (.69,.76,"123869","2b7aa3")):
                sided(glass, s, v(i, bottom, s*.96, c), v(i+1, bottom, s*.96, c),
                      v(i+1, top, s*.96, d), v(i, top, s*.96, d))

        for i in range(0, 12, 2):
            # Four-point foil stars float in the centre of each glass bay.
            t = i+1.32 if i < 10 else 11
            hub = v(t, .39, s*.96, "ffffdf")
            for j in range(4):
                a = tau*j/4
                def ray(length, da, colour):
                    return v(t+length*cos(a+da), .39+.68*length*sin(a+da), s*.96, colour)
                sided(solid, s, hub, ray(.059,-tau/8,"f9ac42"), ray(.195,0,"fffadc"),
                      ray(.059,tau/8,"ffdc84"))

        for i in range(0, 13, 2):
            # Fluted swept fins and an amber jewel set in a gold bezel.
            post = min(i+.18, 11.82)
            lean = -1 if i==12 else 1
            fin = ((.01,.0,.18), (.18,.035*lean,.16), (.61,.32*lean,.066), (.77,.38*lean,.13))
            profile = ((.90,"af862f"), (.919,"fff4c2"), (.949,"bb631d"),
                       (.982,"483764"), (1.012,"f2fbff"), (1.024,"a4a1cc"))
            for sign in (-1, 1):
                def face(row, z, colour):
                    y, offset, w = row
                    return v(post+offset+sign*w, y, s*z, colour)
                for a, b in zip(fin, fin[1:]):
                    for (z, c), (w, d) in zip(profile, profile[1:]):
                        sided(solid, s*sign, face(a, z, c), face(b, z, c), face(b, w, d), face(a, w, d))
                z = .90 if sign < 0 else 1.024
                for a, b in zip(fin, fin[1:]):
                    def seam(row, k, c):
                        return v(post+row[1]+k*row[2], row[0], s*z, c)
                    sided(solid, -s*sign, seam(a,-1,"7384ae"), seam(b,-1,"fffdf9"),
                          seam(b,1,"e5f0fe"), seam(a,1,"92b7dd"))
                def jewel(r, angle, offset, c):
                    return v(post+.034*lean+r*cos(angle), .154+.53*r*sin(angle), s*(z+sign*offset), c)
                rings = ((.13,.002,"193357"), (.108,.015,"ffda89"), (.078,.019,"b65c26"),
                         (.067,.020,"ffb64a"), (0.,.034,"fffadb"))
                for (r, h, c), (rr, hh, cc) in zip(rings, rings[1:]):
                    for j in range(10):
                        a, b = tau*j/10, tau*(j+1)/10
                        sided(solid, s*sign, jewel(r,a,h,c), jewel(r,b,h,c), jewel(rr,b,hh,cc), jewel(rr,a,hh,cc))
