-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/JungleTest.lua
--  Description: Verify camp, pit, dodge and payout logic with stub transforms and accelerated match time.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Jungle=require("Jungle")
local q=setmetatable({},{__mul=function(a) return a end})
Quat={fromEuler=function() return q end}
Vec3=function(x,y,z) return {x=x,y=y,z=z} end
rm={scene={findByGuid=function() return {getTransform=function() return {} end} end}}
local s={hp=1000,x=-32,z=-17,time=0,gold=500,xp=0}
function s:project() return .5,.5 end
function s:visible() return true end
function s:onMinionStrike(_,amount) self.hp=self.hp-amount end
function s:onImpact() self.hits=(self.hits or 0)+1 end
function s:onJungleDeath(_,_,xp) self.xp=self.xp+xp end
local function advance(t)
    local dt=t-s.time
    s.time=t
    Jungle.update(s,dt)
end
advance(54)
local u=s.jungle.units
assert(#u==9 and u[1].hp==0)
advance(55)
assert(u[1].hp==610 and u[2].hp==0 and u[4].hp==610)
Jungle.damage(s,u[1],70)
advance(55.3)
assert(u[1].tell and u[1].rig[4].active)
s.x=s.x+2.5
advance(56)
assert(s.hp==1000 and u[1].rig[5].active)
advance(57.3)
advance(58)
assert(s.hp==964 and s.hits==1)
s.x=0
advance(59)
advance(65)
assert(not u[1].alert and u[1].hp==u[1].maxHp)
advance(67)
for i=1,6 do assert(u[i].hp>0) end
Jungle.damage(s,u[1],9999)
Jungle.damage(s,u[1],9999)
assert(s.gold==555 and s.xp==38 and u[1].spawnAt==187)
advance(187)
assert(u[1].hp==u[1].maxHp and u[7].hp==0)
advance(300)
Jungle.damage(s,u[7],9999)
assert(u[7].spawnAt==600 and s.gold==705)
advance(840)
assert(u[7].hp>0 and u[8].hp>0 and u[9].hp==0)
s.focus=u[8]
advance(1185)
assert(not s.focus and not u[8].spawnAt and u[8].hp==0)
advance(1200)
assert(u[9].hp>0)
local tank={bot=true,botIndex=1,x=4,z=-38,hp=100}
local carry={bot=true,botIndex=2,x=5,z=-38,hp=100}
local spectator={bot=true,botIndex=3,x=3,z=-39,hp=100}
s.teams={tank,carry,spectator}
function s:botVisible() return true end
Jungle.damage(s,u[9],100,tank)
Jungle.damage(s,u[9],100,carry)
tank.hp=0
advance(1200.1)
assert(u[9].threat==carry and u[9].alert and u[9].hp==u[9].maxHp-200)
carry.hp=0
advance(1200.2)
assert(not u[9].alert and not u[9].threat)
s.teams=nil
advance(1201)
Jungle.damage(s,u[9],9999)
assert(u[9].spawnAt==1561 and s.gold==945)
advance(1561)
assert(u[9].hp>0 and u[8].hp==0)

-- Fight a live crab using the same champion cooldown and attack code as the arena.
local Combat=require("Combat")
s.x,s.z,s.route,s.next=-32,-16,{},1
function s:path(x,z) return x,z end
Combat.start(s)
s.spawnX,s.spawnZ=-96,0
s.time=55
s.jungle=nil
Jungle.update(s,0)
local crab=s.jungle.units[1]
Combat.command(s,crab.x,crab.z,crab,false)
for _=1,480 do
    Combat.step(s,1/60)
    Jungle.update(s,1/60)
end
assert(crab.hp==0 and s.gold==555 and s.xp==38 and s.hp>0 and s.hp<s.maxHp)
rm.scene.findByGuid=function() end
s.jungle=nil
advance(1561)
assert(#s.jungle.units==0)
print("Wildlife spawns, sidestep, impact, leash, single payouts, respawns and pit handover passed")
