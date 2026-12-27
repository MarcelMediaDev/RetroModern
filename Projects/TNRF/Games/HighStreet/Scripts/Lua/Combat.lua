-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Combat.lua
--  Description: Resolve champion orders, abilities and combat against lane and jungle opponents.
-- =====================================================================================================================

local Waves=require("Waves")
local Impact=require("Impact")
local Gear=require("Gear")
local Jungle=require("Jungle")
local roster=require("Champions")
local cooldowns=require("Definitions.Abilities")
local Combat={walkSpeed=6,contactTolerance=.35}
function Combat.deathDelay(s)
    if not s.bots then return 6 end
    -- Preserve the opening, then add one extra second per two minutes.
    local minutes=s.time/60
    return math.min(50,6+math.floor(minutes+math.max(0,minutes-10)*.5))
end
local gold={Melee=21,Ranged=14,Siege=60}
local experience={Melee=9,Ranged=6,Siege=16}
local keys={"Q","W","E","R","D","F"}
local function distance(a,b)
    return math.sqrt((a.x-b.x)^2+(a.z-b.z)^2)
end

local function spell(name,desc,duration,cost)
    return {name=name,desc=desc,duration=duration,cost=cost,rank=1,cd=0}
end

local function dummy(x,z)
    return {x=x,z=z,homeX=x,homeZ=z,hp=550,maxHp=550,respawn=0,attack=0,flash=0,cd=.8,burn=0}
end

function Combat.start(s)
    s.itemReady,s.lanternUntil,s.bowStacks={},0,0
    s.cs,s.chase,s.hitPause=0,0,0
    s.time,s.kills,s.deaths,s.xp,s.points,s.gold,s.level=0,0,0,0,0,500,6
    s.maxHp,s.hp,s.maxMana,s.mana=roster.binlid.hp,roster.binlid.hp,420,420
    s.respawn,s.shield,s.shieldTime,s.flash,s.swing=0,0,0,0,0
    s.attackDamage,s.attackRange,s.attackPeriod=84,3.2,1.47
    s.stacks,s.levelPulse=0,0
    s.yaw,s.facing,s.pose,s.phase=-math.pi/2,-math.pi/2,"idle",0
    s.spawnX,s.spawnZ=s.x,s.z
    s.cursor,s.damage="move",{}
    s.enemies={dummy(-66,4),dummy(-51,0),dummy(-17,13)}
    s.champion=nil
    s.abilities={
        D=spell("Flash","Blink up to 6m towards the cursor.",cooldowns.D,0),
        F=spell("Ignite","Burn a target within 9m for 150 damage over 3 seconds.",cooldowns.F,0)
    }
    Combat.select(s,"binlid")
end

local costs={Q=45,W=60,E=40,R=100}
Combat.costs=costs

local function duration(key,rank)
    return cooldowns[key]*.9^math.max(0,rank-1)
end

-- One point per level, with the same gates as manual upgrades.
local build="QWEQQRQWQWRWWEEREE"
function Combat.rank(u,key)
    if u.abilities then return u.abilities[key].rank end
    local rank=0
    for i=1,u.level or 1 do
        if build:sub(i,i)==key then rank=rank+1 end
    end
    return rank
end
function Combat.botCooldown(u,key)
    return duration(key,Combat.rank(u,key))
end
-- Each rank adds a fifth of the first rank's damage. Ultimates add 35% per rank.
function Combat.rankScale(u,key)
    if not costs[key] then return 1 end
    return 1+(key=="R" and .35 or .2)*(math.max(1,Combat.rank(u,key))-1)
end
function Combat.manaCost(u,key)
    if key=="R" then return costs.R end
    return costs[key]+10*(math.max(1,Combat.rank(u,key))-1)
end

-- League's per-level growth curve. Level 18 has received exactly 17 increments.
local function curve(level)
    local n=level-1
    return n*(.7025+.0175*n)
end
local function champion(u)
    local id=u.heroId or u.champion
    return id and roster[id]
end
function Combat.resist(u,magic)
    local c=champion(u)
    if not c then return 0 end
    local growth=curve(u.level or 1)
    if magic then return c.mr+c.mrLevel*growth end
    return c.armor+c.armorLevel*growth
end
-- Only champions carry resists. True damage and other targets take the full amount.
function Combat.mitigate(u,amount,kind)
    if kind=="true" or amount<=0 then return amount end
    local r=Combat.resist(u,kind=="magic")
    if r<=0 then return amount end
    return math.max(1,math.floor(amount*100/(100+r)+.5))
end
function Combat.spellType(u)
    local c=champion(u)
    return c and c.magic and "magic" or "physical"
end
function Combat.select(s,id)
    local c=roster[id]
    if not c or s.pose=="cast" or s.hp<=0 then return false end
    if id==s.champion then return true end
    local old=roster[s.champion or "binlid"]
    s.champion,s.championName=id,c.name
    s.maxHp=s.maxHp+c.hp-old.hp
    s.hp=math.min(s.maxHp,math.max(1,s.hp+c.hp-old.hp))
    s.attackDamage=s.attackDamage+c.ad-old.ad
    s.attackRange=c.reach
    s.attackPeriod=math.max(.72,s.attackPeriod+c.period-old.period)
    for key,cost in pairs(costs) do
        local spec=c[key]
        local a=s.abilities[key] or spell(spec[1],spec[2],cooldowns[key],cost)
        a.name,a.desc=spec[1],spec[2]
        s.abilities[key]=a
    end
    s.stacks=0
    return true
end

-- Standalone training dummies still expose the full kit. A drafted match
-- starts with Q learned and one spendable point for each later level.
function Combat.beginMatch(s)
    s.level,s.points,s.xp,s.xpFraction=1,0,0,0
    s.maxHp,s.hp,s.attackDamage=s.maxHp-125,s.hp-125,s.attackDamage-12
    for key in pairs(costs) do s.abilities[key].rank=key=="Q" and 1 or 0 end
end

function Combat.unlock(s,key)
    local a=s.abilities[key]
    if not a or not costs[key] or a.rank>=(key=="R" and 3 or 5) then return end
    if not s.teams then return 1 end
    return key=="R" and 6+5*a.rank or 1+2*a.rank
end

function Combat.levelUp(s,key)
    local a=s.abilities[key]
    local unlock=Combat.unlock(s,key)
    if s.points<=0 or not unlock or s.level<unlock then return end
    s.points=s.points-1
    a.rank=a.rank+1
    a.duration=duration(key,a.rank)
    a.cost=Combat.manaCost(s,key)
end

local function popup(s,unit,amount,kind)
    s.damage[#s.damage+1]={x=unit.x,z=unit.z,time=0,amount=amount,kind=kind}
end

function Combat.xpNeeded(s)
    return (s.teams or s.bot) and 100+5*(s.level-1) or 100
end
local function gain(s,amount)
    if s.level>=18 then return end
    s.xp=(s.xp or 0)+amount
    local c=champion(s) or roster.binlid
    while s.level<18 and s.xp>=Combat.xpNeeded(s) do
        s.xp,s.level=s.xp-Combat.xpNeeded(s),s.level+1
        local old,new=curve(s.level-1),curve(s.level)
        local function step(perLevel) return math.floor(perLevel*new+.5)-math.floor(perLevel*old+.5) end
        local health,damage,mana=step(c.hpLevel),step(c.adLevel),step(30)
        -- Attack speed grows 2.5% per level on the same curve.
        local haste=(1+.025*old)/(1+.025*new)
        if s.bot then
            s.damage,s.period=s.damage+damage,s.period*haste
            s.maxMana=(s.maxMana or 420)+mana
        else
            s.attackDamage,s.attackPeriod=s.attackDamage+damage,s.attackPeriod*haste
            s.maxMana,s.mana=s.maxMana+mana,s.mana+mana
            s.points,s.levelPulse=s.points+1,1
        end
        s.maxHp=s.maxHp+health
        if s.hp>0 then s.hp=s.hp+health end
        if s.level==18 then s.xp,s.xpFraction=0,0 end
    end
end
Combat.gain=gain

function Combat.lastHit(actor,u)
    local coins=gold[u.role]
    actor.cs,actor.gold=actor.cs+1,actor.gold+coins
    return coins
end

local function eligible(actor,u)
    return actor.team~=u.team and actor.hp>0 and actor.level<18 and distance(actor,u)<=18
end

local function waveXP(s,u)
    local value=experience[u.role]
    if not value then return 0 end
    if not s.teams then
        if u.team~=2 or not eligible(s,u) then return 0 end
        gain(s,value)
        return value
    end
    local n=0
    for _,actor in ipairs(s.teams) do
        if eligible(actor,u) then n=n+1 end
    end
    if n==0 then return 0 end
    -- Sixtieths divide exactly for every possible party size from one to five.
    local share=value*60//n
    local personal=0
    for _,actor in ipairs(s.teams) do
        if eligible(actor,u) then
            local total=(actor.xpFraction or 0)+share
            actor.xpFraction=total%60
            gain(actor,total//60)
            if actor==s then personal=total//60 end
        end
    end
    return personal
end

function Combat.harvest(s,u,last)
    if s.focus==u then
        s.focus=nil
        -- An ally got there first. Release the windup without spending the next attack.
        if s.pose=="attack" and s.phase<.45 then
            s.pose,s.phase="idle",0
        end
        if not s.attackMove then s.next=#s.route+1 end
    end
    if s.hover==u then s.hover=nil end
    if s.pending and s.pending.enemy==u then s.pending=nil end
    local xp=waveXP(s,u)
    if u.team~=2 then return 0,0 end
    local coins=0
    if last then
        coins=Combat.lastHit(s,u)
        if s.pose=="attack" and s.contact==u then
            s.hitPause=(s.heavy or u.role=="Siege") and .072 or .052
        end
    end
    return coins,xp
end

local function hit(s,e,amount,kind,damageType)
    if e.ward then s:wardHit(s,e) return end
    if e.hp<=0 then return end
    if e.bot then
        s:onRivalHit(e,Combat.mitigate(e,amount,kind=="burn" and "true" or damageType),kind)
        return
    end
    if e.structure then
        if e.team==2 and s.contact==e then s:onStructureHit(e,amount) end
        return
    end
    if e.neutral then
        if s.onPlayerHit then s:onPlayerHit(e,amount,kind) end
        Jungle.damage(s,e,amount)
        if e.hp<=0 then
            e.burn=0
            if s.focus==e then s.focus=nil end
        end
        return
    end
    if e.slot then
        if e.team~=2 then return end
        if s.onPlayerHit then s:onPlayerHit(e,amount,kind) end
        Waves.damage(s,e,amount)
        return
    end
    e.hp=math.max(0,e.hp-amount)
    e.flash=.13
    popup(s,e,amount,kind or "hit")
    if e.hp>0 then return end
    e.respawn,e.burn,e.attack=10,0,0
    if s.focus==e then s.focus=nil end
    s.kills,s.gold=s.kills+1,s.gold+75
    -- Ignite can award a kill during the respawn countdown.
    if s.hp>0 then
        local heal=math.min(s.maxHp-s.hp,90)
        s.hp=s.hp+heal
        if heal>=1 then popup(s,s,math.floor(heal),"heal") end
    end
    gain(s,50)
end

Combat.itemHit=hit
function Combat.spellHit(s,e,amount,kind)
    if amount>0 and e.hp>0 then Gear.spell(s,e) end
    hit(s,e,amount,kind,Combat.spellType(s))
end
local function pose(s,action)
    if action~=s.pose then s.pose,s.phase=action,0 end
end

function Combat.stop(s)
    s.next=#s.route+1
    s.focus,s.attackMove,s.armed=nil,false,nil
    s.attackX,s.guard,s.lost=nil,nil,nil
    s.pending,s.hitPause,s.buffered=nil,0,nil
    s.cancelFollow=s.pose=="cast"
    if s.pose=="attack" then pose(s,"idle") end
end

function Combat.command(s,x,z,enemy,aggressive)
    if enemy and enemy.hidden then return end
    if s.hp<=0 then return end
    if enemy and s.focus==enemy and s.pose=="attack" then s.guard=nil return end
    Combat.stop(s)
    -- A buffered order must be routed from the end of the dash, otherwise
    -- its first segment can clip the corner of a wall beside the landing.
    if s.pose=="cast" then
        s.pending={x=x,z=z,enemy=enemy,aggressive=aggressive}
        return
    end
    s.focus,s.attackMove=enemy,aggressive
    if enemy then
        x,z=enemy.x,enemy.z
        s.chase,s.goalX,s.goalZ=.22,x,z
    end
    local tx,tz=s:path(x,z)
    if aggressive then s.attackX,s.attackZ=tx,tz end
    s.marker={x=tx,z=tz,kind=(enemy or aggressive) and "attack" or "move",time=0}
end

-- Iterate live opponents without allocating a merged list each frame.
local function nextEnemy(s,i)
    local units=s.drill and s.drill.units
    if units then
        while i<#units do
            i=i+1
            local e=units[i]
            if e.team==2 and e.hp>0 then return i,e end
        end
    end
    local index=i+1-(units and #units or 0)
    local post=s.enemies[index]
    if post then return i+1,post end
    local monsters=s.jungle and s.jungle.units
    if monsters then
        for n=index-#s.enemies,#monsters do
            if monsters[n].hp>0 then return n+#s.enemies+(units and #units or 0),monsters[n] end
        end
    end
    if s.rivals then
        local offset=#s.enemies+(monsters and #monsters or 0)+(units and #units or 0)
        for n=math.max(1,i+1-offset),#s.rivals do
            local rival=s.rivals[n]
            if rival.hp>0 and rival.team~=1 then return n+offset,rival end
        end
    end
end

local function acquire(s,x,z,r,passive,exclude)
    local best
    for _,e in nextEnemy,s,0 do
        local d=math.sqrt((x-e.x)^2+(z-e.z)^2)
        if e~=exclude and not e.hidden and e.hp>0 and not (passive and e.neutral and not e.alert)
            and d<r and s:visible(e.x,e.z) then best,r=e,d end
    end
    return best
end

local function heal(s,n)
    local amount=math.min(n,s.maxHp-s.hp)
    s.hp=s.hp+amount
    if amount>=1 then popup(s,s,math.floor(amount),"heal") end
end

local function protect(s,n)
    s.shield,s.shieldTime=math.max(s.shield,n),3
end

local function shorten(s,k,n)
    local a=s.abilities[k]
    a.cd=math.max(0,a.cd-n)
end

local function burn(e,ticks)
    if e.hp>0 and (e.burn or 0)<ticks then e.burn,e.tick=ticks,.5 end
end

local function face(s,x,z)
    if math.abs(x-s.x)+math.abs(z-s.z)>.001 then
        s.facing=math.atan(s.x-x,s.z-z)
    end
end

-- Clicking an aimed ability arms the next world click. Keys quick-cast.
function Combat.cast(s,key,x,z)
    local a=s.abilities[key]
    if not a or a.rank==0 or a.cd>0 or s.mana<a.cost or s.hp<=0 then return end
    if s.pose=="cast" then
        -- One late spell order. Recheck costs, CC and landing from the new position.
        if s.teams and s.castDuration*(1-s.phase)<=.14 and (x or key=="W" or key=="R") then
            s.buffered={key=key,x=x,z=z}
        end
        return
    end
    if (s.stunned or 0)>s.time or key=="D" and (s.pinned or 0)>s.time then return end
    -- The standalone practice drill has no match teams or spell simulation.
    if s.teams and s.technique and costs[key] then
        s:technique(key,x,z)
        return
    end
    if key=="R" or key=="W" then x,z=s.x,s.z
    elseif not x then s.armed=key return end
    local victim
    if key=="Q" or key=="F" then
        victim=s.hover or acquire(s,x,z,2.8)
        if not victim or victim.hidden or victim.ward or victim.structure or victim.hp<=0 or distance(s,victim)>(key=="Q" and 10 or 9)
            or not s:visible(victim.x,victim.z) then return end
        x,z=victim.x,victim.z
    elseif key=="D" or key=="E" then
        x,z=s:landing(x,z,key=="D" and 6 or roster[s.champion or "binlid"].E[4])
        if x==s.x and z==s.z then return end
    end
    Combat.stop(s)
    a.cd,s.mana=a.duration,s.mana-a.cost
    s.spell,s.victim,s.castX,s.castZ=key,victim,x,z
    s.castFromX,s.castFromZ=s.x,s.z
    s.castDuration=key=="E" and .27 or key=="R" and .7 or key=="D" and .12 or .42
    if key=="Q" and s.attackRange>5 and s.impacts then
        Impact.shot(s,s.x,s.z,x,z,1,"Siege",s.castDuration*.4,victim,nil,s.champion)
    end
    s.marker={x=x or s.x,z=z or s.z,kind="cast",time=0}
    if x and key~="W" and key~="R" then face(s,x,z) end
    pose(s,"cast")
    local id=s.champion or "binlid"
    if key=="W" then
        local w=roster[id].W
        protect(s,w[3])
        if id=="badger" or id=="lollipop" then heal(s,w[4])
        elseif id=="seer" then heal(s,w[4]*s.stacks) s.stacks=0
        elseif id=="hedge" or id=="dart" then s.stacks=2
        elseif id=="pylon" then shorten(s,"Q",w[4])
        elseif id=="kettle" then s.mana=math.min(s.maxMana,s.mana+w[4])
        elseif id=="warden" then s.swing=0 end
    end
    if key=="D" then s.x,s.z=x,z end
    if key=="E" then
        s.dashHits=0
        if id=="warden" then s.swing=0
        elseif id=="dart" then shorten(s,"Q",1)
        elseif id=="seer" then shorten(s,"W",2)
        elseif id=="lollipop" and s.shield>0 then s.shieldTime=s.shieldTime+2 end
        for _,e in nextEnemy,s,0 do e.dashed=false end
    end
end

-- A charged hit costs the same number of swings for both human and AI pilots.
-- The player stores remaining seconds while bot books store match timestamps.
function Combat.passive(s,u,v,b)
    if not (v==s or v.bot or v.neutral) then return 50 end
    local id=u.heroId or u.champion
    if id=="forklift" then
        if b then b.shield,b.expires=math.max(b.shield,32),s.time+3 else protect(u,32) end
        return 30
    elseif id=="hedge" and v.neutral then
        u.hp=math.min(u.maxHp,u.hp+22)
        return 85
    elseif id=="badger" and u.hp<u.maxHp*.5 then
        u.hp=math.min(u.maxHp,u.hp+36)
        return 30
    elseif id=="kettle" then
        return ((v.burn or 0)>0 or (v.scaldEnd or 0)>s.time) and 78 or 30
    elseif id=="pylon" then
        if b then b.Q=math.max(0,b.Q-1) else shorten(u,"Q",1) end
        return 30
    elseif id=="warden" then
        return v.hp<v.maxHp*.35 and 80 or 30
    elseif id=="dart" then
        return distance(u,v)>=7 and 70 or 30
    elseif id=="lollipop" then
        if b then
            if b.shield>0 then b.expires=b.expires+1.5 end
        elseif u.shield>0 then u.shieldTime=u.shieldTime+1.5 end
        return 35
    elseif id=="seer" then
        if b then b.mana=math.min(u.maxMana or 420,b.mana+28) else u.mana=math.min(u.maxMana,u.mana+28) end
        return 35
    end
    return 50
end

local function strike(s,e,id,q)
    local amount=q[3]
    if id=="badger" then amount=amount+math.min(q[4],math.floor((e.maxHp-e.hp)*.1))
    elseif id=="warden" and s.stacks==2 then amount=amount+q[4]
    elseif id=="dart" and distance(s,e)>=7 then amount=amount+q[4] end
    hit(s,e,amount,"crit")
    if id=="binlid" and not e.neutral and e.hp>0 and distance(s,e)>2.4 then
        e.x,e.z=s:landing(e.x,e.z,2.4)
    elseif id=="forklift" then
        for _,other in nextEnemy,s,0 do
            if other~=e and distance(e,other)<=3 then hit(s,other,q[4]) end
        end
    elseif id=="pylon" then
        local arc=acquire(s,e.x,e.z,5,false,e)
        if arc then
            if s.impacts then Impact.shot(s,e.x,e.z,arc.x,arc.z,1,"Ranged",.12,arc,nil,s.champion) end
            hit(s,arc,q[4])
        end
    elseif id=="hedge" and e.neutral then heal(s,q[4])
    elseif id=="seer" and e.hp<=0 then s.mana=math.min(s.maxMana,s.mana+q[4])
    elseif id=="kettle" then burn(e,3)
    elseif id=="lollipop" then protect(s,q[4]) end
end

local function sweep(s,id,r)
    if s.onSlam then s:onSlam() end
    local count,closest,range=0,nil,math.huge
    for _,enemy in nextEnemy,s,0 do
        local d=distance(s,enemy)
        if enemy.hp>0 and d<=7.5 then
            count=count+1
            if d<range then closest,range=enemy,d end
        end
    end
    for _,enemy in nextEnemy,s,0 do
        if enemy.hp>0 and distance(s,enemy)<=7.5 then
            local bonus=0
            if id=="seer" then bonus=s.stacks*r[4]
            elseif (id=="dart" and count==1) or (id=="warden" and enemy==closest)
                or (id=="hedge" and enemy.hp<enemy.maxHp*.5)
                or (id=="kettle" and (enemy.burn or 0)>0) then bonus=r[4] end
            hit(s,enemy,r[3]+bonus,"crit")
        end
    end
    if id=="pylon" then s.abilities.Q.cd=0
    elseif id=="forklift" then protect(s,r[4])
    elseif id=="badger" then heal(s,math.min(count,4)*r[4])
    elseif id=="seer" then s.stacks=0
    elseif id=="lollipop" then heal(s,r[4]) s.mana=math.min(s.maxMana,s.mana+50) end
end

local function casting(s,dt)
    local id=s.champion or "binlid"
    local c=roster[id]
    local old=s.phase
    s.phase=math.min(1,old+dt/s.castDuration)
    local e=s.victim
    if s.action then
        s:releaseAction(s,s.action,s.phase)
        if s.pose~="cast" then return end
    elseif s.spell=="E" then
        local u=s.phase*(2-s.phase)
        s.x=s.castFromX+(s.castX-s.castFromX)*u
        s.z=s.castFromZ+(s.castZ-s.castFromZ)*u
        for _,enemy in nextEnemy,s,0 do
            if not enemy.dashed and distance(s,enemy)<2.8 then
                enemy.dashed=true
                s.dashHits=(s.dashHits or 0)+1
                hit(s,enemy,c.E[3]*(id=="hedge" and enemy.neutral and 2 or 1))
                if id=="kettle" then burn(enemy,2)
                elseif id=="badger" then s.stacks=2
                elseif id=="forklift" and s.dashHits<=3 then protect(s,s.dashHits*35)
                elseif id=="pylon" and s.dashHits<=3 then s.mana=math.min(s.maxMana,s.mana+10) end
            end
        end
    elseif old<.4 and s.phase>=.4 then
        if s.spell=="Q" and e and e.hp>0 then
            strike(s,e,id,c.Q)
        elseif s.spell=="R" then
            sweep(s,id,c.R)
        elseif s.spell=="F" and e and e.hp>0 then
            burn(e,6)
        end
    end
    if s.phase>=1 then
        s.action=nil
        pose(s,"idle")
        local pending,buffered=s.pending,s.buffered
        s.buffered=nil
        if buffered then
            s.victim,s.spell=nil,nil
            Combat.cast(s,buffered.key,buffered.x,buffered.z)
            if s.pose=="cast" then return end
        end
        if pending then
            if not pending.enemy or pending.enemy.hp>0 then
                Combat.command(s,pending.x,pending.z,pending.enemy,pending.aggressive)
            end
        elseif e and e.hp>0 and not s.cancelFollow then
            Combat.command(s,e.x,e.z,e,false)
        end
        s.pending=nil
        s.victim,s.spell=nil,nil
    end
end

function Combat.hurt(s,amount)
    if s.hp<=0 then return end
    Gear.guard(s,amount)
    s.flash=.12
    local d=math.max(0,amount-s.shield)
    s.shield=math.max(0,s.shield-amount)
    s.hp=math.max(0,s.hp-d)
    if d>0 then popup(s,s,d,"hurt") end
    if s.hp==0 then
        if s.impacts and s.impacts.Beacon then Impact.hit(s,s.x,s.z,1,"hero") end
        s.action=nil
        Combat.stop(s)
        s.stacks,s.bowStacks,s.lanternUntil=0,0,0
        local delay=Combat.deathDelay(s)
        s.respawn,s.deaths,s.victim,s.spell=delay,s.deaths+1,nil,nil
        pose(s,"death")
    end
end

local function opponents(s,dt)
    if s.rivals then
        for _,u in ipairs(s.rivals) do
            if u.hp>0 and (u.burn or 0)>0 then
                u.tick=u.tick-dt
                if u.tick<=0 then
                    u.burn,u.tick=u.burn-1,u.tick+.5
                    hit(s,u,25,"burn")
                end
            end
        end
    end
    if s.jungle then
        for _,u in ipairs(s.jungle.units) do
            if u.hp>0 and (u.burn or 0)>0 then
                u.tick=u.tick-dt
                if u.tick<=0 then
                    u.burn,u.tick=u.burn-1,u.tick+.5
                    hit(s,u,25,"burn")
                end
            end
        end
    end
    if s.drill then
        for _,u in ipairs(s.drill.units) do
            if u.team==2 and u.hp>0 and (u.burn or 0)>0 then
                u.tick=u.tick-dt
                if u.tick<=0 then
                    u.burn,u.tick=u.burn-1,u.tick+.5
                    hit(s,u,25,"burn")
                end
            end
        end
    end
    for _,e in ipairs(s.enemies) do
        e.attack=math.max(0,e.attack-dt/.45)
        e.flash=math.max(0,e.flash-dt)
        if e.hp==0 then
            e.respawn=math.max(0,e.respawn-dt)
            if e.respawn==0 then e.x,e.z,e.hp,e.cd=e.homeX,e.homeZ,e.maxHp,.8 end
        else
            if e.burn>0 then
                e.tick=e.tick-dt
                if e.tick<=0 then
                    e.burn,e.tick=e.burn-1,e.tick+.5
                    hit(s,e,25)
                end
            end
            if e.hp>0 and s.hp>0 and distance(s,e)<5 and s:visible(e.x,e.z) then
                e.cd=e.cd-dt
                if e.cd<=0 then
                    e.cd,e.attack,s.flash=1.35,1,.12
                    Combat.hurt(s,86)
                end
            else e.cd=.8 end
        end
    end
end

local function inReach(s,target,tolerance)
    -- A monster's radius animates with its warning circle. Use physical size instead.
    local radius=target.structure and target.radius or target.neutral and (target.scale or 1)*.86 or 0
    return distance(s,target)<=s.attackRange+tolerance+radius and
        (target.structure or s:visible(target.x,target.z))
end

function Combat.step(s,dt)
    s.time=s.time+dt
    if s.focus and s.focus.hidden then
        -- Walk on to where the target vanished and resume if it reappears on the way.
        local lost=s.focus
        Combat.stop(s)
        if s.pose~="cast" then
            s.lost=lost
            s:path(lost.x,lost.z)
        end
    end
    if s.lost and (s.lost.hp<=0 or not s.route[s.next]) then s.lost=nil end
    if s.lost and not s.lost.hidden then s.focus,s.lost,s.chase=s.lost,nil,0 end
    s.levelPulse=math.max(0,s.levelPulse-dt)
    local basicStep=Gear.has(s,22) and dt*1.08 or dt
    for i,k in ipairs(keys) do
        local a=s.abilities[k]
        a.duration=duration(k,a.rank)
        a.cd=math.max(0,a.cd-(i<=3 and basicStep or dt))
    end
    for i=#s.damage,1,-1 do
        local d=s.damage[i]
        d.time=d.time+dt
        if d.time>=1 then table.remove(s.damage,i) end
    end
    if s.marker then
        s.marker.time=s.marker.time+dt
        if s.marker.time>.5 then s.marker=nil end
    end
    s.flash,s.swing=math.max(0,s.flash-dt),math.max(0,s.swing-dt)
    s.shieldTime=math.max(0,s.shieldTime-dt)
    if s.shieldTime==0 then s.shield=0 end
    opponents(s,dt)
    local missiles=s.missiles
    if missiles then
        for i=#missiles,1,-1 do
            local m=missiles[i]
            m.time=m.time-dt
            if m.time<=0 then
                table.remove(missiles,i)
                local e=m.target
                if e.hp>0 then
                    local before=e.hp
                    s.contact=e
                    hit(s,e,m.amount,m.kind)
                    s.contact=nil
                    Gear.drain(s,e,before-e.hp)
                end
            end
        end
    end
    if s.hp<=0 then
        s.phase=math.min(1,s.phase+dt/.75)
        s.respawn=math.max(0,s.respawn-dt)
        if s.respawn==0 then
            s.x,s.z,s.hp,s.mana=s.spawnX,s.spawnZ,s.maxHp,s.maxMana
            s.cx,s.cz=s.x,s.z
            pose(s,"idle")
        end
        return
    end
    local home=(s.x-s.spawnX)^2+(s.z-s.spawnZ)^2<=4.15^2
    s.hp=math.min(s.maxHp,s.hp+dt*(home and 240 or 3))
    s.mana=math.min(s.maxMana,s.mana+dt*(home and 160 or 8))
    if (s.stunned or 0)>s.time then return end
    if s.pose=="cast" then casting(s,dt) return end
    if s.pose=="attack" then
        local old=s.phase
        if s.hitPause>0 then
            -- Use the part of this frame left after the pose hold for recovery.
            local held=math.min(dt,s.hitPause)
            s.hitPause=s.hitPause-held
            dt=dt-held
            if dt<=0 then return end
        end
        -- The swing stretches with the attack interval, as slower attackers wind up slower.
        local length=.61*s.attackPeriod
        s.phase=old+dt/length
        -- Ranged champions release their shot early in the swing. Melee contact lands later.
        local ranged=s.attackRange>5
        local release=ranged and .22 or .45
        if old<release and s.phase>=release then
            s.swing=s.attackPeriod-length*s.phase
            if s.focus and s.focus.hp>0 and inReach(s,s.focus,Combat.contactTolerance) then
                -- Passives charge only on a committed attack, never from cancelled swings.
                if not s.focus.ward then s.stacks=(s.stacks+1)%3 end
                local heavy=not s.focus.ward and s.stacks==0
                s.revealedUntil=s.time+1.5
                local target=s.focus
                local bonus=heavy and Combat.passive(s,s,target) or 0
                local amount,kind=s.attackDamage+bonus+Gear.attack(s,target),heavy and "crit" or "hit"
                if ranged then
                    -- A released shot homes in and deals its damage on arrival, even if the attacker moves on.
                    local travel=math.max(.08,distance(s,target)/38)
                    if s.impacts then Impact.shot(s,s.x,s.z,target.x,target.z,1,"Ranged",travel,target,nil,s.champion) end
                    s.missiles=s.missiles or {}
                    s.missiles[#s.missiles+1]={target=target,time=travel,amount=amount,kind=kind}
                else
                    -- Hold the weapon at contact, including on frames that overshoot the strike.
                    -- Only the attack pose pauses. Orders, wave AI and cooldowns keep running.
                    s.phase=.45
                    s.hitPause=heavy and .042 or .018
                    s.contact=target
                    local before=target.hp
                    hit(s,target,amount,kind)
                    Gear.drain(s,target,before-target.hp)
                    s.contact=nil
                end
            end
        end
        if s.phase<1 then return end
        pose(s,"idle")
    end
    if s.attackMove and not s.focus then
        s.focus,s.guard=acquire(s,s.x,s.z,s.attackRange,true),nil
        if s.focus then
            s.chase,s.next=0,#s.route+1
        elseif not s.route[s.next] then
            -- Resume the march after a kill or a dropped chase, then end the order on arrival.
            if s.attackX and (s.x-s.attackX)^2+(s.z-s.attackZ)^2>.25 then
                s.attackX,s.attackZ=s:path(s.attackX,s.attackZ)
            end
            if not s.route[s.next] then s.attackMove,s.attackX=false,nil end
        end
    end
    -- An idle champion attacks whatever enters its reach, without chasing.
    if not s.focus and not s.attackMove and not s.route[s.next] and not s.recall then
        local e=acquire(s,s.x,s.z,s.attackRange+.5,true)
        if e and inReach(s,e,0) then s.focus,s.guard=e,true end
    end
    if s.focus and (s.focus.slot or s.focus.neutral or s.focus.structure or s.focus.bot) then
        local target=s.focus
        s.chase=math.max(0,s.chase-dt)
        if target.hp<=0 then s.focus=nil
        elseif s.guard and not inReach(s,target,Combat.contactTolerance) then
            s.focus=nil
        elseif s.attackMove and distance(s,target)>s.attackRange+4 then
            s.focus=nil
            if s.attackX then s:path(s.attackX,s.attackZ) end
        elseif not s.guard and s.chase==0 and not inReach(s,target,0) and
            (not s.route[s.next] or (target.x-s.goalX)^2+(target.z-s.goalZ)^2>1) then
            s.chase,s.goalX,s.goalZ=.24,target.x,target.z
            s:path(target.x,target.z)
        end
    end
    if s.focus and inReach(s,s.focus,0) then
        face(s,s.focus.x,s.focus.z)
        s.next=#s.route+1
        if s.swing<=0 then
            s.heavy=s.stacks==2
            pose(s,"attack")
            return
        end
    elseif s.route[s.next] and (s.pinned or 0)<=s.time then
        pose(s,"run")
        s:walk(dt*Gear.walkRate(s,s))
        s.phase=(s.phase+dt/.77)%1
        return
    end
    pose(s,"idle")
    s.phase=(s.phase+dt/2.2)%1
end

return Combat
