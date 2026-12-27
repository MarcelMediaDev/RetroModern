-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/ChampionsTest.lua
--  Description: Validate draft loadouts, target rules and lower and upper bounds on sustained damage.
-- =====================================================================================================================

rm={input={}}
package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Combat,Arena,roster=require("Combat"),require("Arena"),require("Champions")
local function hero(id)
    local s=setmetatable({x=0,z=0,route={},next=1},{__index=Arena})
    Combat.start(s)
    s.enemies={}
    s.rivals={{x=2,z=0,hp=900,maxHp=900,team=2,bot=true}}
    function s:onRivalHit(e,amount) e.hp=e.hp-amount end
    function s:onStructureHit(e,amount) e.hp=e.hp-amount end
    assert(Combat.select(s,id))
    return s,s.rivals[1]
end
local function step(s)
    for i=1,24 do Combat.step(s,1/60) end
end
local count=0
for id,c in pairs(roster) do
    count=count+1
    local s,e=hero(id)
    local dps=(c.ad+50/3)/c.period
    assert(dps>70 and dps<102 and s.championName==c.name)
    assert(s.maxHp==c.hp and s.hp==c.hp)
    s.attackDamage=s.attackDamage+25
    Combat.select(s,"binlid")
    assert(s.attackDamage==109)
    for _,k in ipairs({"Q","W","E","R"}) do
        s,e=hero(id)
        s:cast(k,4,0)
        step(s)
        assert(s.abilities[k].cd>0 and s.abilities[k].name==c[k][1],id..k)
        assert((k=="W" and s.shield>0) or e.hp<900,id..k)
    end
end
assert(count==10)
local bonus={binlid=50,forklift=30,hedge=85,badger=30,kettle=78,pylon=30,warden=80,dart=70,lollipop=35,seer=35}
for id,n in pairs(bonus) do
    local s,v=hero(id)
    s.hp,s.mana,s.shield,s.shieldTime,s.abilities.Q.cd=100,100,10,1,5
    local u={hp=100,maxHp=s.maxHp,x=s.x,z=s.z,heroId=id}
    local b={shield=10,expires=1,mana=100,Q=5}
    v.x,v.neutral,v.bot,v.burn,v.hp=8,true,false,1,200
    assert(Combat.passive(s,s,v)==n and Combat.passive(s,u,v,b)==n,id)
    assert(s.hp==u.hp and s.mana==b.mana and s.shield==b.shield and s.shieldTime==b.expires,id)
    assert(s.abilities.Q.cd==b.Q and roster[id].passive[1] and roster[id].passive[2])
    assert(Combat.passive(s,s,{slot=1})==50)
end
print("All champion passives match bot bonuses and preserve last-hit predictions")
local s,e=hero("dart")
e.x=8
s:cast("Q",8,0)
step(s)
assert(e.hp==720)
s,e=hero("pylon")
s.rivals[2]={bot=true,team=2,x=3,z=0,hp=900,maxHp=900}
s:cast("Q",2,0)
step(s)
assert(e.hp==775 and s.rivals[2].hp==800)
s,e=hero("binlid")
s.rivals={}
local beast={neutral=true,hp=1000,maxHp=1000,x=3,z=0}
s.jungle={units={beast}}
Combat.command(s,0,0,nil,true)
step(s)
assert(beast.hp==1000)
s:cast("Q",3,0)
step(s)
assert(beast.hp==855 and beast.x==3 and beast.alert)
s=hero("binlid")
local tower={structure=true,x=8,z=0,hp=900,team=2,radius=5.8}
function s:visible() return false end
Combat.command(s,8,0,tower,false)
step(s)
assert(tower.hp==816 and s.x==0)
print("Ten champion kits, draft stats, variant abilities, neutral and structure targeting passed")
