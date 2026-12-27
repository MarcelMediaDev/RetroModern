-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ReelRig.lua
--  Description: Synchronise the physical reels, two lamp banks and their mechanical audio with the round clock.
-- =====================================================================================================================


local Rig = {}
local parts = {
    {drum="86009e6a02bf581db9efbbf1592d0a7a", motor="b8893669ee9d55ad8038cb212a5a779b",
     tick="e2685c3eabbd53d89c94115709dbda74", stop="634448cdf4895e09af5e8823ef88a470",
     "5d063f67cbff54ccb0ac9584605694df","8b5e1a23ac6b5ca986e150f643f3f1cf","9af155778ba55bd4b3aeb11399038657"},
    {drum="ae02d8202ed753bebfd4e39d07b1eacc", motor="31a378b653815e538172d3f5e3e3ad17",
     tick="e03d5fd18f1056869df42893110c2814", stop="2679da291ee459d78d03532271ead1dc",
     "292bba85652f5819906752b8342b9ec7","eb4dc7ded90457e18a04716c3e189da5","be593a1c2d8d5e08ae3394490047b8fc"}
}

function Rig.bind()
    local banks = {}
    for i,ids in ipairs(parts) do
        local bank = {}
        for key,guid in pairs(ids) do
            bank[key] = assert(rm.scene.findByGuid(guid),"Missing reel part "..guid)
        end
        bank.transform = bank.drum:getTransform()
        banks[i] = bank
    end
    return banks
end

local function lamps(bank, shadow)
    if bank.shadow == shadow then return end
    bank.shadow = shadow
    for i=1,3 do bank[i].active = i ~= shadow end
end

local function drive(bank,d,previous,oldCount,t,level)
    if t < d.delay or previous >= d.latch+.22 then return end
    bank.transform.rotation = Quat.fromEuler(d.angle,0,0)
    if t < d.latch then
        lamps(bank,1+math.floor((t-d.delay)*7)%3)
        bank.motor:setProperty("AudioSource","volume",level*d.pace^.65)
        bank.motor:setProperty("AudioSource","pitch",.55+.58*d.pace)
        if previous < d.delay then rm.audio.play(bank.motor) end
        if d.crossed > oldCount then
            bank.tick:setProperty("AudioSource","volume",.44-.14*d.pace)
            bank.tick:setProperty("AudioSource","pitch",.94+.12*d.pace)
            rm.audio.play(bank.tick)
        end
    elseif previous < d.latch then
        lamps(bank,0)
        rm.audio.stop(bank.motor)
        rm.audio.play(bank.stop)
    end
end

function Rig.advance(banks,pair,previous,leftCount,rightCount)
    drive(banks[1],pair.left,previous,leftCount,pair.elapsed,.43)
    drive(banks[2],pair.right,previous,rightCount,pair.elapsed,pair.elapsed>=pair.left.latch and .52 or .43)
end

function Rig.match(banks,rest)
    -- A mirrored travelling band on the two locked wings for a winning pair.
    local chase = math.floor((rest-1.35)*7)
    if chase < 0 then return end
    lamps(banks[1],chase<8 and 1+chase%3 or 0)
    lamps(banks[2],chase<8 and 3-chase%3 or 0)
end

function Rig.reset(banks)
    for _,bank in ipairs(banks) do lamps(bank,0) end
end

function Rig.stop(banks)
    for _,bank in ipairs(banks) do
        rm.audio.stop(bank.motor)
        rm.audio.stop(bank.tick)
        rm.audio.stop(bank.stop)
    end
    Rig.reset(banks)
end

return Rig
