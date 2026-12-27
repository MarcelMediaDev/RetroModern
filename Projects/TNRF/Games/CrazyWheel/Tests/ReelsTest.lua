-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/ReelsTest.lua
--  Description: Check all reel positions and wheel matches, including repeated faces and long frames.
-- =====================================================================================================================

package.path = "Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;" .. package.path
local Reels = require("Reels")
local Spin = require("Spin")
local r = Reels.new()
assert(Spin.count == Reels.pockets and Reels.symbols == 8 and Reels.multipliers == 10)
local function near(a,b) return math.abs(a-b)<1e-7 end
assert(near(Reels.cut,3.35) and near(Reels.duration-Reels.cut,1.05))
local function aligned()
    assert(near(r.left.angle,(r.left.target-1)*45))
    assert(near(r.right.angle,(r.right.target-1)*36))
end

assert(not Reels.start(r,0,1) and not Reels.start(r,1,11))
for symbol=1,Reels.symbols do
    for reward=1,Reels.multipliers do
        local a,b = r.left.angle,r.right.angle
        assert(Reels.start(r,symbol,reward))
        assert(not Reels.start(r,1,1))
        assert(not r.feature and not r.value and not r.factor)
        Reels.update(r,.1)
        assert(r.left.angle==a and r.right.angle==b)
        Reels.update(r,.15)
        assert(r.left.angle~=a and r.right.angle==b)
        Reels.update(r,2.33)
        assert(r.left.pace==0 and r.right.pace>0)
        assert(r.left.crossed >= 24 and not r.value)
        Reels.update(r,Reels.cut-r.elapsed)
        assert(r.running and r.right.crossed==r.right.total and r.right.pace==0, "cut before the multiplier caught")
        Reels.update(r,3.70-r.elapsed)
        aligned()
        assert(r.right.crossed>=40 and r.running and r.feature and r.value)
        assert(near(Reels.update(r,1),.30) and not r.running)
        aligned()
        local hits = 0
        for sector=1,Spin.count do
            local factor = Reels.resolve(r,sector)
            if factor > 1 then
                assert(factor==r.value)
                hits=hits+1
            else
                assert(factor==1)
            end
        end
        assert(hits>=1 and hits<Spin.count)
        assert((Reels.resolve(r,1)>1)==(r.feature=="Blast Off"))
        assert((Reels.resolve(r,19)>1)==(r.feature=="Payday"))
        assert((Reels.resolve(r,48)>1)==(r.feature==2))
    end
end
for _,hz in ipairs({10,30,60,144,240}) do
    for i=1,2 do
        assert(Reels.start(r,3,7))
        local frames = 0
        local extra = 0
        while r.running do
            extra=Reels.update(r,1/hz)
            frames=frames+1
            assert(frames<5*hz)
        end
        assert(near(frames/hz-extra,Reels.duration))
        assert(r.feature=="The Vault" and r.value==15)
        aligned()
    end
end
assert(Reels.start(r,1,1))
assert(near(Reels.update(r,7),2.6))
aligned()
print("Reels passed all 80 face pairs, 3840 sector matches and five frame rates")
