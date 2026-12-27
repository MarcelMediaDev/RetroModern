-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/PinkSlipTest.lua
--  Description: Check all Pink Slip feeds, peg contacts, tray awards and the show clock through cuts and reloads.
-- =====================================================================================================================

package.path = "Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;" .. package.path
local PinkSlip = require("PinkSlip")
assert(PinkSlip.cut==.9 and PinkSlip.enter==4 and PinkSlip.release==13 and PinkSlip.leave==22)
assert(PinkSlip.returnToWheel==24 and PinkSlip.duration==27 and PinkSlip.radius==.024)

local function close(a,b)
    assert(math.abs(a-b)<1e-8,("%g differs from %g"):format(a,b))
end

local function board(values)
    local total,counts = 0,{[2]=1,[3]=1,[4]=1,[5]=2,[6]=1,[8]=1,[10]=1,[12]=1,[15]=1,
                            [20]=1,[30]=1,[40]=2,[100]=1}
    assert(#values==15 and PinkSlip.maximum==100)
    for _,value in ipairs(values) do
        assert(math.type(value)=="integer" and value<=PinkSlip.maximum)
        counts[value] = counts[value]-1
        total = total+value
    end
    for _,count in pairs(counts) do assert(count==0) end
    assert(total==300)
end

local idle = {}
for i=1,15 do idle[i] = PinkSlip.display(i) end
board(idle)

-- studio_screens.py moved the pins for the two LED strips. At 39 mm
-- combined radius only the nearest 84 mm row can intersect the ball.
local function clearance(p)
    local row = math.floor((p.y-.493)/.084+.5)
    if row>=0 and row<19 then
        local offset = row%2==1 and 0 or .055
        local dx = (p.x-offset+.055)%.11-.055
        local dy = p.y-(.493+row*.084)
        assert(dx*dx+dy*dy>=.039^2-1e-11)
    end
    assert(p.depth>=.1775+.024)
    if p.y>=2.1205 then
        assert(p.depth>=(p.chute==7 and .302 or .243)+.024)
    elseif p.y<.346+.024 then
        assert(math.abs(p.x-(p.tray-8)*.11)<=.049-.024+1e-9)
    end
end

local function count(t)
    local n = 0
    for _ in pairs(t) do n=n+1 end
    return n
end

math.randomseed(365)
local pegs, trays, feeds = {},{},{}
for trial=1,52 do
    for chute=1,13 do
        local p = PinkSlip.start(chute)
        assert(p.kind=="pink" and p.chute==chute and p.hitCount==0 and not p.hitAt)
        assert(not PinkSlip.prize(p) and p.landedAt>16 and p.landedAt<18)
        board(p.values)
        feeds[PinkSlip.start().chute] = true
        local x,y,z = PinkSlip.feed(chute)
        local yaw = math.rad(-37.7)
        close(x,1.22+(chute-7)*.13*math.cos(yaw)+.343*math.sin(yaw))
        close(y,2.49)
        close(z,-4.54-(chute-7)*.13*math.sin(yaw)+.343*math.cos(yaw))
        assert(not PinkSlip.update(p,9.9))
        local rx,ry,rz = PinkSlip.pose(p)
        close(rx,x)
        close(ry,y)
        close(rz,z)
        for i=1,19 do
            local impact = p.path[i]
            while p.elapsed+1/240<impact.time do
                assert(not PinkSlip.update(p,1/240))
                clearance(p)
            end
            assert(not PinkSlip.update(p,impact.time-p.elapsed))
            assert(p.hitCount==i and p.hitAt==impact.time)
            close(p.hitY,2.005-(i-1)*.084)
            local n = i%2==1 and 14 or 15
            local col = math.floor(p.hitX/.11+(n+1)/2+.5)
            assert(col>=1 and col<=n)
            close(p.hitX,(col-(n+1)/2)*.11)
            close((p.x-p.hitX)^2+(p.y-p.hitY)^2,.039^2)
            close(p.depth,.240)
            pegs[i*16+col] = true
        end
        while p.elapsed+1/240<p.landedAt do
            assert(not PinkSlip.update(p,1/240))
            clearance(p)
        end
        assert(not PinkSlip.prize(p))
        assert(PinkSlip.update(p,p.landedAt-p.elapsed))
        clearance(p)
        assert(p.landed and PinkSlip.prize(p)==p.values[p.tray])
        trays[p.tray] = true
        for i=1,120 do
            assert(not PinkSlip.update(p,1/240))
            clearance(p)
        end
        close(p.x,(p.tray-8)*.11)
        close(p.y,.169+.024)
        close(p.depth,.380)
    end
end
assert(count(pegs)==275 and count(trays)==15 and count(feeds)==13)

local cuts = PinkSlip.start()
assert(not PinkSlip.update(cuts,.89) and cuts.elapsed<PinkSlip.cut)
assert(not PinkSlip.update(cuts,.02))
close(cuts.elapsed,4.01)
assert(PinkSlip.update(cuts,17.98))
close(cuts.elapsed,21.99)
assert(not PinkSlip.update(cuts,.02))
close(cuts.elapsed,24.01)

-- Equal wall times sample the same trajectory, even when both edits and
-- settlement are crossed in one frame. Requiring a fresh module mid-drop
-- must neither draw a new path nor advance the following round's RNG.
math.randomseed(764)
local reference = PinkSlip.start()
local nextDraw = math.random()
assert(not PinkSlip.update(reference,12))
assert(reference.hitCount>0 and reference.hitCount<19)
for _,rate in ipairs({10,30,60,144,240}) do
    math.randomseed(764)
    local p = PinkSlip.start()
    for i=1,12*rate do
        assert(not PinkSlip.update(p,1/rate))
        if i==11*rate then
            package.loaded.PinkSlip = nil
            PinkSlip = require("PinkSlip")
        end
    end
    assert(p.hitCount==reference.hitCount and p.chute==reference.chute and p.tray==reference.tray)
    close(p.x,reference.x)
    close(p.y,reference.y)
    close(p.landedAt,reference.landedAt)
    local events = 0
    for i=1,math.floor(9.9*rate+.5) do
        if PinkSlip.update(p,1/rate) then events=events+1 end
    end
    assert(events==1 and PinkSlip.prize(p)==reference.values[p.tray] and math.random()==nextDraw)
    close(p.elapsed,PinkSlip.duration)
end

local p = PinkSlip.start()
assert(not PinkSlip.update(p,0) and not PinkSlip.update(p,-1) and p.elapsed==0)
assert(PinkSlip.update(p,100) and p.landed and p.elapsed==27 and p.hitCount==19)
assert(not PinkSlip.update(p,1) and PinkSlip.prize(p)==p.prize)
p.values[p.tray] = 999
assert(not PinkSlip.prize(p))
p.prize = 999
assert(not PinkSlip.prize(p))
assert(not PinkSlip.prize(nil) and not PinkSlip.prize({kind="vault",landed=true}))
print("Pink Slip passed all 13 feeds, 275 pegs, 15 trays, 20x mean, cuts, reload and five show rates")
