-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Reels.lua
--  Description: Advance two independently braked drums, then compare the locked pair with the wheel.
-- =====================================================================================================================


-- Clockwise from twelve. StudioReview checks all three strips against the Blender builders.
local pockets = {
    "Blast Off",1,5,2,10,1,2,1,5,"Pink Slip",1,2,
    1,10,2,1,5,1,"Payday",2,1,5,1,2,
    1,2,5,1,2,1,"The Vault",10,1,2,1,5,
    2,1,10,"Payday",1,2,1,5,1,2,1,2
}
local symbols = {"Payday",10,"The Vault",5,"Pink Slip",2,"Blast Off",1}
local multipliers = {2,3,5,4,8,12,15,20,25,10}

local Reels = {duration=4.4, cut=3.35, symbols=#symbols, multipliers=#multipliers, pockets=#pockets}
-- Give the bonus group one fifth of all stops. Within each group every
-- physical sector has the same chance, including both Payday sectors.
local numbers,bonuses={},{}
local bonusRate=.20
for sector,outcome in ipairs(pockets) do
    local group=type(outcome)=="number" and numbers or bonuses
    group[#group+1]=sector
end

function Reels.chance(bonus,count)
    return count*(bonus and bonusRate/#bonuses or (1-bonusRate)/#numbers)
end

function Reels.draw(saved)
    -- Consume exactly the original two draws so locked books reproduce
    -- their reel pair and all subsequent cabinet draws from the same seed.
    local original,variation=math.random(#pockets),math.random()
    local roll=(original-1+variation)/#pockets
    local group,position
    if roll<bonusRate then
        group,position=bonuses,roll/bonusRate
    else
        group,position=numbers,(roll-bonusRate)/(1-bonusRate)
    end
    local index,offset=math.modf(position*#group)
    local sector=group[math.min(index+1,#group)]
    if saved and saved~=sector then return saved,variation end
    return sector,offset
end

local runUp, brake, catchSpeed = .15, .53, .13
local coastEnd = 1-brake
local area = 1 - .5*runUp - .5*brake*(1-catchSpeed)

local function drum(count, turns, delay, latch)
    return {count=count, turns=turns, delay=delay, latch=latch, target=1, angle=0, crossed=0, pace=0}
end

function Reels.new()
    return {running=false, elapsed=0, left=drum(#symbols,3,.16,2.28), right=drum(#multipliers,4,.28,3.18)}
end

local function launch(d, target)
    d.from = d.target-1
    d.total = d.turns*d.count + (target-d.target)%d.count
    d.target, d.crossed, d.pace = target, 0, 0
end

function Reels.start(pair, symbol, multiplier)
    if pair.running or not symbols[symbol] or not multipliers[multiplier] then return false end
    launch(pair.left,symbol)
    launch(pair.right,multiplier)
    pair.running, pair.elapsed = true, 0
    pair.feature, pair.value, pair.factor = nil, nil, nil
    return true
end

-- Integral of smoothstep for a continuous velocity from rest to cruise and brake.
local function ramp(u)
    return u^3*(1-.5*u), u*u*(3-2*u)
end

local function travel(u)
    if u < runUp then
        local p,v = ramp(u/runUp)
        return runUp*p, v
    elseif u < coastEnd then
        return u-.5*runUp, 1
    end
    local p,v = ramp((u-coastEnd)/brake)
    return u-.5*runUp - (1-catchSpeed)*brake*p, 1-(1-catchSpeed)*v
end

local function sample(d,t)
    if t < d.delay then return end
    local span = d.latch-d.delay
    local steps
    if t < d.latch then
        local position,speed = travel((t-d.delay)/span)
        d.pace = speed
        steps = position*d.total/area
        d.crossed = math.floor(steps)
    else
        -- Feed the incoming speed into a short spring return at the detent.
        local age = t-d.latch
        d.crossed,d.pace = d.total,0
        steps = d.total
        if age < .22 then
            local velocity = catchSpeed*d.total/(area*span)
            steps = steps + velocity*math.sin(31*age)*math.exp(-18*age)/31
        end
    end
    d.angle = (d.from + steps)%d.count * (360/d.count)
end

-- Return any time left for the wheel on the handoff frame.
function Reels.update(pair,dt)
    if not pair.running then return dt end
    local nextTime = pair.elapsed + dt
    pair.elapsed = math.min(nextTime,Reels.duration)
    sample(pair.left,pair.elapsed)
    sample(pair.right,pair.elapsed)
    if pair.elapsed >= pair.right.latch+.22 then
        pair.feature = symbols[pair.left.target]
        pair.value = multipliers[pair.right.target]
    end
    if nextTime+1e-9 < Reels.duration then return 0 end
    pair.elapsed,pair.running = Reels.duration,false
    return math.max(0,nextTime-Reels.duration)
end

-- Match the actual landing. A miss leaves the base result unchanged.
function Reels.resolve(pair,sector)
    assert(not pair.running and pair.value and pockets[sector])
    pair.factor = pockets[sector] == pair.feature and pair.value or 1
    return pair.factor
end

function Reels.outcome(sector)
    return pockets[sector]
end

return Reels
