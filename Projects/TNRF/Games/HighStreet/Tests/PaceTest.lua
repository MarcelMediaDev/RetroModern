-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/PaceTest.lua
--  Description: Verify role purchases, income, experience and safe shopping in the arena.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Match=require("Match")
local items=require("Shop").items
require("Bots").update=function() end
local function bot(index,reach)
    return {bot=true,x=0,z=0,padX=0,padZ=0,xp=0,botIndex=index,level=1,hp=400,maxHp=800,damage=70,period=1,range=reach,
        items={},gold=500,cs=0,kills=0,assists=0,flash=0}
end
local shop=require("Shop")
local shopper=bot(1,3)
shopper.items,shopper.gold={4},600
assert(shop.botPrice(shopper,10,1)==600)
shopper.gold=599
assert(not shop.botPrice(shopper,10,1))
shopper.gold,shopper.x=600,5
assert(not shop.botPrice(shopper,10,1))
shopper.hp=0
assert(shop.botPrice(shopper,10,1)==600)
local a,b,c,d=bot(1,3),bot(6,3),bot(3,8),bot(9,8)
local s={time=0,passive=0,gold=500,structures={},bots={a,b,c,d}}
local function tick(t)
    s.time=t
    Match.update(s,.1)
end
tick(0)
assert(a.items[1]==2 and b.items[1]==4 and c.items[1]==1 and d.items[1]==6)
assert(a.maxHp==880 and a.hp==440 and a.gold==150)
a.gold=2050
a.x=5
tick(40)
assert(a.items[1]==2)
a.x=0
tick(41)
assert(a.items[1]==8 and a.gold==1450)
tick(42)
assert(a.items[1]==14 and a.gold==0 and a.maxHp==1195 and a.hp==597.5)
b.cs,b.assists=10,1
tick(45)
assert(b.level==1 and d.level==1 and s.gold==500)
tick(90)
assert(b.level==1 and d.level==1 and s.gold==551)
for _,u in ipairs(s.bots) do u.gold,u.damage=20000-items[u.items[1]].price,u.damage+3 end
for i=91,120 do tick(i) end
for _,u in ipairs(s.bots) do
    local cost=0
    for _,id in ipairs(u.items) do cost=cost+items[id].price end
    assert(20000+s.passive-51==cost+u.gold)
    local levels=u.level-1
    assert(u.maxHp==800+25*levels+650 and u.damage==70+2*levels+levels//2+3+60 and math.abs(u.period-.85)<.0001)
end
tick(1710)
for i=1,18 do tick(1710+i) end
assert(a.level==1 and b.level==1 and a.buildComplete and b.buildComplete)
local Combat=require("Combat")
-- Spend the bot build through the player unlock gates at every level.
local manual={teams={},level=1,points=0,abilities={}}
for k in pairs(Combat.costs) do manual.abilities[k]={rank=k=="Q" and 1 or 0} end
for level=2,18 do
    manual.level,manual.points=level,1
    local key=("QWEQQRQWQWRWWEEREE"):sub(level,level)
    Combat.levelUp(manual,key)
    assert(manual.points==0 and manual.abilities[key].duration==Combat.botCooldown(manual,key))
end
local T=require("Techniques")
for team=1,2 do
    local camp={neutral=true,team=2,hp=300,x=2,z=0}
    local caster={heroId="binlid",team=team,hp=400,x=0,z=0}
    local world={time=100}
    function world:botMagic(source,v,n) v.hp=v.hp-n end
    T.hit(world,caster,camp,100,"spell","Q")
    assert(camp.hp==200 and caster.signature.meter==1)
    T.hit(world,caster,caster,100,"spell","Q")
    assert(caster.hp==400)
end
local player={team=1,x=0,z=0,hp=800,maxHp=800,level=1,attackDamage=70,points=0,xp=0,gold=500,cs=0}
local ally,enemy=bot(2,3),bot(6,3)
ally.team,enemy.team=1,2
player.teams={player,ally,enemy}
local wave={team=2,role="Melee",x=0,z=0}
local coins,xp=Combat.harvest(player,wave,true)
assert(coins==21 and xp==4 and ally.xp==4 and enemy.xp==0)
Combat.harvest(player,wave,false)
assert(player.xp==9 and ally.xp==9 and ally.gold==500)
wave.team=1
Combat.harvest(player,wave,false)
Combat.lastHit(enemy,wave)
assert(enemy.xp==9 and enemy.gold==player.gold and enemy.cs==player.cs)
for _,actor in ipairs(player.teams) do
    Combat.gain(actor,540)
    assert(actor.level==5)
    Combat.gain(actor,1)
    assert(actor.level==6 and actor.xp==0 and actor.maxHp==925)
    assert((actor.damage or actor.attackDamage)==82)
end
wave.team,ally.hp=2,0
Combat.harvest(player,wave,false)
ally.hp,ally.x=800,18.01
Combat.harvest(player,wave,false)
assert(player.xp==18 and ally.xp==0)
Combat.gain(player,9999)
assert(player.level==18 and player.xp==0)
print("Bot item credit, class builds, fountain purchases and shared XP passed")

require("Impact").hit=function() end
require("Hud").damage=function() end
local tower={structure=true,radius=2.35,team=1,hp=10000,role="Tower",x=0,z=0,lane=2}
local worker={team=1,hp=100,lane=2,x=4,z=0}
s.drill={units={worker}}
for _,check in ipairs({{0,90},{270,145},{540,200},{1320,200}}) do
    s.time=check[1]
    local before=tower.hp
    Match.structureHit(s,tower,200)
    assert(before-tower.hp==check[2])
    worker.team,tower.breach=2,nil
    Match.resolve(s,{team=2},tower,200)
    assert(before-tower.hp==check[2]*2)
    worker.team,tower.breach=1,nil
end
tower.armour=30
local before=tower.hp
Match.structureHit(s,tower,200)
assert(before-tower.hp==140)
worker.hp=0
s.time=1322
Match.structureHit(s,tower,200)
assert(before-tower.hp==280)
s.time=1323
Match.structureHit(s,tower,200)
assert(before-tower.hp==314)
tower.armour=0
s.dredge=1350
worker.hp=100
before=tower.hp
Match.structureHit(s,tower,200)
assert(before-tower.hp==270)
worker.team,tower.breach=2,nil
Match.resolve(s,{team=2},tower,200)
assert(before-tower.hp==470)
s.enemyDredge=1350
Match.resolve(s,{team=2},tower,200)
assert(before-tower.hp==740)
worker.siege,worker.push,worker.cd,worker.stats,worker.damage=tower,1,0,{period=1},100
s.structures={tower}
assert(Match.siege(s,worker,.1))
assert(worker.attack==0 and worker.strike==tower and before-tower.hp==740)
Match.siegeHit(s,worker,tower)
worker.attack,worker.strike=nil,nil
assert(before-tower.hp==925)
s.time=1350
assert(Match.siege(s,worker,1))
Match.siegeHit(s,worker,tower)
assert(before-tower.hp==1025)
print("Opening protection, armour, wave cover, Dredge symmetry and expiry passed")

local core={role="Core",structure=true,hp=6500,x=0,z=0}
worker.team=1
for _,check in ipairs({{1200,50},{1260,50},{1440,115},{1680,200}}) do
    s.time,s.dredge=check[1],nil
    local hp=core.hp
    Match.structureHit(s,core,200)
    assert(hp-core.hp==check[2])
end
print("Exposed core takes damage throughout and weakens over the late game")
