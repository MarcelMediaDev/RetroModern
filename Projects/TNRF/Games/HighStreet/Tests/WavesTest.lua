-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/WavesTest.lua
--  Description: Simulate repeated lane encounters, projectiles, last hits and leashing.
-- =====================================================================================================================
package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local W,grid=require("Waves"),require("Trails")
local Combat=require("Combat")
local function arena()
    local s={x=-96,z=0,drill=W.new(),shots=0,impacts=0,deathsSeen=0,lastHits=0,hits=0}
    Combat.start(s)
    function s:onShot(u,v,duration)
        assert(u.role~="Melee" and duration>0 and u.shot.progress==0)
        self.shots=self.shots+1
    end
    function s:onImpact(u,v)
        assert(v.hp>0)
        self.impacts=self.impacts+1
    end
    function s:onMinionStrike(u,amount)
        assert(u.team==2 and amount==math.floor(u.damage*.55+.5) and amount>0)
        self.hits=self.hits+1
    end
    function s:onMinionDeath(u,last)
        assert(u.hp==0 and u.dead==0)
        self.deathsSeen=self.deathsSeen+1
        if last then self.lastHits=self.lastHits+1 end
    end
    return s
end

-- Either team can draw worker fire. A nearer champion cannot steal retaliation.
for team=1,2 do
    local game=arena()
    local wave=game.drill
    W.update(wave,19,game)
    local u=wave.pool[8]
    u.team,u.x,u.z,u.think,u.cd,u.formed=team,0,0,0,0,true
    u.attack,u.target,u.strike=nil,nil,nil
    wave.units={u}
    local bot={team=3-team,bot=true,hp=500,x=2,z=0}
    local other={team=3-team,bot=true,hp=500,x=1,z=0}
    game.teams={other,bot}
    function game:onMinionStrike(source,amount,target)
        assert(source==u and target==bot)
        target.hp=target.hp-amount
    end
    W.strike(game,u,1,bot)
    W.update(wave,.45,game)
    assert(bot.hp==500-math.floor(u.damage*.55+.5) and other.hp==500)
    bot.unseen=true
    W.update(wave,.6,game)
    assert(u.target==other)
end

-- A structure is struck on the tool contact frame or projectile arrival.
do
    local match=require("Match")
    local game=arena()
    local wave=game.drill
    W.update(wave,19,game)
    local u=wave.pool[11]
    local tower={x=u.x+6,z=u.z,team=2,role="Tower",structure=true,hp=500,radius=2.35}
    wave.units={u}
    game.structures,game.siegeTarget,game.onSiegeHit={tower},match.siege,match.siegeHit
    game.time=600
    u.push,u.cd,u.target,u.attack,u.strike,u.shot=1,0,nil,nil,nil,nil
    local hits=game.impacts
    W.update(wave,.1,game)
    assert(u.attack and not u.shot and tower.hp==500)
    W.update(wave,.4,game)
    assert(u.shot and u.shot.target==tower and tower.hp==500)
    W.update(wave,.26,game)
    assert(not u.shot and tower.hp==500-u.damage and game.impacts==hits+1)
end

-- March a third-wave worker down each real lane, with no defending wave.
do
    local match,refs=require("Match"),require("MatchRefs")
    local missed={}
    for team=1,2 do
        for lane=1,3 do
            for tier=1,5 do
                for rank=1,7 do
                    local game=arena()
                    local wave=game.drill
                    game.hp,game.time=0,600
                    wave.first,wave.nextSpawn,wave.wave=-60,0,2
                    W.update(wave,4,game)
                    local u=wave.pool[84+(team-1)*21+(lane-1)*7+rank]
                    wave.units,wave.nextSpawn={u},math.huge
                    local index=(team==1 and 15+(3-lane)*3 or (lane-1)*3)+tier
                    if tier>3 then index=(team==1 and 15 or 0)+tier+6 end
                    local p=refs.defences[index]
                    local tower={x=p[1],z=p[2],team=3-team,lane=lane,role="Tower",structure=true,hp=500,radius=2.35}
                    if tier>3 then tower.lane=nil end
                    game.structures,game.siegeTarget,game.onSiegeHit={tower},match.siege,match.siegeHit
                    for step=1,700 do
                        W.update(wave,.1,game)
                        if game.impacts>=2 then break end
                    end
                    if tower.hp~=500-2*u.damage then
                        missed[#missed+1]=index.."/"..lane.."/"..rank
                    else
                        assert(game.shots==(rank<=3 and 0 or 2))
                    end
                end
            end
        end
    end
    assert(#missed==0,table.concat(missed,", "))
end

local s=arena()
local d=s.drill
local seen,lanes={},{}
local overlappingWaves=false
for t=1,130*60 do
    W.update(d,1/60,s)
    if t==899 then assert(#d.units==0) end
    if t==900 then assert(#d.units==6) end
    if t==19*60 then assert(#d.units==36) end
    if t==36*60 then
        assert(d.pool[8].attack or d.pool[8].cd>0)
        assert(d.pool[1].moving)
        for _,i in ipairs({8,11,29,32}) do
            assert(math.abs(d.pool[i].z-d.pool[i+2].z)>4.3,"column did not deploy")
        end
    end
    local active={}
    for i,u in ipairs(d.units) do
        assert(not active[u.slot] and d.pool[u.slot]==u and u.active)
        active[u.slot],seen[u.slot]=true,true
        assert((u.role=="Siege")== (u.rank==7))
        assert(u.rank<7 or u.wave%3==0)
        assert(u.hp>=0 and u.hp<=u.maxHp and ((u.hp==0)==(u.dead~=nil)))
        if u.wave~=d.wave then overlappingWaves=true end
        if u.attack then lanes[u.lane]=true end
        local x,z=math.floor(u.x+.5),math.floor(u.z+.5)
        assert(grid[129+z]:byte(129+x)==46,"off trail "..t.." "..u.slot)
        if t%5==0 and u.hp>0 then
            for _,post in ipairs(s.enemies) do
                assert((post.x-u.x)^2+(post.z-u.z)^2>1.6^2,"post overlap")
            end
            for j=1,i-1 do
                local v=d.units[j]
                if v.hp>0 then assert((v.x-u.x)^2+(v.z-u.z)^2>1.05^2,"overlap "..t) end
            end
        end
    end
end
for id=1,126 do
    local siege=id%7==0
    if not siege or id>84 then assert(seen[id],id) end
end
assert(d.wave==4 and overlappingWaves and lanes[1] and lanes[2] and lanes[3])
assert(s.shots>0 and s.impacts>s.shots and s.deathsSeen>50 and s.lastHits==0)

-- A stationary champion splits a friendly column without moving himself.
do
    local test=arena()
    W.update(test.drill,20,test)
    local worker=test.drill.pool[8]
    local x,z=worker.x,worker.z
    test.drill.units={worker}
    worker.stunned=999
    for i=-5,5 do
        test.x,test.z=x+i*.3,z
        W.update(test.drill,1/30,test)
        assert(worker.x==x and worker.z==z,"walking pushed an idle worker")
    end
end
s=arena()
s.x,s.z=-40,-2
W.update(s.drill,23,s)
local ally=s.drill.pool[8]
for i=1,4*60 do
    W.update(s.drill,1/60,s)
    assert((ally.x-s.x)^2+(ally.z-s.z)^2>1.3^2)
end
assert(ally.x>-34 and s.x==-40 and s.z==-2)
assert(not W.damage(s,ally,999) and ally.hp==ally.maxHp)

-- Hook a marching enemy, draw retaliation, then blink outside the leash.
local enemy=s.drill.pool[29]
s.x,s.z=enemy.x-6,enemy.z
assert(not W.damage(s,enemy,20))
enemy.x=s.x+2.4
W.update(s.drill,.85,s)
assert(s.hits>0 and enemy.target==s and enemy.stats.period==1.55)
s.x,s.z=-96,0
local initial=enemy.x
for i=1,5*60 do
    local x,z,walk=enemy.x,enemy.z,enemy.distance
    W.update(s.drill,1/60,s)
    assert((enemy.x-x)^2+(enemy.z-z)^2<.5^2 and enemy.distance>=walk,"discontinuity")
end
assert(enemy.target~=s and enemy.x<initial-7,"lost lane after hook")
assert(W.damage(s,enemy,enemy.hp) and not W.damage(s,enemy,1))
assert(s.lastHits==1 and s.deathsSeen==1)
W.update(s.drill,.8,s)
assert(not enemy.active)

-- Remove one side before first contact. Survivors must advance beyond
-- the river and the empty gate must never award a phantom last hit.
s=arena()
W.update(s.drill,20,s)
for _,u in ipairs(s.drill.units) do
    if u.team==2 then W.damage(s,u,u.hp) end
end
W.update(s.drill,24,s)
assert(s.drill.pool[8].x>15 and s.deathsSeen==18)
print("Council lanes: formation, sustained waves, combat, projectiles, spacing, pulls, last hits and push passed")

-- Only the matching lane gets a reinforced worker. Check both mirrored bases.
s=arena()
s.structures={[29]={hp=0},[14]={hp=0}}
W.update(s.drill,20,s)
local pool=s.drill.pool
assert(pool[7].active and pool[42].active and not pool[14].active and not pool[28].active)
assert(pool[7].reinforced and pool[42].reinforced)
assert(pool[7].maxHp==pool[7].stats.hp+180 and pool[42].damage==pool[42].stats.damage+12)
s.structures[29].hp,s.structures[14].hp=1,1
W.update(s.drill,30,s)
assert(not pool[49].active and not pool[84].active)
s=arena()
s.drill.time,s.drill.first,s.drill.nextSpawn=1499,30,1500
s.drill.wave=49
W.update(s.drill,6,s)
for i=49,84,7 do
    assert(not s.drill.pool[i].reinforced)
    assert(s.drill.pool[i].active and s.drill.pool[i].damage==s.drill.pool[i].stats.damage+15)
end
print("Mirrored inhibitor pressure, recovery and late siege waves passed")

