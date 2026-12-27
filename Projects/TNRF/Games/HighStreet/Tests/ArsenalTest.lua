-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/ArsenalTest.lua
--  Description: Check aimed attacks, wall stops, telegraphs, crowd control and mirrored casts.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Arsenal=require("Arsenal")
local heroes=require("Champions")

local function setup(id,bot)
    local s={time=0,champion=id,x=0,z=0,team=1,hp=2000,maxHp=2000,mana=100,maxMana=420,
        shield=0,stacks=2,abilities={Q={cd=5}},drill={units={}},jungle={units={}},effects=0}
    local b={heroId=id,bot=true,x=4,z=0,team=2,hp=2000,maxHp=2000,book={shield=0,charges=2,mana=100}}
    local u,v=s,b
    if bot then u,v=b,s end
    s.teams={s,b}
    function s:spellHit(source,target,damage)
        assert(source==u and target.team~=source.team)
        target.hp=target.hp-damage
    end
    function s:spellCC(source,target,kind,seconds)
        assert(source==u and seconds>0)
        target.cc=kind
    end
    function s:botVisible() return true end
    function s:spellFX(source,style,x,z,tx,tz,r,d)
        assert(source==u and style and r>0 and d>0)
        self.effects=self.effects+1
    end
    return s,u,v
end
local function advance(s,n)
    for i=1,n do
        s.time=s.time+.05
        Arsenal.update(s,.05)
    end
end
local hits={binlid={145,260},forklift={115,190},hedge={120,185},badger={100,215},kettle={165,200},
    pylon={125,245},warden={190,270},dart={120,315},lollipop={105,160},seer={110,285}}
for id in pairs(heroes) do
    for i,key in ipairs({"Q","R"}) do
        for _,bot in ipairs({true,false}) do
            local s,u,v=setup(id,bot)
            assert(Arsenal.cast(s,u,key,v.x,v.z))
            assert(v.hp==2000 and s.effects>0)
            advance(s,40)
            assert(v.hp==2000-hits[id][i] and #s.arsenal==0,id..key.." "..v.hp)
        end
    end
end
local s,u,v=setup("binlid")
local worker={slot=1,team=2,hp=300,x=2,z=0}
s.drill.units={worker}
Arsenal.cast(s,u,"Q",10,0)
Arsenal.update(s,.4)
assert(worker.hp==155 and worker.cc=="pull" and v.hp==2000)
s,u,v=setup("dart")
function s:botVisible(origin,x) return x<2 end
Arsenal.cast(s,u,"Q",10,0)
advance(s,10)
assert(v.hp==2000)
s,u,v=setup("warden")
Arsenal.cast(s,u,"Q",9,0)
advance(s,40)
assert(v.hp==2000)
v.x=9
advance(s,5)
assert(v.hp==1810 and v.cc=="root")
s,u,v=setup("seer")
Arsenal.cast(s,u,"R",4,0)
v.z=8
advance(s,20)
assert(v.hp==2000 and s.stacks==0)
print("40 mirrored releases, telegraph dodge, wall block, first contact and trap entry passed")
