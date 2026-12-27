-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/BlastOffTest.lua
--  Description: Verify the physical rocket stops, choice deadline, show clock, door travel and one-time prize.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;"..package.path
local Blast=require("BlastOff")
local Bets=require("Bets")
local values={25,5,40,10,20,5,50,15,10,35,5,100,20,10,50,5,30,15,10,60,15,5,45,20,10,30,5,80,20,10,
              40,5,25,10,60,20,5,30,10,45,15,20,5,50,10,25,5,75,15,20,40,5,15,25,10,100,10,20,5,20}
local function clone(p)
    local copy={}
    for k,v in pairs(p) do copy[k]=v end
    return copy
end

for rocket=1,3 do
    local total=0
    for stop=1,60 do
        local p,b=Blast.start(),Bets.new()
        p.stop=stop
        assert(Bets.add(b,8) and Bets.lock(b))
        assert(not Blast.choose(p,rocket) and not Blast.update(p,Blast.open))
        assert(not Blast.choose(p,0) and not Blast.choose(p,1.3) and not Blast.choose(p,4))
        assert(Blast.choose(p,rocket) and not Blast.choose(p,rocket))
        Blast.update(p,Blast.press-p.elapsed)
        assert(p.angle==0 and Blast.button(p.elapsed)==1)
        assert(not Bets.settle(b,1,25,p) and not Bets.settle(b,1,25))
        assert(not Blast.update(p,Blast.reveal-p.elapsed-.001))
        assert(not Blast.prize(p) and Blast.update(p,.001))
        local index=1+math.floor((18*(rocket-2)-p.angle)/6+.5)%60
        assert(index==p.sector and values[index]==Blast.prize(p))
        total=total+p.prize
        local bad=clone(p)
        bad.prize=bad.prize+1
        assert(not Bets.settle(b,1,25,bad) and not Bets.settle(b,10,25,p))
        assert(Bets.settle(b,1,25,p) and b.receipt.rocket==rocket and not b.receipt.safe)
        assert(b.balance==100000+500*25*p.prize and not Bets.settle(b,1,25,p))
        assert(not Blast.update(p,90) and p.elapsed==Blast.duration)
    end
    assert(total==1500 and total/60==25)
end

for _,hz in ipairs({10,24,30,60,144}) do
    local p=Blast.start()
    local paid=0
    while p.elapsed<Blast.duration do
        local t,angle,crossed=p.elapsed,p.angle,p.crossed
        if Blast.update(p,1/hz) then paid=paid+1 end
        if t>Blast.press and t<Blast.reveal-.5 then assert(p.angle>=angle and p.crossed>=crossed) end
        if p.elapsed>=Blast.lock then assert(p.auto and p.pick==p.fallback) end
        assert(math.abs(p.elapsed-math.min(Blast.duration,t+1/hz))<1e-7)
        if t<Blast.reveal and t>=Blast.press and angle<720 then p=clone(p) end
    end
    assert(paid==1 and p.landed)
end
local p=Blast.start()
assert(Blast.travel==16/3 and Blast.open==6.85+Blast.travel)
assert(not Blast.update(p,Blast.open-.01) and not Blast.choose(p,1))
assert(not p.pick and p.angle==0 and not p.landed)
p=Blast.start()
assert(Blast.update(p,60) and not Blast.update(p,60) and p.pick==p.fallback)
assert(Blast.doors(0)==0 and Blast.doors(5.25)==1 and Blast.doors(9)==0)
assert(Blast.doors(Blast.enter)==1 and Blast.doors(Blast.door)==1)
assert(Blast.doors(Blast.exit)==0 and Blast.doors(29.05+2*Blast.travel)==1 and Blast.doors(Blast.duration)==0)
print("Blast Off passed 180 stops and choices, five show rates, timeout, hitch, reload and boosted ledger")
