-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/CombatTest.lua
--  Description: Exercise High Street navigation and combat at a fixed 60 Hz from the repository root.
-- =====================================================================================================================
rm={input={}}
package.path='Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;'..package.path
local A,C=require('Arena'),require('Combat')
for _,sample in ipairs({{0,6},{599,15},{600,16},{1200,31},{1800,46},{2100,50},{3600,50}}) do
    assert(C.deathDelay({bots={},time=sample[1]})==sample[2])
end
assert(C.deathDelay({time=1800})==6)
local function start(x,z)
 local s=setmetatable({x=x or -96,z=z or 0,route={},next=1},{__index=A})
 C.start(s)
 return s
end
local function tick(s,t)
 for i=1,math.floor(60*t+.5) do C.step(s,1/60) end
end
local s=start()
C.command(s,0,0,s.enemies[1],false)
tick(s,14)
assert(s.kills==1 and s.gold==575 and s.xp==50 and s.hp>0 and s.hp<840)
tick(s,12)
assert(s.enemies[1].hp==550)
tick(s,15)
assert(s.deaths==1 and s.hp==840 and s.x==-96)
s=start(-54,0)
local e=s.enemies[2]
C.command(s,0,0,e,false)
tick(s,.21)
assert(s.pose=='attack' and e.hp==550)
s:order(-55,0)
tick(s,.2)
assert(e.hp==550 and s.x==-55)
s=start(-54,0)
C.command(s,0,0,nil,true)
tick(s,.37)
assert(s.enemies[2].hp==466)
s:order(-53,0)
tick(s,.25)
assert(s.x==-53 and s.swing>0)
s=start(-55,0)
s:cast("Q",-51,0)
tick(s,.25)
assert(s.enemies[2].hp==405 and s.enemies[2].x==-53)
tick(s,.25)
s:cast("W")
tick(s,1)
assert(s.shield==104)
s:cast("E",-48,0)
tick(s,.4)
assert(s.x==-48 and s.enemies[2].hp==315)
s:cast("F",-53,0)
tick(s,.51)
s:cast("R")
tick(s,2.7)
assert(s.kills==1)
s:cast("D",-47,4)
tick(s,.4)
assert(s.x==-47 and s.z==4)
s.points=1
s:levelUp('Q')
assert(s.abilities.Q.rank==2 and s.points==0)
print("attacks, cancels, A-move, kiting, QWERDF, shield, KO, respawn, rewards and ranks passed")
-- Every third connected hit is heavy. Killing restores health and a
-- second kill grants a rank point. Never revive from a delayed burn.
s=start(-54,0)
s.hp=600
s.spawnX=-96
s.xp=50
C.command(s,0,0,s.enemies[2],false)
tick(s,2.6)
assert(s.enemies[2].hp==550-3*84-50 and s.stacks==0)
s.enemies[2].hp=1
s.enemies[2].cd=4
tick(s,.7)
local before=s.hp
tick(s,.32)
assert(s.level==7 and s.levelPulse>0 and s.hp>before+89 and s.points==1)
s=start(-54,0)
s.hp=0
s.respawn=4
s.xp=50
s.enemies[2].hp=20
s.enemies[2].burn=1
s.enemies[2].tick=0
tick(s,.1)
assert(s.level==7 and s.hp==0 and s.respawn>3)
-- Casting into the home core must stop at an open cell.
s=start()
s:cast("E",-83,0)
tick(s,.5)
assert(s.x<=-90 and s.x>-96)
print("Scrap Metal, level up, delayed KO, core collision passed")
-- Resolve queued movement after the dash and never interrupt a swing
-- when repeating the same target click.
s=start(-54,0)
s:cast("E",-48,0)
tick(s,.1)
s:order(-49,3)
assert(s.pending and s.pose=="cast")
tick(s,.8)
assert(s.x==-49 and s.z==3 and not s.pending)
s=start(-54,0)
for i=1,5 do
    C.command(s,0,0,s.enemies[2],false)
    tick(s,.1)
end
assert(s.enemies[2].hp==466 and s.stacks==1)
print("Buffered movement and repeat targeting passed")

-- Walk around a live target, but allow the dash to pass through or escape it.
s=start(-55,0)
s:order(-47,0)
for i=1,90 do
    C.step(s,1/60)
    assert((s.x+51)^2+s.z^2>2)
end
assert(s.x==-47 and s.z==0)
s:cast("E",-51,0)
tick(s,.4)
assert(s.x==-51)
s:order(-55,0)
tick(s,.8)
assert(s.x==-55)
print("Sparring target clearance and dash exit passed")

s=start(-55,0)
s:cast("E",-51,0)
s.teams={s}
local nextKey
function s:technique(key) nextKey=key end
s:cast("Q",-50,0)
assert(not s.buffered)
tick(s,.2)
s:cast("Q",-50,0)
assert(s.buffered and not nextKey)
tick(s,.1)
assert(nextKey=="Q" and not s.buffered)
s.pose,s.spell,s.phase,s.castDuration="cast","W",.9,.3
s:cast("Q",-50,0)
assert(s.buffered)
C.stop(s)
assert(not s.buffered)
print("Late input buffer, early rejection and stop cancellation passed")
