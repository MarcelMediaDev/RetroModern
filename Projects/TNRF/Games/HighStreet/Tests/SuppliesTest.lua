-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/SuppliesTest.lua
--  Description: Check inventory hotkeys, timed restoration, prepaid wards and trinket independence.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
rm={}
local Supplies=require("Supplies")
local Shop=require("Shop")
local Gear=require("Gear")
local function arena(...)
    local s={time=0,x=0,z=0,spawnX=0,spawnZ=0,team=1,gold=5000,hp=300,maxHp=800,
        mana=100,maxMana=420,attackDamage=84,attackPeriod=1.05}
    s.teams={s}
    function s:landing(x,z,r) return math.min(x,r),z end
    Shop.start(s)
    for _,id in ipairs({...}) do assert(Shop.buy(s,id)) end
    return s
end
local function tap(s,key,x,z)
    return Supplies.input(s,function(k) return k=="Num"..key end,x,z)
end
local s=arena(24,24,25)
assert(s.shop.counts[1]==2)
s.hp=s.maxHp
assert(not tap(s,1) and s.shop.counts[1]==2)
s.hp,s.recall=300,8
assert(tap(s,1) and not s.recall and s.shop.counts[1]==1)
assert(not tap(s,2) and not Shop.undo(s))
for _,t in ipairs({.2,.4,2,7,11,13}) do
    s.time=t
    Supplies.update(s)
    assert(math.abs(s.hp-(300+math.min(t,12)*10))<.001)
end
assert(not tap(s,2))
s.time=15
assert(tap(s,2) and #s.shop.slots==1)
s.time=28
Supplies.update(s)
assert(s.mana==190 and not s.potion)
s.time=30
assert(tap(s,1) and #s.shop.slots==0)
s.hp,s.time=0,31
Supplies.update(s)
assert(not s.potion and s.hp==0)

s=arena(26,27)
s.gold=0
assert(tap(s,4,2,0) and tap(s,4,4,0) and s.wardCharges==0)
assert(not tap(s,1) and not tap(s,1,2,0) and #s.shop.slots==2)
assert(tap(s,1,16,0) and #s.wards==2 and s.wards[2].x==8)
assert(s.wardCharges==0 and s.shop.slots[1]==27 and not tap(s,1,0,4))
s.time=1
assert(tap(s,1,0,4) and s.wards[3].control and s.gold==0 and #s.shop.slots==0)
assert(not tap(s,5,0,5) and not tap(s,6))
assert(tap(s,8) and s.sweepUntil==9)

s=arena(1,2,3,4,5,24)
s.shop.open=true
assert(not tap(s,7))
s.shop.open=false
s.stunned=1
assert(not tap(s,7))
s.time=1
assert(not tap(s,5) and not tap(s,6) and tap(s,7) and #s.shop.slots==5)
local use=Gear.use
Gear.use=function(game,id,x,z,hit)
    assert(game==s and id==33 and x==2 and z==3 and type(hit)=="function")
    return true
end
s.shop.slots[4]=33
assert(tap(s,5,2,3) and s.shop.slots[4]==33)
Gear.use=use
print("Inventory slots, consumable stacks, potion timing, wards, trinkets and active routing passed")
