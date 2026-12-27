-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Payday.lua
--  Description: Commit a two-sided prize, time its reveal and animate the minted coin in the booth.
-- =====================================================================================================================

local Payday = {cut=.90, redLock=4.20, blueLock=4.95, press=6.65, flight=.80, reveal=1.25}

-- Each row is equally likely. Assign its prizes to the two colours independently
-- of the toss. The 24 faces sum to 288 so the mean base profit stays at 12x.
local trays = {
    {2,50}, {3,30}, {5,25}, {8,20}, {2,15}, {5,12},
    {2,5}, {3,5}, {2,40}, {3,20}, {5,8}, {8,10}
}
local prizes = {}
for _, row in ipairs(trays) do
    prizes[row[1]], prizes[row[2]] = true, true
end

function Payday.new(index, reverse, side)
    if not index then
        index = math.random(#trays)
        reverse = math.random(2) == 2
        side = math.random(2)
    end
    local row = trays[index]
    return {elapsed=0, red=row[reverse and 2 or 1], blue=row[reverse and 1 or 2], side=side, landed=false}
end

function Payday.prize(p)
    if not p or not p.landed then return end
    local amount
    if p.side==1 then amount=p.red elseif p.side==2 then amount=p.blue end
    if prizes[amount] then return math.tointeger(amount) end
end

-- Her thumb reaches the switch on the programme clock. The throw and
-- the contact accents use the same timestamp even across a dropped frame.
function Payday.advance(p, dt, cue)
    local before = p.elapsed
    local now = before + dt
    p.elapsed = now
    if before < Payday.cut and now >= Payday.cut then cue("Shuffle") end
    if before < Payday.redLock and now >= Payday.redLock then cue("Red") end
    if before < Payday.blueLock and now >= Payday.blueLock then cue("Blue") end
    if before < Payday.press and now >= Payday.press then
        p.launch = Payday.press
        p.landedAt = p.launch + Payday.reveal
        cue("Launch")
    end
    if not p.launch then return false end
    local contact = p.launch + Payday.flight
    if before < contact and now >= contact then cue("Land") end
    if not p.landed and now >= p.landedAt then
        p.landed = true
        cue("Shine")
        return true
    end
    return false
end

-- The coin lies in the recessed tray of studio_booth.py. Its +Y face is the
-- sun. The crescent faces up after the extra half-turn about the local X axis.
local yaw = math.rad(16.3)
local sin, cos, pi = math.sin, math.cos, math.pi
function Payday.pose(p)
    local t = p.launch and p.elapsed - p.launch or 0
    local turns = p.side==1 and 3 or 3.5
    local angle, lift, drift = 0, 0, 0
    if t > 0 and t < Payday.flight then
        local u = t / Payday.flight
        angle = turns*360*u
        lift = 4.905*t*(Payday.flight-t)
        drift = .083*sin(pi*u)
    elseif t >= Payday.flight then
        local tail = t-Payday.flight
        angle = turns*360
        if tail < .45 then
            local b = tail < .26 and tail or tail-.26
            lift = 4.905*b*((tail < .26 and .26 or .19)-b)
            local rock = 18*sin(10*pi*tail)*math.exp(-7*tail)*(1-tail/.45)
            angle = angle+rock
            lift = lift+.137*math.abs(sin(math.rad(rock)))
        end
    end
    local up = math.min(1,math.max(0,(p.elapsed-Payday.cut)/.58))
    local deck = .847 + .103*up*up*(3-2*up)
    return -3.86+.101*sin(yaw)+drift*cos(yaw), deck+.0105+lift, .72+.101*cos(yaw)-drift*sin(yaw), angle, deck
end

return Payday
