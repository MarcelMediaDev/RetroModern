-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/BlastOff.lua
--  Description: Resolve the three rocket pointers from one physical dial and one committed stop.
-- =====================================================================================================================

-- Sixteen extra heel contacts in each direction across the glass causeway.
local travel=16/3
local BlastOff={
    travel=travel,enter=6.64,open=6.85+travel,lock=12.4+travel,press=15.4+travel,
    reveal=23.6+travel,exit=26.1+travel,door=27.23+2*travel,
    leave=30.35+2*travel,duration=37.75+2*travel,
    names={"EMERALD","AQUA","GOLD"}, maximum=100,
}

-- Stops count clockwise from the blue pointer. Green sits three sectors
-- to its left and gold sits three to its right on the same crown.
local awards={25,5,40,10,20,5,50,15,10,35,5,100,20,10,50,5,30,15,10,60,15,5,45,20,10,30,5,80,20,10,
              40,5,25,10,60,20,5,30,10,45,15,20,5,50,10,25,5,75,15,20,40,5,15,25,10,100,10,20,5,20}
local sectors=#awards
local pitch=360/sectors
local function valid(i,n)
    return type(i)=="number" and i>=1 and i<=n and i%1==0
end

function BlastOff.start()
    -- Keep the selector timeout and wheel independent of input and wager.
    return {kind="blast", elapsed=0, stop=math.random(sectors), fallback=math.random(3),
            angle=0,crossed=0,speed=0,landed=false}
end

function BlastOff.choose(p,rocket)
    if p.kind~="blast" or p.pick or not valid(rocket,3)
        or p.elapsed<BlastOff.open or p.elapsed>=BlastOff.lock then return false end
    p.pick,p.pickedAt=math.tointeger(rocket),p.elapsed
    return true
end

local function sector(p)
    return 1+(p.stop-1+(p.pick-2)*3)%sectors
end

function BlastOff.prize(p)
    if type(p)=="table" and p.kind=="blast" and p.landed and type(p.elapsed)=="number" and p.elapsed>=BlastOff.reveal
        and valid(p.stop,sectors) and valid(p.pick,3) and p.sector==sector(p)
        and p.prize==awards[p.sector] then return p.prize end
end

local function ease(u)
    u=math.max(0,math.min(1,u))
    return u*u*(3-2*u)
end

function BlastOff.doors(t)
    local exit=BlastOff.exit+travel
    -- Give the camera its own clearance behind her on the way in and
    -- ahead of her on the way out. The host crosses the sill later.
    return ease((t-3.45)/1.1)-ease((t-BlastOff.enter)/.99)
          +ease((t-exit)/1.03)-ease((t-exit-3.88)/.92)
end

function BlastOff.button(t)
    local d=t-BlastOff.press
    return ease((d+.09)/.09)-ease((d-.16)/.19)
end

-- Integrate a soft motor start, flywheel coast and quadratic drag.
-- Measure in printed sectors. The small damped catch never changes pocket.
local ramp,coast,brake=.72,1.42,5.60
local area=ramp*.5+coast+brake/3
local function motion(p,t)
    local target=sectors*5+(1-p.stop)%sectors
    local u=t-BlastOff.press
    local travel,pace
    if u<ramp then
        local f=u/ramp
        travel,pace=ramp*f^3*(1-.5*f),f*f*(3-2*f)
    elseif u<ramp+coast then
        travel,pace=u-.5*ramp,1
    elseif u<ramp+coast+brake then
        local v=1-(u-ramp-coast)/brake
        travel,pace=area-(brake/3)*v^3,v*v
    else
        travel,pace=area,0
    end
    local pos=target*travel/area
    p.speed,p.crossed=pace,math.floor(pos+.5)
    local settle=math.max(0,math.min(1,(u-ramp-coast-brake)/.46))
    p.angle=pos*pitch+1.2*math.sin(settle*math.pi*2)*(1-settle)^2
end

local function snap(t,mark)
    if t<mark and mark-t<1e-9 then return mark end
    return t
end

function BlastOff.update(p,dt)
    if dt<=0 or p.elapsed>=BlastOff.duration then return false end
    local t=p.elapsed+dt
    t=snap(snap(snap(t,BlastOff.open),BlastOff.lock),BlastOff.press)
    t=math.min(BlastOff.duration,snap(snap(t,BlastOff.reveal),BlastOff.duration))
    p.elapsed=t
    if not p.pick and t>=BlastOff.lock then
        p.pick,p.pickedAt,p.auto=p.fallback,BlastOff.lock,true
    end
    if t>=BlastOff.press and not p.landed then motion(p,t) end
    if not p.landed and t>=BlastOff.reveal then
        p.sector=sector(p)
        p.prize,p.landed=awards[p.sector],true
        return true
    end
    return false
end

return BlastOff
