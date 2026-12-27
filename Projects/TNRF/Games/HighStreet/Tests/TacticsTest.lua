-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/TacticsTest.lua
--  Description: Check attack recovery, coordinated targeting and tower safety in the central lane.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Bots=require("Bots")
local function bot(team,index,x)
    local u={team=team,lane=2,botIndex=index,x=x,z=0,hp=900,maxHp=900,damage=55,range=8,period=1}
    Bots.reset(u)
    u.scan,u.cd,u.intent,u.think=0,.5,"lane",100
    return u
end
local function step(s,u)
    s.time=s.time+.016
    u.scan=0
    Bots.update(s,.016)
end
for side=1,2 do
    local sign=side==1 and 1 or -1
    local u=bot(side,1,0)
    local near=bot(3-side,3,3*sign)
    local far=bot(3-side,4,6*sign)
    local ally=bot(side,2,-2*sign)
    ally.target=far
    ally.stunned,near.stunned,far.stunned=100,100,100
    local s={bots={u,ally,near,far},time=30,structures={},hp=0,drill={units={}}}
    step(s,u)
    assert(u.target==far,"assist an ally")
    far.unseen=true
    step(s,u)
    assert(u.target==near and u.x*sign<0,"drop hidden targets and kite")
    u.cd=0
    step(s,u)
    assert(u.strike==near and not u.moving,"stand still during windup")
    u=bot(side,1,0)
    s.bots={u}
    local tower={x=11*sign,z=0,role="Tower",team=3-side,structure=true,hp=800,radius=2.35,locked=true}
    s.structures={tower}
    local worker={lane=2,team=side,hp=300,x=-4*sign,z=0}
    s.drill.units={worker}
    step(s,u)
    assert(u.evade==tower and u.x*sign<0,"a trailing wave cannot tank a locked tower")
    worker.x,tower.locked=4*sign,false
    step(s,u)
    assert(not u.evade and u.target==tower,"push behind the wave")
    tower.aggressor,tower.alertUntil=u,s.time+3
    step(s,u)
    assert(u.evade==tower and not u.target,"retaliation overrides an allied minion screen")
    tower.aggressor=nil
    worker.hp=0
    step(s,u)
    assert(u.evade==tower and not u.target,"withdraw when cover dies")
end
print("Mirrored tower safety, shared targets and ranged spacing passed")

for team=1,2 do
    local sign=team==1 and 1 or -1
    local mid=bot(team,team==1 and 2 or 7,30*sign)
    local support=bot(team,team==1 and 4 or 9,25*sign)
    support.lane=3
    mid.waypoint=20
    local foe={team=3-team,x=-68*sign,z=0,hp=900,maxHp=900,unseen=true}
    local s={time=650,bots={mid,support},teams={mid,support,foe},structures={},hp=0,
        jungle={units={{hp=0,x=-32,z=-19},{hp=0,x=-14,z=-23},{hp=0,x=-27,z=30},
            {hp=0,x=32,z=19},{hp=0,x=14,z=23},{hp=0,x=27,z=-30}}},drill={units={}}}
    for i=1,3 do
        s.drill.units[i]={team=team,hp=90,lane=1,x=(43+i)*sign,z=-47}
    end
    step(s,mid)
    assert(s.calls[team].lane==1 and not s.calls[team].guard and mid.lane==1)
    foe.unseen=false
    s.time=652
    mid.lane,mid.waypoint=2,20
    support.scan=0
    step(s,mid)
    assert(s.calls[team].guard and mid.waypoint<7 and support.lane==2)
    foe.unseen=true
    s.drill.units={}
    s.time=659
    support.scan=0
    step(s,mid)
    assert(not s.calls[team].lane and support.lane==3)
end
print("Mirrored wave rotations, fog, same-lane defence and return to lane passed")
