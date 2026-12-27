-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/PinkSlip.lua
--  Description: Commit the Pink Slip drop, sample its peg rebounds and settle the tray on the show clock.
-- =====================================================================================================================

local PinkSlip = {cut=.90, enter=4, release=13, leave=22, returnToWheel=24, duration=27,
                  maximum=100, radius=.024}

-- Shuffle independently of the path. Whichever tray the ball reaches, the
-- expected profit before the reel boost is 300 / 15 = 20 times the stake.
local prizes = {20,8,4,40,6,5,30,100,2,10,5,40,3,12,15}
local allowed = {}
for _,value in ipairs(prizes) do allowed[value] = true end

function PinkSlip.display(i)
    return prizes[i]
end

-- Cabinet metres, +X right, +Y up, +Z towards the camera. The presenter
-- reaches over the trim at the hand mark checked by studio_access.py.
local sin,cos = math.sin(math.rad(-37.7)),math.cos(math.rad(-37.7))
local function world(x,y,z)
    return 1.22+x*cos+z*sin, y, -4.54-x*sin+z*cos
end

local function feed(chute)
    return (chute-7)*.13,2.49,.343
end

function PinkSlip.feed(chute)
    return world(feed(chute))
end

function PinkSlip.pose(p)
    return world(p.x,p.y,p.depth)
end

-- studio_screens.py spaces the 275 pins across alternating rows of 14 and
-- 15. Use integer half-pitches so each impact can turn into either adjacent
-- lane, except at the two outermost pins where the rail turns it back in.
local pitch, rows, contact = .110,19,.015+PinkSlip.radius
local depth = .240
local slope = (.242-.169)/(.351-.162)
local floorY = .242-(depth-.162)*slope+PinkSlip.radius*math.sqrt(1+slope*slope)
local function direction()
    return math.random(2)==1 and -1 or 1
end

local function plan(p)
    local lane = p.x==0 and direction() or 2*math.floor(p.x/pitch)+1
    lane = math.max(-13,math.min(13,lane))
    local last, time = 0,PinkSlip.release
    for i=1,rows do
        local turn = lane==14 and -1 or lane==-14 and 1 or direction()
        local pegX,pegY = lane*pitch/2,.493+(rows-i)*.084
        local offset = turn*math.random(2,6)*.001
        local y = pegY+math.sqrt(contact*contact-offset*offset)
        if i==1 then
            time = time+math.sqrt((p.y-y)/4.905)
        else
            -- A reversing bounce needs extra lift to clear the previous pin.
            -- Both ranges stay below the underside of the row above.
            local ms = turn==last and math.random(164,200) or math.random(204,212)
            time = time+ms*.001
        end
        p.path[i] = {time=time,x=pegX+offset,y=y,pegX=pegX,pegY=pegY}
        lane,last = lane+turn,turn
    end

    -- The bottom pins sit over the dividers. Strike the sloped collector
    -- against the far cheek of the chosen 98 mm slot, then roll down its lip.
    p.tray = 8+lane//2
    p.landedAt = time+.310
    p.path[rows+1] = {time=p.landedAt,x=lane*pitch/2+last*(.049-PinkSlip.radius),y=floorY}
end

function PinkSlip.start(chute)
    chute = chute or math.random(13)
    assert(math.type(chute)=="integer" and chute>=1 and chute<=13,"Invalid Pink Slip chute")
    local p = {kind="pink",chute=chute,values={},elapsed=0,landed=false,hitCount=0,path={}}
    p.x,p.y,p.depth = feed(chute)
    p.path[0] = {time=PinkSlip.release,x=p.x,y=p.y}
    plan(p)
    for i=1,#prizes do p.values[i] = prizes[i] end
    for i=#prizes,2,-1 do
        local j = math.random(i)
        p.values[i],p.values[j] = p.values[j],p.values[i]
    end
    return p
end

local function ease(u)
    u = math.max(0,math.min(1,u))
    return u*u*(3-2*u)
end

local function sample(p)
    local t = p.elapsed
    if t<PinkSlip.release then return end
    while p.hitCount<rows and t>=p.path[p.hitCount+1].time do
        p.hitCount = p.hitCount+1
        local hit = p.path[p.hitCount]
        p.hitAt,p.hitX,p.hitY = hit.time,hit.pegX,hit.pegY
    end
    local a,b = p.path[p.hitCount],p.path[p.hitCount+1]
    if t<p.landedAt then
        -- The unique gravity arc through these two contacts at these times.
        -- Below the feed mouth the ball seats between the glass and pin caps.
        local u = (t-a.time)/(b.time-a.time)
        p.x = a.x+(b.x-a.x)*u
        p.y = a.y+(b.y-a.y)*u+4.905*(t-a.time)*(b.time-t)
        p.depth = p.hitCount==0 and .343+(depth-.343)*ease((2.140-p.y)/.092) or depth
    else
        local age = t-p.landedAt
        local roll = ease(age/.46)
        p.x = b.x+((p.tray-8)*pitch-b.x)*roll
        p.depth = depth+(.380-depth)*roll
        p.y = math.max(.169+PinkSlip.radius,floorY-slope*(p.depth-depth))
        if age<.16 then p.y = p.y+4.905*age*(.16-age) end
    end
end

-- The camera edits skip travel off air. Carry any fractional frame across
-- both cuts and preserve one landing even if the entire drop was skipped.
local function cut(t,at,to)
    if t>=at-1e-9 then return to+math.max(0,t-at) end
    return t
end

function PinkSlip.update(p,dt)
    if not (dt>0) or p.elapsed>=PinkSlip.duration then return false end
    local t = p.elapsed+dt
    if p.elapsed<PinkSlip.cut then t = cut(t,PinkSlip.cut,PinkSlip.enter) end
    if p.elapsed<PinkSlip.leave then t = cut(t,PinkSlip.leave,PinkSlip.returnToWheel) end
    if t<PinkSlip.release and t>=PinkSlip.release-1e-9 then t = PinkSlip.release end
    if t<p.landedAt and t>=p.landedAt-1e-9 then t = p.landedAt end
    p.elapsed = t>=PinkSlip.duration-1e-9 and PinkSlip.duration or t
    sample(p)
    if not p.landed and p.elapsed>=p.landedAt then
        p.landed,p.prize = true,p.values[p.tray]
        return true
    end
    return false
end

function PinkSlip.prize(p)
    if type(p)=="table" and p.kind=="pink" and p.landed and math.type(p.tray)=="integer"
        and p.tray>=1 and p.tray<=#prizes and type(p.values)=="table"
        and allowed[p.prize] and p.values[p.tray]==p.prize then
        return math.tointeger(p.prize)
    end
end

return PinkSlip
