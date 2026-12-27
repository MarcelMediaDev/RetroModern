-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/GearTest.lua
--  Description: Check team relics, boot upgrades, proc limits and retained cooldowns through real trades.
-- =====================================================================================================================
rm={}
package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Gear=require("Gear")
local Shop=require("Shop")
local Combat=require("Combat")
local Match=require("Match")

local function pilot(...)
    local s={x=0,z=0,team=1,route={},next=1}
    Combat.start(s)
    Shop.start(s)
    s.gold=50000
    for _,id in ipairs({...}) do assert(Shop.buy(s,id),id) end
    s.enemies={}
    function s:onRivalHit(v,amount) v.hp=math.max(0,v.hp-amount) end
    return s
end
local function bot(x,team)
    return {bot=true,team=team,x=x,z=0,hp=300,maxHp=500,range=3}
end
local function use(s,id) return Gear.use(s,id,nil,nil,Combat.itemHit) end

local s=pilot(19)
assert(Gear.walkRate(s,s)==1.05)
assert(Shop.buy(s,20) and #s.shop.slots==1 and not Shop.buy(s,21))
s.hindered,s.slowFactor=5,.5
assert(math.abs(Gear.walkRate(s,s)-.65*1.11)<1e-6)
s=pilot(21)
local foe=bot(2,2)
local hp=s.hp
-- The basic-attack flag is set by landed bot swings and arrows only.
s.structures={}
foe.botIndex=1
local fx=require("Impact")
local old=fx.hit
fx.hit=function() end
Match.attack(s,foe,s,100)
assert(s.hp==hp-94)
Match.resolve(s,foe,s,100)
assert(s.hp==hp-194)
fx.hit=old
s=pilot(22)
for _,a in pairs(s.abilities) do a.cd=5 end
Combat.step(s,1)
assert(math.abs(s.abilities.Q.cd-3.92)<1e-6 and s.abilities.R.cd==4 and s.abilities.F.cd==4)
s=pilot(23)
assert(Gear.walkRate(s,s)==1.07 and s.attackDamage==90 and math.abs(s.attackPeriod-1.02)<1e-6)

s=pilot(28,29,31,32)
s.hp=100
Gear.drain(s,foe,100)
Gear.drain(s,{slot=1},100)
Gear.drain(s,{structure=true},100)
assert(s.hp==114)
for i=1,8 do assert(Gear.attack(s,foe)==(i%4==0 and 42 or 0)) end
assert(foe.hindered==1.2 and foe.slowFactor==.78)
assert(Gear.attack(s,{ward=true})==0 and s.bowStacks==0)
s.time=3
Gear.attack(s,foe)
assert(foe.hindered==1.2)
s.time=5
Gear.attack(s,foe)
assert(foe.hindered==6.2)
s.mana=0
Combat.spellHit(s,foe,10,"hit")
Combat.spellHit(s,foe,10,"hit")
assert(s.mana==30)
s.time=9
Combat.spellHit(s,foe,10,"hit")
assert(s.mana==60)
s=pilot(30)
s.hp=math.ceil(s.maxHp*.3)+5
Combat.hurt(s,20)
assert(s.shield==125 and s.itemReady[30]==75)
Combat.step(s,3.1)
Combat.hurt(s,20)
assert(s.shield==0)

s=pilot(19,33,34,35,36)
local near,far,dead=bot(8,1),bot(8.1,1),bot(1,1)
dead.hp=0
s.bots={near,far,dead,foe}
s.rivals={foe}
assert(Shop.sell(s,1) and s.shop.slots[1]==33)
assert(use(s,33) and near.hp==415 and far.hp==300 and dead.hp==0 and foe.hp==270)
assert(not Shop.undo(s))
assert(Shop.sell(s,1) and not use(s,33))
assert(Shop.buy(s,33) and not use(s,33) and s.itemReady[33]==75)
assert(not use(s,34))
s.abilities.Q.cd,s.abilities.E.cd,s.abilities.R.cd=5,1,12
assert(use(s,34) and s.abilities.Q.cd==2 and s.abilities.E.cd==0 and s.abilities.R.cd==12)
assert(not use(s,34))
s.drill={units={{team=2,x=5,z=0,hp=200,active=true,slot=1},{team=1,x=2,z=0,hp=200,active=true,slot=2}}}
assert(use(s,35) and foe.hp==175 and s.drill.units[1].hp==105 and s.drill.units[2].hp==200)
assert(not use(s,35))
assert(use(s,36) and Gear.walkRate(s,near)==1.18 and Gear.walkRate(s,s)==1.18)
assert(not far.lanternUntil and not foe.lanternUntil and not dead.lanternUntil)
s.time=75
assert(Gear.walkRate(s,s)==1 and use(s,33) and near.hp==500)
s.time=200
s.stunned=201
assert(not use(s,35))
s.hp=0
s.time=202
assert(not use(s,36))
print("Boot upgrades, passives, relic targeting, shop trades and retained cooldowns passed")

-- Sweep all five-item combinations plus upgraded boots in shop order.
-- An upgrade with no remaining stat benefit can be declined by checkout.
local finals={13,14,15,16,17,18,28,29,30,31,32,33,34,35,36}
local checked,complete=0,0
local function sweep(game,first,left)
    if left==0 then
        checked=checked+1
        local m=game.shop
        if #m.slots==6 then complete=complete+1 end
        assert(m.ad<=60 and m.hp<=650 and m.mp<=300 and m.haste<=150)
        assert(game.attackDamage==84+m.ad and math.abs(game.attackPeriod-(1.05-m.haste/1000))<1e-6)
        assert(game.maxHp==840+m.hp and game.maxMana==420+m.mp)
        local sum=game.gold
        for _,id in ipairs(m.slots) do sum=sum+Shop.items[id].price end
        assert(sum==50000)
        return
    end
    for i=first,#finals-left+1 do
        local bought=Shop.buy(game,finals[i])
        sweep(game,i+1,left-1)
        if bought then assert(Shop.undo(game)) end
    end
end
for boot=20,23 do
    s=pilot(boot)
    for id=19,23 do assert(not Shop.buy(s,id)) end
    sweep(s,1,5)
end
assert(checked==12012 and complete>0)
print("Equipment combinations",checked,"full inventories",complete)

s=pilot(19,6,24,24,25,26,27)
assert(#s.shop.slots==6 and Shop.buy(s,24) and not Shop.buy(s,24))
assert(Shop.buy(s,20) and #s.shop.slots==5 and s.shop.counts[1]==3)
assert(Shop.sell(s,1) and s.shop.counts[1]==2)
assert(Shop.undo(s) and s.shop.counts[1]==3)
assert(Shop.consume(s,1) and s.shop.counts[1]==2 and not Shop.undo(s))
assert(not Shop.consume(s,5))
