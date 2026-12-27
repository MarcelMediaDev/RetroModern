-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/MatchTest.lua
--  Description: Exercise the playable match through the scene script with stand-in transforms.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local v,q={},{}
function v.__sub(a,b) return Vec3(a.x-b.x,a.y-b.y,a.z-b.z) end
function Vec3(x,y,z) return setmetatable({x=x,y=y,z=z},v) end
function v.__add(a,b) return Vec3(a.x+b.x,a.y+b.y,a.z+b.z) end
function v.__mul(a,b) return Vec3(a.x*b,a.y*b,a.z*b) end
Quat={fromEuler=function() return setmetatable({},q) end}
function q.__mul(a,b) return b end
local objects={}
local function noop() return false end
local function find(id)
    if not objects[id] then
        local p=id=="f0240e69862a4c109e43caeb1165cb7d" and -96 or 0
        local t={position=Vec3(p,2.44,0),rotation=Quat.fromEuler(),scale=Vec3(1,1,1)}
        objects[id]={active=true,setProperty=function(_,component,k,value)
            if component=="UiImage" and k=="texture" then
                assert(type(value)=="string" and #value==32 and value:match("^%x+$"),"Invalid texture GUID")
            end
        end,getTransform=function() return t end}
    end
    return objects[id]
end
local key
local function pressed(k) return k==key end
rm={scene={findByGuid=find},input={isKeyDown=pressed,wasKeyPressed=pressed,isMouseDown=noop,wasMousePressed=noop,
    pointer=function() return {x=0,y=0,aspect=16/9,down=false} end,mouseWheel=function() return 0,0 end}}
local Arena=require("Arena")
local s=setmetatable({gameObject=find("camera")},{__index=Arena})
local function frame(k)
    key=k
    s:onUpdate(1/30)
end
do
    local game=setmetatable({gameObject=find("camera")},{__index=Arena})
    game:onStart()
    key="Enter"
    game:onUpdate(1/30)
    key=nil
    game:order(0,0)
    for i=1,446 do game:onUpdate(1/30) end
    assert(game.time<15 and game.time>14.8 and not game.news)
    assert((game.x-game.spawnX)^2+(game.z-game.spawnZ)^2<=4^2)
    for _,u in ipairs(game.bots) do
        assert(u.x==u.homeX and u.z==u.homeZ and math.abs(u.x-(u.team==1 and -96 or 96))<2)
    end
    while game.time<24.9 do game:onUpdate(1/30) end
    assert(game.drill.wave==0 and game.x>game.spawnX+5 and not game.news)
    for _,u in ipairs(game.bots) do assert(math.abs(u.x-u.padX)>5,u.heroId) end
    for i=1,6 do game:onUpdate(1/30) end
    assert(game.drill.wave==1)
    objects={}
end
s:onStart()
assert(s.pickOpen)
frame("Enter")
assert(s.champion=="binlid")
assert(#s.bots==9 and #s.structures==30)
do
    local vault=require("Vault")
    for _,index in ipairs({12,13,14,15,27,28,29,30}) do
        local rig=assert(s.structures[index].vault)
        assert(#rig==(index%15==0 and 16 or 10))
        assert(#rig.clip.idle[1]==7*#rig)
    end
    local core=s.structures[15]
    vault.ending(core,0)
    vault.ending(core,1/120)
    assert(core.vault.blend==.25)
    vault.ending(core,0)
    local lock=s.structures[12]
    local shard=lock.vault[4].object
    local start=s.time
    lock.hp,lock.rebuild=0,start+300
    vault.update(s,lock)
    s.time=start+2
    vault.update(s,lock)
    assert(not shard.active and lock.vault[1].object.active)
    s.time=start+299.8
    vault.update(s,lock)
    assert(shard.active and lock.hp==0)
    lock.hp,lock.rebuild=lock.maxHp,nil
    s.time=start+300
    vault.update(s,lock)
    assert(shard.active and lock.vault[4].transform.scale.x==1)
    s.time=start
    vault.bind(lock,12)
end
do
    local den=require("Den")
    local frames=require("DenFrames")
    assert(#frames.crew==126 and #frames.wild==9)
    for _,u in ipairs(s.drill.pool) do
        local m=u.rig.den
        assert(m and m.role==u.role)
        if u.rank==7 then
            local unit={rig=u.rig,slot=u.slot,distance=3.4,moving=true,reinforced=true}
            den.march(unit,1)
            assert(m.heavy.role=="Super" and m.heavy[1].obj.active and not m[1].obj.active)
            unit.reinforced=false
            den.march(unit,2)
            assert(not m.heavy[1].obj.active and m[1].obj.active)
        end
    end
    for _,list in ipairs({frames.crew,frames.wild}) do
        for _,row in ipairs(list) do
            for _,clip in pairs(frames[row.role]) do
                for _,sample in ipairs(clip) do assert(#sample==6*#row) end
            end
        end
    end
    for i=1,9 do
        local u={rig={den=den.creature(i)},x=i,tell=.5,delay=1}
        den.fight(u,1)
        u.tell,u.strike=nil,.32
        den.fight(u,1.5)
        u.death=2
        den.fight(u,2.5)
    end
    print("All lane and wildlife rigs, foreman swaps, strike and death clips passed")
end
do
    local motion=require("BinlidMotion")
    local tracks=require("BinlidFrames")
    frame()
    assert(s.motion and s.motion.root.active and not s.rig.Torso.obj.active)
    assert(not s.rig.Footing.obj.active)
    for i=1,9 do assert(not s.board["Bot"..i.."Footing"].obj.active) end
    for i=1,17 do
        for _,sample in ipairs(tracks[i]) do assert(#sample==23*3+9) end
    end
    local actor={hp=100,flash=0,stacks=2,pose="attack",phase=.1,cast=s.cast}
    local clock={time=0}
    motion.equip(actor,0,"binlid",s.rig,"")
    local function check(clip,seconds)
        clock.time=clock.time+seconds
        motion.update(clock,actor,seconds)
        assert(actor.motion.clip==clip,"Unexpected Binlid action "..actor.motion.clip)
    end
    check(6,.05)
    actor.stacks,actor.phase=0,.45
    check(6,.2)
    actor.pose="cast"
    for i,key in ipairs({"Q","W","E","R"}) do actor.spell=key check(i+6,.1) end
    actor.hp=0
    check(17,.1)
    check(17,2)
    assert(actor.motion[1].x < -80)
    actor.hp,actor.pose=100,"idle"
    check(16,.1)
    check(1,1.4)
    actor.pose="run"
    check(3,.1)
    actor.hindered=clock.time+1
    check(2,.1)
    print("Sir Binlid tracks, third hit, spells, death, respawn and gaits passed")
end

do
    local motion=require("BinlidMotion")
    local seen,count={},0
    for id,tracks in pairs(require("RosterFrames")) do
        if id~="binlid" then
            count=count+1
            local width=3*#tracks.slots[0]
            for _ in pairs(tracks.pos) do width=width+3 end
            for _ in pairs(tracks.scale) do width=width+1 end
            for clip=1,16 do
                assert(#tracks[clip]>=2,id)
                for _,row in ipairs(tracks[clip]) do assert(#row==width,id) end
            end
            for slot=0,9 do
                local ids=tracks.slots[slot]
                assert(#ids==#tracks.slots[0])
                for _,guid in ipairs(ids) do
                    assert(#guid==32 and guid:match("^%x+$") and not seen[guid],id)
                    seen[guid]=true
                end
                local parts={Torso={obj={}},LegL={obj={}},LegR={obj={}}}
                local actor={hp=100,flash=0,bot=slot>0,pose="idle"}
                local clock={time=0}
                local root=find(ids[1])
                local active=root.active
                motion.equip(actor,slot,id,parts,"")
                assert(actor.motion.root==root and root.active and not parts.Torso.obj.active)
                local function sample(expected)
                    clock.time=clock.time+.2
                    motion.update(clock,actor,.2)
                    assert(actor.motion.clip==expected,id.." slot "..slot)
                end
                sample(1)
                for i,key in ipairs({"Q","W","E","R"}) do
                    if actor.bot then actor.cast={key=key,phase=.5}
                    else actor.pose,actor.spell,actor.phase="cast",key,.5 end
                    sample(i+6)
                    if id=="badger" and key=="Q" then
                        for _,beat in ipairs({10,16,27}) do
                            local phase=(beat-1)/(#tracks[7]-1)
                            if actor.bot then actor.cast.phase=phase else actor.phase=phase end
                            sample(7)
                            assert(actor.motion.left.obj.active==(beat~=16))
                            assert(actor.motion.right.obj.active==(beat==16))
                            local hand=beat==16 and actor.motion.right or actor.motion.left
                            local peak=hand.t.scale.z
                            assert(peak>1 and hand.t.scale.x>1)
                            if beat==27 then
                                -- Playback 27 must sample authored pose 21, including the wrists.
                                local j=1
                                for index,part in ipairs(actor.motion) do
                                    if tracks.pos[index] then j=j+3 end
                                    assert(math.abs(part.x-tracks[7][21][j]*.01)<.001)
                                    j=j+3+(tracks.scale[index] and 1 or 0)
                                end
                            end
                            phase=beat/(#tracks[7]-1)
                            if actor.bot then actor.cast.phase=phase else actor.phase=phase end
                            sample(7)
                            assert(hand.obj.active and hand.t.scale.z==peak)
                        end
                        actor.stunned=clock.time+1
                        sample(12)
                        assert(not actor.motion.left.obj.active and not actor.motion.right.obj.active)
                        actor.stunned=nil
                    end
                end
                actor.cast,actor.pose,actor.recall=nil,"idle",clock.time+8
                sample(13)
                actor.recall,actor.hp=nil,0
                sample(15)
                actor.hp=100
                sample(16)
                root.active=active
                for _,joint in ipairs(actor.motion) do
                    joint.t.position=joint.origin
                    joint.t.rotation=Quat.fromEuler()
                    joint.t.scale=Vec3(1,1,1)
                end
            end
        end
    end
    assert(count==9)
    print("Nine solo rigs, 144 actions and 90 distinct slot bindings passed")
end
do
    local hud,refs=require("Hud"),require("TacticalRefs")
    local h,rival,ally=s.hud,s.bots[5],s.bots[1]
    local hidden,hp,fort=rival.hidden,ally.hp,s.structures[1]
    local health=fort.hp
    s.route={{s.x+30,s.z},{s.x+30,s.z+30}}
    s.next=1
    rival.hidden=false
    ally.hp=ally.maxHp/2
    hud.update(s,0)
    assert(h.Scout5.active and h.Scout5.texture==refs.red[rival.heroId])
    assert(h.Life1.width==16 and h.Power1.active and h.Rank1.text==tostring(ally.level))
    assert(h.trailCount>20 and h.Goal.active and h.trail[13].y<h.trail[1].y and h.trail[22].y>h.trail[13].y)
    rival.hidden=true
    fort.hp=0
    require("Combat").stop(s)
    hud.update(s,0)
    assert(not h.Scout5.active and not h.Site1.active and not h.Goal.active and not h.trail[1].active)
    rival.hidden,ally.hp,fort.hp=hidden,hp,health
    s.route,s.next={},1
end
do
    local m=require("Match")
    local game=setmetatable({gameObject=find("camera")},{__index=Arena})
    game:onStart()
    require("Board").enter(game,"binlid")
    local tower,enemy=game.structures[1],game.bots[5]
    local worker={hp=500,team=2,x=tower.x+1,z=tower.z,slot=1}
    game.drill.units={worker}
    enemy.x,enemy.z,enemy.unseen=tower.x+5,tower.z,false
    game.x,game.z=tower.x+3,tower.z
    m.update(game,0)
    assert(tower.pendingShot==worker)
    local warder=require("Warder")
    local tracks=require("WarderFrames")
    for i,t in ipairs(game.structures) do
        assert((t.warder~=nil)==(t.role=="Tower"))
        if t.warder then
            assert(#t.warder==28 and t.warder.slot==tracks.slots[i])
            assert(not t.warder.ruin.active)
        end
    end
    assert(not tower.object.active and tower.warder.rig.active)
    assert(tower.warder.row==tracks.fire[22])
    m.resolve(game,enemy,game,10)
    assert(tower.aggressor==enemy and tower.pendingShot==worker)
    tower.cd,tower.pendingShot=0,nil
    m.update(game,0)
    assert(tower.pendingShot==enemy)
    enemy.x=tower.x+14
    tower.cd,tower.pendingShot=0,nil
    m.update(game,0)
    assert(not tower.aggressor and tower.pendingShot==worker)
    tower=game.structures[16]
    game.x,game.z=tower.x+6,tower.z
    m.rivalHit(game,enemy,5,"hit")
    assert(tower.aggressor==game)
    local fx=require("Impact")
    local sample={time=0,camera=game.camera,impacts=game.impacts,project=function() return .5,.5 end,height=function() return 0 end}
    fx.update(sample,1)
    for team,prefix in ipairs({"Teal","Red"}) do
        local v={hp=10,x=10,z=0}
        fx.shot(sample,0,0,10,0,team,"Siege",.32,v,{dx=1,dz=0})
        local bolt=sample.impacts.active[8]
        assert(bolt.key==prefix.."Lance")
        v.z=4
        fx.update(sample,.16)
        assert(bolt.t.position.z==2 and sample.impacts[prefix.."Wake"][1].live)
        local flightLight=sample.impacts[prefix.."Light"][1]
        assert(flightLight.shown and flightLight.t.position.z==2 and flightLight.watts>0)
        fx.update(sample,.19)
        fx.hit(sample,10,4,team,"tower")
        assert(#sample.impacts.active==28 and sample.impacts.active[1].key==prefix.."Ember")
        assert(sample.impacts.active[1].vx~=sample.impacts.active[2].vx)
        fx.update(sample,.07)
        local glow,light=sample.impacts.active[27],sample.impacts.active[28]
        assert(glow.shown and light.shown and light.watts>0 and glow.t.position.x==10)
        fx.update(sample,.5)
        assert(not glow.shown and not light.shown)
        assert(#sample.impacts.active==0)
    end
    for team,prefix in ipairs({"Teal","Red"}) do
        for _,role in ipairs({"Ranged","Siege"}) do
            local victim={hp=100,x=9,z=0}
            local b={duration=.32,progress=0,target=victim,x0=0,z0=0,y=1.1}
            local u={x=0,z=0,shot=b,team=team,role=role,slot=1}
            fx.workerShot(sample,u,victim)
            local key=prefix..(role=="Siege" and "Shot" or "Bolt")
            local e=sample.impacts[key][1]
            b.progress,b.y,victim.z=.5,2,3
            fx.update(sample,.007)
            assert(e.shown and e.age==.16 and e.t.position.z>1.4 and e.t.position.z<1.5)
            assert(not sample.impacts[prefix.."Light"][1].live)
            b.progress=1
            fx.update(sample,.007)
            assert(not e.shown and not e.live)
            fx.workerHit(sample,u,victim)
            fx.update(sample,1)
            assert(#sample.impacts.active==0)
        end
    end
    -- Play both primary spells through the real cast clock for every hero.
    local arsenal=require("Arsenal")
    sample.spellFX=require("Flourish").fx
    sample.teams,sample.drill,sample.jungle={},{units={}},{units={}}
    do
        local mobility=require("Mobility")
        local caster={heroId="badger",hp=300,maxHp=500,x=0,z=0,team=1}
        local target={x=4.99,z=0,hp=100,team=2}
        sample.teams={caster,target,{x=5.01,z=0,hp=100,team=2}}
        sample.botVisible=function() return true end
        local slows=0
        sample.spellCC=function(_,u,v,k,d,p)
            assert(u==caster and v==target and k=="slow" and d==1.4 and p==.55)
            slows=slows+1
        end
        -- Enemy vision must never gate friendly effects, even before entering combat.
        caster.unseen=true
        mobility.cast(sample,caster,"W",0,0)
        assert(slows==1 and #sample.impacts.active==22)
        local leaf=sample.impacts.HedgerowLeaf[1]
        local dust=sample.impacts.LoamDust[1]
        local function step(dt)
            mobility.update(sample,dt)
            fx.update(sample,dt)
        end
        caster.x=9
        step(.25)
        assert(leaf.obj.active and leaf.t.position.x>6 and dust.obj.active and dust.t.position.x<=5)
        caster.hidden=true
        step(.25)
        assert(not leaf.obj.active)
        caster.hidden=false
        for i=1,3 do
            step(.25)
            assert(leaf.obj.active)
            step(.25)
            assert(caster.hp==300+40*i)
            if i<3 then step(.5) end
        end
        assert(#sample.impacts.active==0 and not leaf.obj.active and #sample.mobility==0)
        local hits,launches=0,0
        caster.book={}
        sample.spellHit=function(_,u,v,n)
            assert(u==caster and v==target and n==85)
            hits=hits+1
        end
        sample.spellCC=function(_,u,v,k,d)
            assert(u==caster and v==target and k=="knockup" and d==.65)
            launches=launches+1
        end
        caster.x=0
        target.x=10.19
        sample.teams[3].x=10.21
        mobility.cast(sample,caster,"E",7,0)
        step(.06)
        local ridge=sample.impacts.SettRift
        assert(ridge[1].obj.active and not ridge[4].obj.active and hits==0)
        caster.unseen=false
        step(.16)
        assert(caster.x==7 and hits==1 and launches==1 and caster.book.charges==2)
        assert(sample.impacts.SettLip[1].obj.active)
        step(1)
        assert(#sample.impacts.active==0)
        mobility.cast(sample,caster,"E",7,1.4)
        assert(#sample.impacts.active==6)
        step(.05)
        mobility.cancel(sample,caster)
        step(.22)
        assert(caster.z<1 and hits==1 and not sample.impacts.SettLip[1].obj.active)
        step(1)
        assert(#sample.impacts.active==0)
        caster.team,caster.hidden,caster.unseen=2,true,true
        fx.cast(sample,caster,"badger","burst",0,0,0,0,5,.42,0,{kind="regen"})
        fx.cast(sample,caster,"badger","dash",0,0,7,0,1.2,.22,0,{kind="dash",a=0,b=0,x=7,z=0,due=.22})
        assert(#sample.impacts.active==0)
        sample.spellHit=nil
        sample.teams,sample.botVisible,sample.spellCC={},nil,nil
    end
    do
        local caster={x=0,z=0,hp=200,maxHp=600,team=1,heroId="badger",book={mana=50}}
        local hits,launches=0,0
        for _,x in ipairs({6,7,8,9,12.25,12.26}) do
            table.insert(sample.teams,{team=2,hp=500,x=x,z=0})
        end
        sample.spellHit=function(_,u,v,n,_,key)
            assert(u==caster and n==215 and key=="R" and v.x<=12.25)
            hits=hits+1
        end
        sample.spellCC=function(_,u,v,kind,span)
            assert(u==caster and kind=="knockup" and span==.85)
            launches=launches+1
        end
        assert(arsenal.cast(sample,caster,"R",18,0))
        local field=sample.arsenal[1]
        assert(field.x==8 and field.r==4.25 and field.delay==.55)
        local function advance(dt)
            arsenal.update(sample,dt)
            fx.update(sample,dt)
        end
        for i=1,54 do advance(.01) end
        assert(hits==0 and not sample.impacts.FaultCrown[1].live)
        assert(sample.impacts.FaultClast[1].obj.active and sample.impacts.FaultVein[1].obj.active)
        advance(.011)
        assert(hits==5 and launches==5 and caster.hp==320)
        advance(.15)
        assert(sample.impacts.FaultCrown[2].obj.active)
        assert(sample.impacts.FaultCrown[2].t.scale.y>3)
        advance(2)
        assert(#sample.impacts.active==0 and hits==5)
        sample.teams,sample.spellHit,sample.spellCC={},nil,nil
    end
    local heroes=0
    for id in pairs(arsenal.info) do
        heroes=heroes+1
        local u={heroId=id,hp=500,maxHp=500,x=0,z=0,team=1,book={shield=0,mana=50,charges=2}}
        for _,key in ipairs({"Q","R"}) do
            assert(arsenal.cast(sample,u,key,6,0))
            local marks=0
            for _,e in ipairs(sample.impacts.active) do
                if e.key==id.."Mark" then marks=marks+1 end
            end
            if id=="pylon" and key=="R" then assert(sample.impacts.ArcFlash[1].live)
            elseif id=="dart" and key=="R" then assert(marks==3)
            elseif id=="seer" and key=="Q" then assert(marks==5)
            elseif id=="badger" and key=="R" then
                assert(marks==0 and sample.impacts.FaultVein[1].live)
                assert(sample.impacts.active[#sample.impacts.active-1].special=="boundary")
            elseif id=="badger" and key=="Q" then
                assert(#sample.impacts.active==12 and sample.impacts.active[1].key=="SettRake")
                fx.update(sample,.075)
                assert(sample.impacts.active[4].obj.active)
                assert(sample.impacts.active[4].t.scale.z>0)
            else assert(marks>0,id..key) end
            for i=1,96 do
                arsenal.update(sample,.05)
                fx.update(sample,.05)
            end
            assert(#sample.impacts.active==0 and #sample.arsenal==0,id..key)
        end
        u.unseen=true
        u.cast={key="R",duration=.72}
        fx.gather(sample,u,u.cast)
        fx.update(sample,.1)
        assert(#sample.impacts.active==(id=="badger" and 5 or 7))
        if id=="badger" then assert(sample.impacts.active[1].key=="FaultHeat") end
        assert(sample.impacts.active[1].obj.active)
        u.cast=nil
        fx.update(sample,.1)
        for _,particle in ipairs(sample.impacts.active) do assert(not particle.obj.active) end
        fx.update(sample,1)
        for i=1,6 do fx.contact(sample,u,{x=i,z=0,slot=i}) end
        for _,particle in ipairs(sample.impacts.active) do
            assert(particle.special=="bloom" or particle.special=="ember")
        end
        fx.update(sample,1)
        fx.shot(sample,0,0,5,0,1,"Ranged",.17,nil,nil,id)
        fx.update(sample,.08)
        assert(fx.basic(sample,u,{x=5,z=0}))
        fx.control(sample,u,"root",1)
        fx.update(sample,.1)
        fx.update(sample,2)
        assert(#sample.impacts.active==0)
    end
    assert(heroes==10)
    local mobility=require("Mobility")
    sample.spellHit,sample.spellCC=noop,noop
    for id in pairs(mobility.info) do
        for _,key in ipairs({"W","E"}) do
            local u={heroId=id,hp=500,maxHp=500,x=0,z=0,team=1,book={Q=3,W=3,shield=0,expires=0,mana=50,charges=2}}
            sample.teams={u}
            mobility.cast(sample,u,key,5,0)
            assert(#sample.impacts.active>0,id..key)
            for i=1,125 do
                mobility.update(sample,.05)
                fx.update(sample,.05)
            end
            assert(#sample.impacts.active==0,id..key)
        end
    end
    for _,role in ipairs({"camp","dragon","herald","baron"}) do
        local u={role=role,x=0,z=0,tx=3,tz=0,radius=3,tell=.7,delay=.7,hp=250,round=3,epic=role~="camp"}
        fx.monster(sample,u,"warn")
        fx.update(sample,.35)
        assert(sample.impacts.active[1].special=="fuse")
        u.tell=nil
        fx.monster(sample,u,"strike")
        fx.update(sample,.1)
        fx.monster(sample,u,"death")
        fx.update(sample,2)
        assert(#sample.impacts.active==0)
    end
    local held=game.structures[1]
    assert(held.cd==1.55)
    game.time=.9
    warder.update(game,held)
    assert(not held.warder.charged and held.object.active)
    game.time=1.27
    warder.update(game,held)
    assert(held.warder.charged and held.warder.rig.active)
    game.time=1.56
    warder.update(game,held)
    assert(held.object.active and not held.warder.rig.active)
    m.structureHit(game,tower,100000)
    local motion=tower.warder
    assert(tower.hp==0 and not tower.object.active and motion.rig.active)
    game.time=game.time+.8
    warder.update(game,tower)
    assert(motion.burst and not motion.landed)
    game.time=game.time+.7
    warder.update(game,tower)
    assert(motion.landed and not motion.ruin.active)
    game.time=game.time+1
    warder.update(game,tower)
    assert(not motion.rig.active and motion.ruin.active and not tower.object.active)
    print("Warder shot, recovery, delayed rupture, landing and rubble passed")
end
do
    frame()
    local board=require("Board")
    local oldProject=s.project
    s.project=function() return .5,.5 end
    local hero=s.hud.Unit0
    local active,x,y=hero.active,hero.x,hero.y
    hero.active,hero.x,hero.y=true,s.hud.w*.5-50,s.hud.h*.5-21
    local saved={}
    for i,u in ipairs(s.bots) do
        saved[i]={u.book,u.hidden,u.level,u.hp}
        u.book,u.hidden,u.level,u.hp={mana=202,last=s.time-1},false,i,u.maxHp*.5
    end
    board.update(s,.016)
    for i,u in ipairs(s.bots) do
        local k="Plate"..i
        local h=s.board
        assert(h[k].active and h[k.."HP"].width==48)
        assert(h[k.."Mana"].active and h[k.."Mana"].width==48 and u.book.mana==202)
        assert(h[k.."Level"].text==tostring(i))
        for j=0,i-1 do
            local other=j==0 and hero or h["Plate"..j]
            assert(math.abs(h[k].y-other.y)>=40)
        end
    end
    s.bots[1].hp,s.bots[2].book.mana,s.bots[2].book.last,s.bots[5].hidden=0,0,s.time,true
    board.update(s,.016)
    assert(not s.board.Plate1.active and not s.board.Plate2Mana.active and not s.board.Plate5.active)
    for i,u in ipairs(s.bots) do
        u.book,u.hidden,u.level,u.hp=table.unpack(saved[i],1,4)
    end
    hero.active,hero.x,hero.y=active,x,y
    s.project=oldProject
end
frame("Space")
frame()
assert(s.locked)
frame("Space")
assert(not s.locked)
frame("B")
for i=1,45 do frame() end
assert(s.recall and s.rig.Guard.visible and s.board.Pick9.active)
frame("S")
assert(not s.recall and s.interrupted and not s.rig.Guard.visible)
frame("B")
s:onMinionStrike(s.bots[8],15)
frame()
assert(not s.recall)
for i=1,10 do frame() end
s.x=s.spawnX+4
frame("B")
for i=1,241 do frame() end
assert(s.arrived and not s.recall and s.x==s.spawnX and s.z==s.spawnZ)
frame("P")
assert(s.shop.open)
frame()
frame("P")
assert(not s.shop.open)
frame("Tab")
assert(s.hud.score)
for i=1,3900 do frame() end
assert(s.time>129)
local core=s.structures[30]
s:onStructureHit(core,9999)
assert(core.hp==core.maxHp)
for _,i in ipairs({16,17,18,27,25,26,30}) do
    local fort=s.structures[i]
    assert(not fort.locked)
    s:onStructureHit(fort,fort.maxHp*20)
    assert(not fort.object.active)
end
assert(s.result=="VICTORY")
local stopped=s.time
frame()
assert(s.board.core==s.structures[30] and not s.board.Pick5.active and not s.board.Tab.active)
for i=1,90 do frame() end
assert(s.time==stopped and s.board.shattered and not s.board.core.object.active)
assert(not core.vault[7].object.active and core.vault[1].object.active)
assert(not s.board.Tab.active and not s.board.paper.active and not s.hud.Kit.object.active)
assert(not s.board.Result.active and not s.board.Event.active and s.board.Pick5.active)
assert(s.board.Pick5Face.texture==require("MatchRefs").ending.FinalWinType)
local draft="forklift,badger,pylon,dart,seer,hedge,kettle,binlid,warden,lollipop"
local pending=false
rm.host={present=function() return true end,receive=function()
    if pending then
        pending=false
        return "playArena",true,draft
    end
end}
s=setmetatable({gameObject=find("camera")},{__index=Arena})
s:onStart()
frame()
assert(s.paused and not s.bots)
pending=true
frame()
assert(s.champion=="pylon" and s.teams[8].heroId=="binlid" and not s.paused)
local labels={"You have slain an enemy!","Double Kill!","Triple Kill!","Quadra Kill!","Pentakill!"}
for i,v in ipairs(s.rivals) do
    s:botMagic(s.bots[1],v,10)
    s:botMagic(s,v,9999)
    assert(v.respawn==require("Combat").deathDelay(s))
    frame()
    assert(s.killChain.count==i and s.board.Pick10Title.text==labels[i])
    assert(s.board.Pick1Face.texture==require("MatchRefs").portraits.pylon)
    assert(s.board.Pick2Face.texture==require("MatchRefs").portraits[v.heroId])
    assert(not s.board.Pick5Face.active)
    assert(s.board.Picker.active and s.kills==i and s.bots[1].assists==i)
end
frame("Tab")
assert(not s.board.Picker.active)
for i=1,115 do frame() end
assert(not s.board.Picker.active)
local function dismiss()
    s.board.call=nil
    s.board.calls=nil
end
for _,i in ipairs({16,1}) do
    dismiss()
    local u=i==16 and s or s.bots[6]
    s:botMagic(u,s.structures[i],s.structures[i].maxHp*20)
    frame()
    assert(s.board.Pick10Title.text==(i==16 and "Enemy turret destroyed!" or "Allied turret destroyed!"))
    assert(s.board.Pick2Face.texture=="319f4102aba0593da5f0ce152953e55e")
end
dismiss()
local dragon=s.jungle.units[7]
s:onJungleDeath(dragon,150,105,s.bots[2])
s:onJungleDeath(dragon,150,105,s.bots[6])
frame()
assert(s.board.Pick10Title.text=="Allies took Severn Drake!")
assert(s.board.Pick2Face.texture=="4e8a3a9e985358259672a1ece2e10788")
local function matchFont(name)
    local meta=assert(io.open("Projects/TNRF/Games/HighStreet/Assets/Match/"..name..".ttf.meta","rb"))
    local id=meta:read("a"):match('"id"%s*:%s*"(%x+)"')
    meta:close()
    return assert(id)
end
assert(s.board.Pick10Title.font==matchFont("Spectral-Bold"))
for i=1,60 do frame() end
assert(s.board.Pick10Title.text=="Enemies took Severn Drake!")
frame("Tab")
assert(s.board.drakeA.text=="1" and s.board.drakeB.text=="1")
assert(s.board.Hint.text=="DRAKES")
local ad=s.attackDamage
for i=2,5 do s:onJungleDeath(dragon,150,105,s.bots[2]) end
frame("Tab")
assert(s.board.drakeA.text=="5" and s.attackDamage==ad+9)
frame()
s:botMagic(s.bots[6],s,99999)
frame()
assert(s.board.Pick10Title.text=="You have been slain!")
assert(s.board.Pick2Face.texture==require("MatchRefs").portraits.pylon)
local wheel,aspect=0,16/9
rm.input.mouseWheel=function() return 0,wheel end
rm.input.pointer=function() return {x=0,y=0,aspect=aspect,down=false} end
for _,ratio in ipairs({16/9,4,8}) do
    aspect=ratio
    wheel=-20
    frame()
    local limit=s.target
    if ratio==8 then assert(limit>17 and limit<27) else assert(limit==27) end
    assert(s.zoom<=limit)
    for _,direction in ipairs({1,-1}) do
        wheel=direction
        for i=1,4 do
            frame()
            assert(s.target>17 and s.target<limit)
        end
        frame()
        assert(s.target==(direction==1 and 17 or limit))
    end
    wheel=2.5
    frame()
    frame()
    assert(s.target==17)
end
print("Match passed",s.time,s.gold)

local report
rm.host.send=function(name,...)
    assert(not report and name=="arenaResult")
    report=table.pack(...)
    return true
end
local tone=0
rm.scene.setDesaturation=function(value) tone=value end
s.hp,s.respawn,s.shield=s.maxHp,0,0
require("Combat").hurt(s,99999)
assert(s.respawn==require("Combat").deathDelay(s))
frame()
assert(tone>0 and tone<1)
for i=1,12 do frame() end
assert(tone==1)
s.respawn=.01
for i=1,16 do frame() end
assert(s.hp>0 and tone==0)
require("Combat").hurt(s,99999)
for i=1,12 do frame() end
assert(tone==1)
s.result="DEFEAT"
for i=1,70 do frame() end
assert(tone==0)
assert(s.board.core==s.structures[15] and not s.board.Tab.active)
assert(s.board.Pick5Face.texture==require("MatchRefs").ending.FinalLossType)
assert(report and report[1]==false and report[2]=="pylon" and report[3]==math.floor(s.time))
assert(report[4]==s.kills and report[7]==s.cs and report[8]==s.teamKills[1])
package.path=package.path..";Projects/TNRF/Scripts/Lua/?.lua"
local client=require("Rejects")
local p={lr={stage="loading"}}
assert(client.result(p,table.unpack(report)))
assert(not client.result(p,table.unpack(report)))
client.command(p,"return",false)
assert(p.lr.tab=="profile" and p.lr.pfView==2 and p.lr.pfMatch==1)
assert(#p.played==1 and p.played[1][1]==6 and not p.played[1][2])
client.close(p)
client.open(p)
assert(p.lr.played==p.played)
for i=1,7 do
    p.lr.stage="loading"
    assert(client.result(p,true,"binlid",125,8,3,9,i,30,14,3,1))
    client.command(p,"return",false)
end
assert(#p.played==6 and p.played[1][4]=="02:05" and p.played[1][6]==7 and p.played[6][6]==2)
print("Frozen final clock, victory, defeat and session history passed")

rm.host=nil
wheel,aspect=0,16/9
for id in pairs(require("Arsenal").info) do
    objects={} -- Each draft loads fresh spawn transforms.
    s=setmetatable({gameObject=find("camera")},{__index=Arena})
    s:onStart()
    require("Board").enter(s,id)
    assert(s.level==1 and s.points==0 and s.abilities.Q.rank==1)
    for _,u in ipairs(s.bots) do assert(u.level==1) end
    for _,k in ipairs({"W","E","R"}) do
        assert(s.abilities[k].rank==0)
        s:cast(k,4,0)
        assert(not s.action and not s.armed)
    end
    local combat=require("Combat")
    combat.gain(s,100)
    s:levelUp("R")
    s:levelUp("Q")
    assert(s.level==2 and s.points==1)
    s:levelUp("W")
    combat.gain(s,450)
    assert(s.level==6 and s.xp==0)
    s:levelUp("E")
    s:levelUp("R")
    s:levelUp("R")
    assert(s.points==2 and s.abilities.R.rank==1)
    assert(s.maxHp==require("Champions")[id].hp and s.attackDamage==require("Champions")[id].ad)
    s.time=16 -- Exercise casts after the fountain opens.
    s.x,s.z,s.cx,s.cz=0,0,0,0
    local v=s.rivals[1]
    v.x,v.z,v.hp,v.maxHp,v.stunned=4,0,10000,10000,999
    frame()
    assert(s.hud.Kit.y==-120 and s.hud.Tip.y==-246)
    assert(s.shop.ui.Kit1.y==-89 and s.shop.ui.Kit6.y==-61)
    assert(s.hud.Kit.texture==require("ShopRefs").kits[id])
    assert(s.motion and s.motion.champion==id,id)
    for _,bot in ipairs(s.bots) do
        assert(bot.motion and bot.motion.champion==bot.heroId,bot.heroId)
    end
    s:cast("Q")
    assert(s.armed=="Q")
    frame()
    for _,k in ipairs({"Q","W","E","R"}) do
        s:cast(k,4,0)
        assert(s.action and s.action.key==k,id..k)
        for i=1,38 do frame() end
        assert(not s.action and s.pose~="cast")
    end
    assert(v.hp<10000,id)
    s:spellCC(v,s,"root",.4)
    s:cast("D",6,0)
    assert(s.pose~="cast")
    s.abilities.Q.cd=0
    s:cast("Q",4,0)
    assert(s.action)
    s:spellCC(v,s,"knockup",.6)
    frame()
    assert(s.airLift>0 and not s.action and s.controlLabel=="AIRBORNE")
    for i=1,20 do frame() end
    assert(s.airLift==0 and not s.controlLabel)
    s.x,s.z,v.x,v.z=0,0,6,0
    s:spellCC(v,s,"pull",.24,3)
    frame()
    assert(s.controlLabel=="PULLED" and s.x>0 and s.x<3)
    for i=1,8 do frame() end
    assert(math.abs(s.x-3)<.001 and not s.reel)
end
print("Ten champion kits passed")

-- A bot should commit to its original aim, even if the player sidesteps.
local bot=s.rivals[1]
bot.heroId,bot.x,bot.z,bot.stunned,bot.target="dart",0,0,nil,s
bot.book,bot.cast,bot.returning=nil,nil,nil
s.x,s.z,s.hp,s.shield=8,0,s.maxHp,0
local function clear() return true end
local book={Q=s.time+1,E=s.time+1,W=s.time+1,R=0,next=0,mana=420}
local T=require("Techniques")
bot.level,s.hp=5,80
assert(not T.bot(s,bot,book,0,clear) and not bot.cast)
bot.level=6
assert(T.bot(s,bot,book,0,clear) and bot.cast.key=="R")
bot.level,bot.cast,s.hp=1,nil,s.maxHp
local function resolveDart()
    for i=1,40 do
        s.time=s.time+1/60
        if bot.cast then s:botSpell(bot,1/60,clear) end
        require("Techniques").update(s,1/60)
    end
end
assert(s:botSpell(bot,0,clear) and bot.cast.key=="Q")
s.z=4
resolveDart()
assert(s.hp==s.maxHp)
s.z,bot.book=0,nil
assert(s:botSpell(bot,0,clear))
s:spellCC(s,bot,"stun",.4)
resolveDart()
assert(s.hp==s.maxHp and not bot.cast)
bot.book=nil
assert(s:botSpell(bot,0,clear))
resolveDart()
assert(s.hp==s.maxHp-180)
print("Bot aim, interrupt and long-range bonus passed")

-- The font must be catalogued before the draft labels become an announcement.
local scene=assert(io.open("Projects/TNRF/Games/HighStreet/Scenes/HighStreet.rmscene","rb"))
local sceneText=scene:read("a")
scene:close()
assert(sceneText:match('"name"%s*:%s*"Pick10Title".-"font"%s*:%s*"(%x+)"')==matchFont("Spectral-Bold"))
assert(sceneText:match('"name"%s*:%s*"GuildRec".-"font"%s*:%s*"(%x+)"')==matchFont("Cinzel-Bold"))
assert(sceneText:match('"name"%s*:%s*"HpLabel".-"font"%s*:%s*"(%x+)"')==matchFont("SourceSans3-Semibold"))

objects={}
s=setmetatable({gameObject=find("camera")},{__index=Arena})
s:onStart()
frame("Enter")
frame()
local rival=s.rivals[1]
assert(rival.hidden and not s.board["Bot"..rival.botIndex].active)
assert(not s.board["Plate"..rival.botIndex.."Dot"].active)
require("Combat").command(s,rival.x,rival.z,rival,false)
assert(not s.focus)
-- The mock rotation is identity. Aim below the horizon for a finite ground hit.
rm.input.pointer=function() return {x=.15,y=-.65,aspect=16/9,down=false} end
frame("V")
frame("Q")
assert(s.armed=="Q" and s.abilities.Q.cd==0 and s.rig.Blast.visible)
frame("S")
assert(not s.armed and s.abilities.Q.cd==0)
frame("Q")
frame()
assert(s.abilities.Q.cd>0 and s.action)
frame("Num8")
assert(s.sweepUntil>s.time)
print("Font preload, hidden targets, cast cancellation and sweep input passed")

local shell=require("Worktop")
local desktop=require("AfterHours")
rm.screen={template=function(file)
    local f=assert(io.open("Projects/TNRF/Interfaces/"..file,"rb"))
    local data=f:read("a")
    f:close()
    return data
end}
require("DeskView").load()
local rendered
local draw=shell.draw
shell.draw=function(_,pc) rendered=client.draw(pc) end
rm.input.wasGamepadPressed=noop
for _,finish in ipairs({true,false}) do
    local pc={clock=0,room=1,lr={stage="loading",queue=2,feature=1},matchDisplay={live=true,started=true,ready=true},
        order={12,13},services={},page=13,pins={},simple=true,windows={[12]={open=true,min=true},[13]={open=true}}}
    for i=1,11 do pc.windows[i]={} end
    local send=finish
    local stopped=false
    rm.guest={running=function() return true end,focus=noop,stop=function() stopped=true end,receive=function()
        if send then send=false return "arenaResult",table.unpack(report) end
    end}
    if finish then
        pc.system=true
        local system=require("Luma")
        local drive=system.drive
        system.drive=function() return true end
        desktop.idle({pc=pc},{},.016)
        system.drive,pc.system=drive,nil
        assert(send)
    end
    key=finish and "Enter" or "Backspace"
    desktop.update({pc=pc},.016,{})
    assert(stopped and not pc.matchDisplay and pc.page==12)
    if finish then
        assert(rendered:find("DEFEAT") and rendered:find("Latest") and rendered:find("Team kills") and rendered:find("Volt"))
    else
        assert(pc.lr.tab=="home" and not pc.played)
    end
end
shell.draw=draw
print("Desktop return, history markup and early exit passed")
