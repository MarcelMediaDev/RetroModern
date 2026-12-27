-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/BotSpellsTest.lua
--  Description: Check all ten bot spell rotations, counterplay, cooldowns and hit attribution.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local spells=require("BotSpells")
local kits=require("Champions")
local function clear() return true end
local function setup(id)
    local hero=kits[id]
    local v={bot=true,team=1,hp=900,maxHp=1200,x=7,z=0}
    local u={bot=true,team=2,hp=hero.hp,maxHp=hero.hp,range=hero.reach,damage=hero.ad,x=0,z=0,heroId=id,target=v}
    local s={time=0,teams={u,v},drill={units={}},jungle={units={}}}
    function s:botMagic(a,t,n)
        assert(a==u and t.team~=a.team)
        t.hp=math.max(0,t.hp-n)
    end
    return s,u,v
end
local function cast(s,u,key)
    assert(spells.step(s,u,.01,clear),u.heroId.." missing "..key)
    assert(u.cast.key==key,u.heroId.." "..u.cast.key.." vs "..key)
    while u.cast do
        s.time=s.time+.02
        spells.step(s,u,.02,clear)
        spells.tick(s)
    end
    s.time=s.time+.31
end
local count=0
for id,hero in pairs(kits) do
    local s,u,v=setup(id)
    cast(s,u,"Q")
    assert(v.hp<900 and u.book.Q>0)
    if id=="lollipop" then assert(spells.absorb(s,u,60)==0)
    elseif id=="binlid" then assert(math.abs(v.x-2.4)<.001)
    elseif id=="kettle" then
        s.time=1.8
        spells.tick(s)
        assert(v.hp==735 and #s.scalds==0)
    elseif id=="dart" then assert(v.hp==720) end
    u.hp=math.floor(u.maxHp*.5)
    cast(s,u,"W")
    assert(spells.absorb(s,u,30)==0 and u.book.shield==hero.W[3]-30)
    v.hp,v.x=570,3
    cast(s,u,"R")
    assert(v.hp<=570-hero.R[3])
    u.hp,v.x,v.hp,u.book.Q=u.maxHp,u.range<5 and 6 or 2,800,99
    cast(s,u,"E")
    assert(u.x~=0 and v.hp<800)
    local ready=u.book.R
    assert(spells.absorb(s,u,10000)>u.hp and u.book.R==ready and u.book.charges==0 and u.book.shield==0)
    count=count+1
end
assert(count==10)
local s,u,v=setup("pylon")
local other={hp=300,x=8,z=1,team=1}
s.drill.units={other}
cast(s,u,"Q")
assert(other.hp==200)
assert(spells.basic(s,u,v)==u.damage)
assert(spells.basic(s,u,v)==u.damage)
local ready=u.book.Q
assert(spells.basic(s,u,v)==u.damage+30 and u.book.Q==ready-1)
s.time=50
assert(not spells.step(s,u,.01,function() return false end))
v.structure=true
assert(not spells.step(s,u,.01,clear))
print("Ten bot kits, shields, passives, burns, chain, visibility and structure exclusion passed")
