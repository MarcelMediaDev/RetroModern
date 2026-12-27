-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/SpinTest.lua
--  Description: Check Crazy Wheel stops, blade clearance and click timing across frame rates and interrupted playback.
-- =====================================================================================================================

package.path = "Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;" .. package.path
local Spin = require("Spin")
local pitch = math.rad(7.5)
assert(Spin.count == 48 and Spin.pitch == pitch)

-- Rotate the nearest pin into blade space and measure clearance to the flank
-- or nose. The shield centre sits half a pitch from the corresponding pin.
local function clearance(s)
    local a = s.angle%pitch - pitch/2
    local x, y = 1.158*math.sin(a), 1.305 - 1.158*math.cos(a)
    local c, b = math.cos(s.blade), math.sin(s.blade)
    local side = math.atan(0.041, 0.163) + math.asin(0.007/math.sqrt(0.041^2 + 0.163^2))
    local across, down = math.abs(x*c - y*b), x*b + y*c - 0.140
    if across*math.sin(side) > down*math.cos(side) then
        return across*math.cos(side) + down*math.sin(side) - 0.025
    end
    return math.sqrt(across^2 + down^2) - 0.025
end

local function checkStop(s, target)
    assert(not s.running and s.elapsed == s.duration and s.speed == 0 and s.blade == 0)
    assert(s.crossed == s.total and s.sector == target and s.target == target)
    local turns = (s.angle + (target - 1)*pitch)/(2*math.pi)
    assert(math.abs(turns - math.floor(turns + 0.5)) < 1e-9, "off-centre stop")
    local angle = s.angle
    assert(Spin.update(s, 1) == 0 and angle == s.angle and s.blade == 0)
end

local wheel = Spin.new()
checkStop(wheel, 1)
for _, bad in ipairs({0, 49, 2.5, "1"}) do assert(not Spin.start(wheel, bad)) end
assert(Spin.start(wheel, 33) and wheel.duration == 11)
assert(Spin.update(wheel, 0) == 0 and Spin.update(wheel, -1) == 0 and wheel.elapsed == 0)
assert(Spin.update(wheel, 2.5) > 1 and not Spin.start(wheel, 2))
assert(wheel.target == 33 and wheel.elapsed == 2.5)
local remaining = wheel.total - wheel.crossed
assert(Spin.update(wheel, 15) == remaining)
checkStop(wheel, 33)

-- Approach the final release from either side, then sample its short return
-- more finely than a typical display frame. A geometric clamp alone would
-- drop straight to zero on the first sample after release.
local recoil = Spin.new()
assert(Spin.start(recoil, 33))
assert(Spin.update(recoil, wheel.releasedAt - 0.00001) == recoil.total - 1)
assert(Spin.update(recoil, 0.00002) == 1)
assert(math.abs(math.deg(recoil.blade) + 25.318) < 0.01)
for ms = 1, 60 do
    local before = recoil.blade
    assert(Spin.update(recoil, 0.001) == 0 and recoil.blade >= before)
    if ms <= 45 then assert(recoil.blade < 0) end
    if ms >= 47 then assert(recoil.blade == 0) end
end

-- A hot reload may find an old clockwise spin midway through its coast.
-- Preserve its sector and signed base across the first new downstroke.
local previousAngle=(112-112/11*10.4*.1875)*pitch
local old = {running=true, target=33, sector=5, duration=11, elapsed=5.8,
             base=0, total=112, crossed=92, angle=previousAngle, releasedAt=5.782}
assert(Spin.update(old, .000001)==0 and old.speed>0)
assert(old.angle>previousAngle and old.angle-previousAngle<.000002)
assert(Spin.update(old, 11)==20)
checkStop(old,33)
assert(Spin.start(old,19) and old.base==112)
assert(Spin.update(old,Spin.windup)==0 and math.abs(old.angle-112*pitch-Spin.lift)<1e-10)
assert(Spin.update(old,12)==130)
checkStop(old,19)

-- Request every destination from every starting pocket, including a repeat.
for first = 1, 48 do
    for target = 1, 48 do
        assert(Spin.start(wheel, first))
        Spin.update(wheel, 12)
        local previous = wheel.angle
        assert(Spin.start(wheel, target) and wheel.angle == previous)
        assert(Spin.update(wheel, 12) == 96 + (target - first)%48)
        checkStop(wheel, target)
    end
end

-- A single peg travels up a few centimetres before the downstroke. Its release
-- angle and timing stay fixed while its velocity varies with the requested stop.
for target = 1, 48 do
    for _,variation in ipairs({0,.5,1}) do
        local s=Spin.new()
        assert(Spin.start(s,target,variation))
        assert(Spin.update(s,Spin.windup)==0 and s.sector==1 and s.blade==0)
        assert(math.abs(s.angle-.028)<1e-10 and s.speed==0 and clearance(s)>0)
        assert(Spin.update(s,Spin.gripTime-Spin.windup)==3)
        assert(math.abs(s.angle+.465)<1e-10 and s.sector==5 and s.speed<0)
        local speed,angle=s.speed,s.angle
        assert(Spin.update(s,.000001)==0)
        assert(math.abs((s.angle-angle)/.000001-speed)<1e-7, "jump after release")
    end
end

-- A view sampled in one long step must agree with the same instant reached by
-- regular updates. Cover the slowest, fastest and original study destination.
local function compare(s, target, variation)
    local seek = Spin.new()
    assert(Spin.start(seek, target, variation))
    assert(Spin.update(seek, s.elapsed) == s.crossed)
    assert(seek.sector == s.sector and math.abs(seek.angle - s.angle) < 1e-10)
    assert(math.abs(seek.blade - s.blade) < 1e-9 and math.abs(seek.speed - s.speed) < 1e-10)
end

local function run(target, variation, fps)
    local s = Spin.new()
    assert(Spin.start(s, target, variation) and s.duration == 10 + 2*variation)
    local peak, lastClick, frames = 0, 0, 0
    while s.running do
        local angle, speed, time, crossed = s.angle, s.speed, s.elapsed, s.crossed
        frames = frames + 1
        local dt = frames == fps*2 and 0.371 or 1/fps
        local clicks = Spin.update(s, dt)
        assert(clicks >= 0 and s.crossed == crossed + clicks)
        -- The tip clears the pin at 96.5782% of the distance between shields.
        assert(s.crossed == math.max(0,math.floor(-s.angle/pitch + 0.0342180505312)))
        assert(s.sector == 1 + math.floor(-s.angle/pitch + 0.5)%48)
        if s.elapsed<=Spin.windup then
            assert(s.angle>=angle and s.speed>=0 and clicks==0 and s.blade==0)
        elseif time>=Spin.windup then
            assert(s.angle<=angle and s.speed<=0)
            if s.elapsed<Spin.gripTime then assert(s.speed<speed) end
            if time>=Spin.gripTime then assert(s.speed>=speed) end
        end
        assert(s.blade <= 0 and clearance(s) > -1e-8, "peg through blade")
        peak = math.max(peak,-math.deg(s.blade))
        if clicks > 0 then
            if s.crossed == s.total then
                assert(clicks == 1 and s.elapsed - lastClick > 0.6, "indistinct final clicks")
            end
            lastClick = s.elapsed
        end
        if frames == fps*2 then assert(clicks > 1, "lost clicks during hitch") end
        if frames%(fps/6) == 0 then compare(s, target, variation) end
        assert(frames <= s.duration*fps)
    end
    assert(peak > 27.7 and peak < 27.84, "blade lift differs from study")
    checkStop(s, target)
end

for _, fps in ipairs({30, 60, 144}) do
    run(1, 1, fps)
    run(48, 0, fps)
    run(33, 0.5, fps)
end
print("Crazy Wheel spin checks passed")
