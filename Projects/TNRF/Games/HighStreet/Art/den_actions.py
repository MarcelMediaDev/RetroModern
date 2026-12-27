# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-21
#  File:        Projects/TNRF/Games/HighStreet/Art/den_actions.py
#  Description: Pose the six High Street wildlife rigs for the Blender and game performances.
# ======================================================================================================================

from math import sin, tau


REST = (0, 0, 0, 0, 0, 0)


def _ramp(t, start, end):
    x = max(0., min(1., (t-start)/(end-start)))
    return x*x*(3-2*x)


def _beat(t, start, apex, end):
    return _ramp(t,start,apex) - _ramp(t,apex,end)


def _idle(role, part, side, t):
    # A delayed second harmonic lets the extremities catch up with the trunk.
    a = tau*t
    breath = sin(a)
    sway = sin(a*2)
    echo = sin(a-.65)
    if part == "Head":
        if role == "Cap":
            return (0,0,.052*sway,3*sway,5*breath,7*echo)
        if role == "Crown":
            return (.047*breath,0,.062*echo,4*echo,4*breath,9*breath)
        if role == "Spring":
            return (0,0,.045*breath,3*sway,3*echo,11*breath)
        return (0,0,.028*breath,3*echo,0,5*breath)
    if part == "Jaw":
        gap = {"Kite":6,"Crown":8,"Toll":3,"Cap":4,"Furnace":4,"Spring":3}[role]
        return (0,0,0,gap*(1+echo),0,0)
    if part == "Tail":
        return (0,0,0,5*echo,0,14*echo if role=="Kite" else 6*echo)
    if part == "Wing":
        return (0,0,0,7*echo,-side*(24*breath+4*sway),side*6*echo)
    if part == "Arm":
        if role == "Crown":
            return (0,0,0,11*echo,side*(8+7*breath)+4*sway,side*6*echo)
        if role == "Spring":
            return (0,0,0,-6*side*sway,side*(5+3*echo),5*breath)
        if role == "Cap":
            return (0,0,0,9*echo,side*8*sway,4*breath)
        return (0,0,0,4*echo-3*side*sway,-side*3*breath,3*echo)
    if part == "Leg" and role == "Kite":
        return (0,0,0,9*breath+3*side*sway,side*4*echo,0)
    return REST


def _attack(role, part, side, t):
    # The common contact marker is 60%. Each attack has a different lead and recovery.
    wind = _beat(t,0,.44,.601)
    hit = _beat(t,.44,.60,.81)
    recoil = _beat(t,.63,.8,1)
    if part == "Head":
        if role == "Cap":
            return (0,-.1*hit,.123*wind-.16*hit+.032*recoil,
                    -15*wind+31*hit-8*recoil,7*wind-4*hit,17*wind-11*hit)
        if role == "Kite":
            return (0,.123*wind-.177*hit,.089*wind,
                    -25*wind+16*hit-4*recoil,0,9*wind)
        if role == "Crown":
            return (0,.134*wind-.206*hit,.072*wind-.144*hit,
                    -16*wind+14*hit-5*recoil,4*wind,-12*wind+7*hit)
        if role == "Spring":
            return (0,-.04*hit,.073*wind,-9*wind+7*hit,0,-8*wind+6*hit)
        if role == "Toll":
            return (0,.115*wind-.127*hit,0,8*wind-12*hit,0,0)
        return (0,-.074*hit,0,-13*wind+16*hit,6*wind,10*wind-11*hit)
    if part == "Jaw":
        if role in ("Kite","Crown"):
            # Hold the gape through contact, then clap the lower jaw shut.
            return (0,0,0,28*_ramp(t,.16,.54)-28*_ramp(t,.63,.73)-7*recoil,0,0)
        return (0,0,0,14*wind+5*hit,0,0)
    if part == "Tail":
        return (0,0,0,6*wind+3*hit,0,(23*wind-22*hit+7*recoil)*(1 if role=="Kite" else .42))
    if part == "Wing":
        return (0,0,0,-15*wind+16*hit,side*(-47*wind+32*hit-12*recoil),
                side*(-13*wind+9*hit))
    if part == "Arm":
        if role == "Furnace":
            # Weight shifts into the right hammer before both fists hit the ground.
            lead = _beat(t,0,.33,.58) if side>0 else wind
            return (0,-.07*hit,.045*lead,-98*lead+21*hit-11*recoil,
                    -side*12*lead,side*(7*lead-13*hit))
        if role == "Toll":
            return (0,-.105*hit,0,-31*wind+16*hit-8*recoil,
                    -side*12*wind,side*(18*wind-24*hit))
        if role == "Spring":
            snap = hit if side>0 else _beat(t,.26,.49,.71)
            return (0,0,0,-13*wind+38*snap-7*recoil,
                    side*(19*wind-13*snap),side*(14*wind-19*snap))
        if role == "Crown":
            # Rear the paired lanterns into a halo then lash the ground.
            return (0,0,0,-24*wind+61*hit-11*recoil,side*(22*wind-6*hit),
                    side*8*wind)
        return (0,0,0,-28*wind+21*hit,side*(-33*wind+15*hit),side*9*wind)
    if part == "Leg" and role == "Kite":
        return (0,0,0,30*wind-39*hit,side*8*hit,0)
    return REST


def _death(role, part, side, t):
    shock = _beat(t,0,.16,.43)
    slack = _ramp(t,.17,.82)
    stagger = _ramp(t,.12 if side>0 else .29,.79)
    if part == "Head":
        return (0,0,-.072*slack,-21*shock+16*slack,15*slack,11*shock)
    if part == "Jaw":
        return (0,0,0,17*shock+11*slack,0,0)
    if part == "Wing":
        return (0,0,0,-8*slack,side*(-23*shock+49*stagger),side*31*stagger)
    if part == "Tail":
        return (0,0,0,11*shock-8*slack,0,14*shock-12*slack)
    if part == "Arm":
        if role == "Crown":
            return (0,0,0,46*stagger,side*(25*shock+63*stagger),0)
        return (0,0,0,-19*shock+22*stagger,side*(15*stagger-14*shock),side*14*slack)
    if part == "Leg":
        return (0,0,0,-14*shock+22*stagger,side*11*stagger,0)
    return REST


def pose(role,joint,clip,t):
    """Return pivot-relative Blender XYZ metres and Euler degrees. Jaw follows Head."""
    side = -1 if joint.endswith('L') else 1
    part = joint[:-1] if joint.endswith(('L','R')) else joint
    if clip == 'idle':
        return _idle(role,part,side,t)
    if clip == 'attack':
        return _attack(role,part,side,t)
    if clip == 'death':
        return _death(role,part,side,t)
    raise ValueError(clip)

