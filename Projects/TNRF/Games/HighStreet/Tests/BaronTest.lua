-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/BaronTest.lua
--  Description: Check the two teams' pit calls, regrouping and objective control.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Bots=require("Bots")
local function bot(team,index,x,z,lane)
    return {bot=true,team=team,lane=lane,botIndex=index,x=x,z=z,homeX=x,homeZ=z,hp=1000,maxHp=1000,
        damage=90,range=lane==1 and 7 or 3,period=1}
end
local function setup(team)
    local sign=team==1 and 1 or -1
    local jungler=bot(team,team==1 and 2 or 6,-30*sign,0,2)
    local top=bot(team,team==1 and 1 or 5,-3*sign,-77,1)
    local s={bots={jungler,top},teams={jungler,top},time=1178,hp=0,structures={},drill={units={}}}
    local sites={}
    for i=1,8 do sites[i]={hp=0} end
    local pit={role="baron",neutral=true,x=3.5,z=-39.5,hp=0,maxHp=5000,scale=1.65,spawnAt=1200}
    sites[7]={role="dragon",neutral=true,x=-3.5,z=40.5,hp=1000,maxHp=1000}
    sites[9]=pit
    s.jungle={units=sites}
    function s:botAttack(attacker,target,damage)
        target.hp=math.max(0,target.hp-damage)
    end
    return s,jungler,top,pit
end
local function run(s,frames)
    for i=1,frames do
        s.time=s.time+1/30
        Bots.update(s,1/30)
    end
end
for team=1,2 do
    local s,j,top,pit=setup(team)
    run(s,620)
    assert(j.goal==pit and top.goal==pit,"rally before spawn even with a live drake")
    assert(s.calls[team].startPit and not j.target and not top.target,"both teams reach the river")
    pit.hp,pit.spawnAt=pit.maxHp,nil
    run(s,150)
    assert(pit.hp<pit.maxHp and j.target==pit and top.target==pit,"both can reach their attack positions")
    local enemy=bot(3-team,9,j.x-1,j.z,3)
    enemy.unseen=true
    s.teams[3],s.bots[3]=enemy,enemy
    enemy.stunned=1500
    run(s,45)
    assert(j.target==pit,"no response to hidden opponent")
    enemy.unseen=false
    run(s,36)
    assert(j.target==enemy,"peel a challenger")
    pit.hp=150
    run(s,45)
    assert(pit.hp<150,"secure the last hit while contested")
    local x=team==1 and -71 or 71
    s.drill.units[1]={team=3-team,lane=2,x=x,z=0,hp=500}
    run(s,80)
    assert(s.calls[team].guard and not s.calls[team].baron and j.intent=="lane","base first")
    s,j,top,pit=setup(team)
    top.hp=0
    j.x,j.z=-3,-40
    pit.hp,pit.spawnAt=pit.maxHp,nil
    run(s,90)
    assert(pit.hp==pit.maxHp,"no solo start")
    for i=3,4 do
        local challenger=bot(3-team,6+i,-5,-37-i)
        challenger.stunned=1500
        s.teams[i],s.bots[i]=challenger,challenger
    end
    run(s,45)
    assert(s.calls[team].fallBack and not j.target,"avoid walking into a two versus one")
    top.hp=top.maxHp
    top.x,top.z=-3,-39
    run(s,60)
    assert(s.calls[team].baron and not s.calls[team].fallBack,"rejoin with reinforcements")
    pit.hp,pit.spawnAt=0,s.time+360
    run(s,75)
    assert(not s.calls[team].baron and top.goal~=pit,"release the pit until the next spawn")
end
print("Baron staging, pit routing, hidden challengers, peel, secure, retreat and base defence passed")
