-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/HarvestTest.lua
--  Description: Exercise farming, missed attacks, ability rewards and frame-rate independent recovery.
-- =====================================================================================================================

rm={input={}}
package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Arena,Combat,Waves=require("Arena"),require("Combat"),require("Waves")
local function setup(hp)
    local s=setmetatable({x=0,z=0,route={},next=1},{__index=Arena})
    Combat.start(s)
    s.drill=Waves.new()
    Waves.update(s.drill,19)
    local u=s.drill.pool[29]
    u.x,u.z,u.hp=2,0,hp
    return s,u
end
local function step(s,n)
    for _=1,n do Combat.step(s,1/60) end
end

-- Time the same basic attack from the first windup frame. The hold starts
-- on the frame showing contact, and the input cooldown runs throughout it.
for _,fps in ipairs({24,30,60,144,240}) do
    local player,worker=setup(84)
    worker.x,worker.z=2.4,-.5
    local dt=1/fps
    Combat.command(player,0,0,worker,false)
    Combat.step(player,dt)
    local frames=math.ceil(.64*.45*fps)
    for _=1,frames-1 do Combat.step(player,dt) end
    assert(player.cs==0 and worker.hp==84)
    Combat.step(player,dt)
    assert(player.cs==1 and player.gold==521 and player.phase==.45)
    local recovery=math.ceil(.12*fps)
    for _=1,recovery do Combat.step(player,dt) end
    assert(math.abs(player.phase-(.45+(recovery*dt-.052)/.64))<1e-6)
    assert(math.abs(player.swing-(player.attackPeriod-(frames+recovery)*dt))<1e-6)
    assert(player.stacks==1 and player.cs==1)
end

local s,u=setup(84)
Combat.command(s,0,0,u,false)
step(s,15)
assert(u.hp==84 and s.cs==0)
Combat.stop(s)
step(s,12)
assert(u.hp==84 and s.swing==0 and s.stacks==0)
Combat.command(s,0,0,u,false)
step(s,19)
assert(u.hp==0 and s.cs==1 and s.gold==521 and s.xp==9 and s.kills==0)
assert(not s.focus and s.hitPause>0 and s.stacks==1)
assert(not Waves.damage(s,u,1) and s.cs==1 and s.gold==521)
s:order(-4,0)
step(s,10)
assert(s.x<0 and s.hitPause==0)

-- An ally beats the windup. Never give gold or a passive stack for a miss.
s,u=setup(35)
Combat.command(s,0,0,u,false)
step(s,13)
u.hp=0
s:onMinionDeath(u,false)
step(s,10)
assert(s.cs==0 and s.xp==9 and s.gold==500 and s.stacks==0)
assert(s.swing==0 and s.pose~="attack" and s.hitPause==0)
s.x=25
s:onMinionDeath(u,false)
assert(s.xp==9)
s.x=0
s:onMinionDeath(s.drill.pool[8],false)
assert(s.xp==9)

-- A heavy attack, an area kill and three separate spell delivery paths.
s,u=setup(134)
u.x,u.z=2.4,-.5
assert(s:visible(u.x,u.z))
s.stacks=2
Combat.command(s,0,0,nil,true)
step(s,20)
assert(s.cs==1 and s.stacks==0)
assert(s.phase==.45 and s.hitPause>.045)
s,u=setup(240)
local ranged=s.drill.pool[32]
ranged.x,ranged.z=3,2
s.xp=95
s:cast("R",0,0)
step(s,19)
assert(s.cs==2 and s.gold==535 and s.level==7 and s.xp==10 and s.points==1)
s,u=setup(180)
u.x=8
s:cast("Q",8,0)
step(s,13)
assert(u.hp==35 and u.x==2)
s,u=setup(120)
s:cast("F",2,0)
step(s,190)
assert(s.cs==1 and u.hp==0)
s,u=setup(90)
s:cast("E",5,0)
step(s,21)
assert(s.cs==1 and s.gold==521)
s,u=setup(220)
s:cast("W",0,0)
s:onMinionStrike(u,140)
assert(s.shield==50 and s.hp==840)
s:onMinionStrike(u,70)
assert(s.hp==820)
s:onMinionStrike(u,820)
assert(s.deaths==1 and s.hp==0)
s:onMinionDeath(u,false)
assert(s.xp==0)
step(s,365)
assert(s.hp==840 and s.deaths==1)
print("Last-hit timing, assisted XP, passive, abilities, shields and respawn passed")
