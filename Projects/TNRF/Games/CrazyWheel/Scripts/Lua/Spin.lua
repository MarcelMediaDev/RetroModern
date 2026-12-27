-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Spin.lua
--  Description: Turn the Crazy Wheel to a supplied sector and sample the sprung blade as each peg slips past.
-- =====================================================================================================================

local count = 48
local pitch = 2*math.pi/count
-- Seconds from the grip and signed angles in radians relative to the starting peg.
local Spin = {count=count, pitch=pitch, windup=.28, lift=.028, gripTime=.68, gripAngle=-.465}
local lift = Spin.lift/pitch
local stroke = Spin.gripTime - Spin.windup
local drop = -Spin.gripAngle/pitch

-- Art/wheel.py and Art/clicker.py, viewed from the front. All lengths are in metres.
local peg = 1.158
local pivot = 2.690 - 1.385
local tip = 0.140
local radius = 0.011 + 0.014
local shoulderSpan = tip + 0.023
local side = math.atan(0.041, shoulderSpan) + math.asin((0.018 - 0.011)/math.sqrt(0.041^2 + shoulderSpan^2))
local sideSin = math.sin(side)

-- At release the peg centre, rounded nose and pivot lie on a line. Each pin is
-- half a pitch from its shield. Only one pin can be within reach at a time.
local tangent = math.acos((pivot^2 + peg^2 - (tip + radius)^2)/(2*pivot*peg))
local release = math.atan(peg*math.sin(tangent), pivot - peg*math.cos(tangent))
local lead = 0.5 - tangent/pitch

local function contact(travel)
    local a = (travel%1 - 0.5)*pitch
    if math.abs(a) >= tangent then return 0 end
    local x, down = peg*math.sin(a), pivot - peg*math.cos(a)
    local distance = math.sqrt(x*x + down*down)
    local delta = math.asin((tip*sideSin + radius)/distance) - side
    if distance*math.cos(delta) > tip + radius*sideSin then
        delta = math.acos(math.min(1, (distance^2 + tip^2 - radius^2)/(2*distance*tip)))
    end
    return math.max(0, math.atan(x, down) + delta)
end

-- Closed-form return of the study's spring, stopped at the upright position.
local decay = 133/2
local frequency = math.sqrt(7300 - decay^2)
local rest = (math.pi/2 + math.atan(decay/frequency))/frequency

local function recoil(age)
    if age >= rest then return 0 end
    local phase = age*frequency
    return release*math.exp(-age*decay)*(math.cos(phase) + decay/frequency*math.sin(phase))
end

-- Distance in pitches and speed in radians/sec along the main spin. Finish any
-- clockwise round already running at hot reload on its original trajectory.
local function motion(s, t)
    if not s.direction then
        local pulling = t < .6
        local span = pulling and .6 or s.duration - .6
        local u = (pulling and t or s.duration - t)/span
        local mean = s.total/s.duration
        local distance = mean*span*u*u*u*(2 - u)
        return pulling and distance or s.total - distance, 2*pitch*mean*u*u*(3 - 2*u)
    end
    -- Ease the peg up about 3 cm, well short of the next pin touching the blade.
    if t < Spin.windup then
        local u = t/Spin.windup
        return -lift*u^3*(10 + u*(6*u - 15)), -30*Spin.lift/Spin.windup*u*u*(1-u)^2
    end
    -- The presenter always releases at the same place. Match the slope to the
    -- coast for this particular throw. Integrating u^n (1+n(1-u)) over the
    -- stroke gives 2/(n+2), so both ends meet with zero acceleration.
    local span = s.duration - Spin.gripTime
    local mean = (s.total - drop)/span
    if t < Spin.gripTime then
        local u = (t - Spin.windup)/stroke
        local n = 4*mean*stroke/(drop + lift) - 2
        local rise = u^n
        return (drop + lift)*u*rise*(1 + .5*n*(1-u)) - lift, 2*pitch*mean*rise*(1 + n*(1-u))
    end
    local u = (s.duration - t)/span
    return s.total - mean*span*u^3*(2-u), 2*pitch*mean*u*u*(3 - 2*u)
end

-- Find the last release on the same continuous curve, even after a long frame.
-- Each new pin pushes the blade back up before it slips free, superseding
-- the previous recoil. No per-peg queue is needed.
local function releaseTime(s, travel)
    local lo, hi = s.direction and Spin.windup or 0, s.duration
    for _ = 1, 32 do
        local mid = (lo + hi)/2
        if motion(s, mid) < travel then lo = mid else hi = mid end
    end
    return lo
end

function Spin.new()
    return {angle=0, speed=0, blade=0, sector=1, target=1, running=false,
            elapsed=0, duration=0, base=0, total=0, crossed=0, releasedAt=-1}
end

-- Sectors are numbered clockwise from twelve. Pulling down on the left brings
-- the next sector to the pointer. The signed base stays in whole pitches.
function Spin.start(s, target, variation)
    if variation == nil then variation = 0.5 end
    if s.running or type(target) ~= "number" or target%1 ~= 0 or target < 1 or target > count
        or type(variation) ~= "number" or not (variation >= 0 and variation <= 1) then
        return false
    end
    s.base = s.base + (s.direction or 1)*s.total
    s.direction = -1
    s.total = 2*count + (target - s.sector)%count
    s.target, s.running = target, true
    s.duration, s.elapsed = 10 + 2*variation, 0
    s.crossed, s.releasedAt = 0, -1
    return true
end

-- Clockwise is positive on the wheel and rightward is positive on the blade.
-- Reflect the pin contact and spring together for a counterclockwise pull.
function Spin.update(s, dt)
    if not s.running or not (dt > 0) then return 0 end
    s.elapsed = s.elapsed + dt
    if s.duration - s.elapsed < 1e-9 then
        s.elapsed, s.running = s.duration, false
    end

    local travel, speed = motion(s, s.elapsed)
    local direction = s.direction or 1
    s.angle, s.speed = (s.base + direction*travel)*pitch, direction*speed
    s.sector = 1 + (-s.base - direction*math.floor(travel + 0.5))%count
    local crossed = math.max(0, math.floor(travel + lead))
    local clicks = crossed - s.crossed
    if clicks > 0 then
        s.crossed = crossed
        s.releasedAt = releaseTime(s, crossed - lead)
    end
    s.blade = travel < 0 and 0 or direction*math.max(contact(travel), recoil(s.elapsed - s.releasedAt))
    return clicks
end

return Spin
