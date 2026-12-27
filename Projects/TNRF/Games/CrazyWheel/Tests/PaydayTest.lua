-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/PaydayTest.lua
--  Description: Check both dies, the full award schedule, presenter timing and one-time credits.
-- =====================================================================================================================

package.path = "Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;" .. package.path
local Payday = require("Payday")
local Bets = require("Bets")
assert(Payday.cut==.90 and Payday.redLock==4.20 and Payday.blueLock==4.95 and Payday.press==6.65)
local sum = 0
for pair=1,12 do
    for side=1,2 do
        for _,reverse in ipairs({true,false}) do
            local p = Payday.new(pair,reverse,side)
            assert(p.red~=p.blue and not Payday.prize(p))
            local b = Bets.new()
            assert(Bets.add(b,5) and Bets.lock(b))
            assert(not Bets.settle(b,19,25,p))
            local cues = {}
            local function cue(key) cues[#cues+1]=key end
            assert(not Payday.advance(p,Payday.press-.01,cue) and not p.launch)
            assert(not Payday.advance(p,Payday.press-p.elapsed,cue) and p.launch==Payday.press)
            local start = p.launch
            local x,y,z,pitch = Payday.pose(p)
            assert(math.abs(y-.9605)<1e-7 and pitch==0)
            for tick=1,125 do
                local t = tick/100
                local landed = Payday.advance(p,.01,cue)
                local _,height,_,angle = Payday.pose(p)
                local rad = math.rad(angle)
                local bottom = height - .137*math.abs(math.sin(rad)) - .0105*math.abs(math.cos(rad))
                assert(bottom>.9499999 and p.launch==start, "Coin fell into the tray or was relaunched")
                if tick==40 then assert(math.abs(height-1.7453)<1e-6) end
                if tick<125 then assert(not landed and not Payday.prize(p)) end
            end
            Payday.advance(p,.01,cue)
            local xf,yf,zf,final = Payday.pose(p)
            assert(xf==x and yf==y and zf==z and final%360==(side-1)*180)
            assert(table.concat(cues,",")=="Shuffle,Red,Blue,Launch,Land,Shine")
            local award = assert(Payday.prize(p))
            sum = sum + award
            assert(award==(side==1 and p.red or p.blue))
            assert(Bets.settle(b,19,25,p) and not Bets.settle(b,19,25,p))
            assert(b.receipt.returned==500*(1+25*award) and b.receipt.base==award)
            assert(b.balance==100000+500*25*award and #b.history==1)
        end
    end
end
assert(sum==48*12)
for _,fps in ipairs({10,30,60,144,240}) do
    local p=Payday.new(4,false,2)
    local function silent() end
    for _=1,11*fps do Payday.advance(p,1/fps,silent) end
    assert(p.launch==6.65 and p.landedAt==7.90 and Payday.prize(p)==20)
end
-- A single long update spanning the complete sequence may pay only once.
local p=Payday.new(1,false,1)
local cues=0
local function cue() cues=cues+1 end
assert(Payday.advance(p,15,cue))
assert(not Payday.advance(p,15,cue) and cues==6)
print("Payday passed 48 colour and prize combinations, face orientation, clearance and five show rates")
