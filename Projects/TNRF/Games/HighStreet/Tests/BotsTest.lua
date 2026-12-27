-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/BotsTest.lua
--  Description: Exercise both mirrored roads, hit timing, pursuit and tower cover.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Bots=require("Bots")
local function setup(team,lane)
    local u={team=team,lane=lane,botIndex=1,x=(team==1 and -1 or 1)*(lane==2 and 77 or 82),
        z=(lane-2)*8,hp=1000,maxHp=1000,damage=60,range=3,period=1}
    local s={bots={u},time=30,structures={},hp=0,x=0,z=0,drill={units={}}}
    function s:botAttack(attacker,target,amount)
        assert(attacker==u)
        target.hp=math.max(0,target.hp-amount)
    end
    return s,u
end
local function run(s,frames)
    for i=1,frames do s.time=s.time+1/60 Bots.update(s,1/60) end
end
local defences=require("MatchRefs").defences
for team=1,2 do
    for lane=1,3 do
        local s,u=setup(team,lane)
        -- A friendly escort lets a melee hero push through both final guards
        -- from either flank. The baked collision circles remain after a kill.
        local escort={lane=lane,team=team,hp=100}
        s.drill.units[1]=escort
        for j=1,15 do
            local bank=j<=9 and (j-1)//3+1 or j>=12 and j<=14 and j-11 or nil
            if not bank or (team==1 and 4-bank or bank)==lane then
                local p=defences[j+(team==1 and 15 or 0)]
                s.structures[#s.structures+1]={team=3-team,structure=true,x=p[1],z=p[2],
                    hp=60,radius=j==15 and 5.8 or 2.35}
            end
        end
        for i=1,60*55 do
            escort.x,escort.z=u.x,u.z
            run(s,1)
        end
        for _,t in ipairs(s.structures) do assert(t.hp==0) end
        assert(u.x*(team==1 and 1 or -1)>72 and u.waypoint==(lane==2 and 25 or 26))
    end
end
local s,u=setup(2,2)
u.x,u.z=2,0
s.hp=200
s.locked=true
run(s,12)
assert(s.hp==200 and u.attack)
run(s,20)
assert(s.hp==140)
s.hp=0
Bots.reset(u)
local post={team=1,structure=true,x=0,z=0,lane=2,radius=1,hp=300}
s.structures[1]=post
run(s,90)
assert(post.hp==300)
s.drill.units[1]={team=2,lane=2,x=1,z=0,hp=100}
post.locked=true
run(s,12)
assert(not u.attack)
post.locked=false
run(s,90)
assert(post.hp<300)
print("Bot windup, player attack and tower cover passed")

-- No camps up: neither jungler should adopt mid or last-hit its wave.
for team=1,2 do
    local s,u=setup(team,2)
    u.botIndex=team==1 and 2 or 6
    u.x,u.z=0,0
    s.time=110
    local minion={x=1,z=0,hp=12,lane=2,team=3-team}
    s.drill.units={minion}
    local foe={team=3-team,x=12,z=0,hp=500,maxHp=500}
    s.teams={u,foe}
    local units={}
    for i=1,6 do
        local sign=i<=3 and -1 or 1
        units[i]={x=32*sign,z=19*sign,hp=0,spawnAt=190+i,neutral=true}
    end
    s.jungle={units=units}
    run(s,60*6)
    assert(minion.hp==12 and u.intent=="camp" and math.abs(u.z)>5)
    local first=team==1 and 1 or 4
    units[first].spawnAt=118
    units[first+1].hp,units[first+1].maxHp=600,600
    run(s,60)
    assert(u.goal==units[first+1])
end

-- Both sides must actually reach the neutral sites through the jungle walls.
for team=1,2 do
    local s,u=setup(team,2)
    u.botIndex=team==1 and 2 or 6
    u.homeX,u.homeZ=u.x,u.z
    local foe={x=0,z=0,hp=0,maxHp=240,team=3-team}
    s.teams={u,foe}
    local units={}
    s.jungle={units=units}
    for i,p in ipairs({{-32,-19},{-14,-23},{-27,30},{32,19},{14,23},{27,-30},{-3.5,40.5},{3.5,-39.5}}) do
        units[i]={neutral=true,team=2,x=p[1],z=p[2],hp=i<=6 and 120 or 0,maxHp=120}
    end
    local first=team==1 and 1 or 4
    run(s,60*42)
    for i=first,first+2 do assert(units[i].hp==0,"camp "..i.." missed") end
    foe.hp=120
    if team==2 then
        s.hp,s.maxHp,s.team=120,240,1
        s.teams[2]=s
    else
        s.bots[2]=foe
        foe.botIndex,foe.lane,foe.range,foe.damage,foe.period=8,2,2,1,1
        Bots.reset(foe)
        -- Hold the wounded target in lane instead of routing it back to spawn.
        foe.homeX,foe.homeZ=96,0
        foe.cd,foe.pinned=30,s.time+17
    end
    -- Finish an in-flight swing before evaluating the gank decision.
    for i=1,120 do
        run(s,1)
        if u.intent=="gank" then break end
    end
    assert(u.intent=="gank")
    run(s,60*15)
    assert(s.teams[2].hp==0)
    for i=7,8 do
        units[i].hp=120
        run(s,60*24)
        assert(units[i].hp==0,"pit "..i.." missed")
    end
    u.padX,u.padZ=team==1 and -96 or 96,0
    u.homeX,u.homeZ=u.padX,u.padZ
    u.hp=50
    run(s,60*2)
    assert(u.recall and math.abs(u.hp-56)<.001)
    u.stunned=s.time+.5
    run(s,1)
    assert(not u.recall)
    run(s,60*7)
    assert(u.recall and math.abs(u.hp-77.05)<.001)
    run(s,60*3)
    assert(not u.recall and math.abs(u.x-u.padX)<4.15)
    run(s,60*6)
    assert(u.hp>=820)
end
-- A jungler should switch from the player to an objective it can secure.
local match,jungler=setup(2,2)
jungler.x,jungler.z,jungler.botIndex=1,0,6
match.hp,match.maxHp,match.team=200,200,1
local sites={}
for i=1,6 do sites[i]={hp=0} end
local dragon={x=2,z=0,hp=500,maxHp=500,neutral=true,team=2}
sites[7]=dragon
match.jungle={units=sites}
run(match,3)
assert(jungler.intent=="objective" and jungler.target==match)
dragon.hp=45
run(match,96)
assert(dragon.hp==0)
print("Mirrored jungle clears, ganks, contested pit routes and retreat passed")
