-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Match.lua
--  Description: Run the High Street teams, economy, defensive line and end of match.
-- =====================================================================================================================

local Sound=require("Sound")
local Combat=require("Combat")
local Gear=require("Gear")
local Jungle=require("Jungle")
local Spells=require("BotSpells")
local Waves=require("Waves")
local Impact=require("Impact")
local Warder=require("Warder")
local Vault=require("Vault")
local Hud=require("Hud")
local Shop=require("Shop")
local Bots=require("Bots")
local refs=require("MatchRefs")
local heroes=require("Champions")
local Match={}
local default={"forklift","badger","binlid","dart","seer","hedge","kettle","pylon","warden","lollipop"}
local lanes={1,2,2,3,3}
local names={"FinAFK","GeorgeOfTheJungle","Marcel","PBJosh","JoshHandsOfStone",
    "Bin Day Barry","Dad's Account","xX_Tilted_Xx","ParkingFine","Gull Enjoyer"}
local function distance(a,b)
    return (a.x-b.x)^2+(a.z-b.z)^2
end
-- League's turret shot as a share of worker health, so last hits under a tower follow its rhythm.
local towerShare={Melee=.45,Ranged=.7,Siege=.14}
local function notice(s,msg)
    s.news,s.newsEnd=msg,s.time+3
end
local function gates(s)
    local all=s.structures
    for base=0,15,15 do
        local any=false
        for lane=1,3 do
            local start=base+(lane-1)*3
            all[start+1].armour,all[start+2].armour,all[start+3].armour=0,15,25
            all[start+1].locked=false
            all[start+2].locked=all[start+1].hp>0
            all[start+3].locked=all[start+2].hp>0
            all[base+11+lane].locked=all[start+3].hp>0
            if all[base+11+lane].hp<=0 then any=true end
        end
        all[base+10].armour,all[base+11].armour=30,30
        all[base+10].locked=not any
        all[base+11].locked=not any
        all[base+15].locked=not any or all[base+10].hp>0 or all[base+11].hp>0
    end
end
local function durability(j)
    return j==15 and 6500 or j>11 and 2600 or j>9 and 3800 or 3900
end
local function defence(i,p)
    local team=i<=15 and 1 or 2
    local j=(i-1)%15+1
    local lane=j<=9 and (j-1)//3+1 or j>=12 and j<=14 and j-11 or nil
    if lane and team==2 then lane=4-lane end
    local role=j<=11 and "Tower" or j==15 and "Core" or "Inhibitor"
    local hp=durability(j)
    return {team=team,lane=lane,structure=true,x=p[1],z=p[2],role=role,radius=j==15 and 5.8 or 2.35,
        hp=hp,maxHp=hp,cd=0,object=rm.scene.findByGuid(refs["Fort"..i] or "")}
end
function Match.start(s,pick,draft)
    if s.bots then return end
    local ids={}
    for id in (draft or ""):gmatch("[%w_]+") do ids[#ids+1]=id end
    if #ids~=10 then
        for i,id in ipairs(default) do ids[i]=id end
        for i,id in ipairs(ids) do
            if id==pick then ids[3],ids[i]=id,ids[3] break end
        end
    end
    Combat.select(s,ids[3])
    Combat.beginMatch(s)
    s.summoner,s.assists,s.team="Marcel",0,1
    s.teams,s.bots,s.rivals,s.structures={},{},{},{}
    s.teamKills={0,0}
    s.openUntil=15
    s.drill.first,s.drill.nextSpawn=25,25
    local slots={{1.5,-1.6},{-1.5,-1.6},{0,0},{-1.5,1.6},{1.5,1.6}}
    s.enemies={}
    for _,row in ipairs(s.rig.targets) do row.dummy.obj.active=false end
    for i,id in ipairs(ids) do
        if i==3 then s.teams[i]=s
        else
            local team=i<=5 and 1 or 2
            local lane=lanes[(i-1)%5+1]
            local slot=slots[(i-1)%5+1]
            local side=team==1 and 1 or -1
            local x,z=(s.spawnX+slot[1])*side,(s.spawnZ+slot[2])*side
            local hero=heroes[id]
            local u={bot=true,botIndex=#s.bots+1,seat=(i-1)%5+1,heroId=id,summoner=names[i],team=team,lane=lane,
                x=x,z=z,homeX=x,homeZ=z,padX=s.spawnX*side,padZ=s.spawnZ*side,yaw=-side*math.pi/2,hp=hero.hp-125,maxHp=hero.hp-125,level=1,xp=0,damage=hero.ad-12,range=hero.reach,
                period=hero.period,role=hero.reach>4 and "Ranged" or "Melee",cs=0,gold=500,kills=0,deaths=0,
                assists=0,cd=0,flash=0,burn=0,respawn=0,items={}}
            s.teams[i]=u
            s.bots[#s.bots+1]=u
            if team==2 then s.rivals[#s.rivals+1]=u end
        end
    end
    for i,p in ipairs(refs.defences) do
        s.structures[i]=defence(i,p)
        Warder.bind(s.structures[i],i)
        Vault.bind(s.structures[i],i)
    end
    gates(s)
    s.passive=0
    s.pickOpen=false
end

-- Replace an earlier personal streak immediately. Hold ordinary events briefly
-- during a fight, discarding stale calls instead of building a long backlog.
local function announce(s,event)
    local board=s.board
    if not board then return end
    event.at=s.time
    local current=board.call
    if event.final or event.personal or event.fallen or not current or s.time>=current.untilTime then
        board.call=event
        event.untilTime=s.time+((event.personal or event.fallen) and 2.65 or 1.95)
    else
        local queue=board.calls or {}
        board.calls=queue
        if #queue>=3 then table.remove(queue,1) end
        queue[#queue+1]=event
    end
end

function Match.announcement(s)
    local h=s.board
    if h.call and s.time<h.call.untilTime then return h.call end
    h.call=nil
    while h.calls and #h.calls>0 do
        local e=table.remove(h.calls,1)
        if s.time-e.at<5 then
            e.at,e.untilTime=s.time,s.time+1.95
            h.call=e
            return e
        end
    end
end

-- A wave opens a brief breach. Clearing the last escort restores protection
-- after three seconds, so attackers can finish a low tower but not walk the base.
local function supported(s,t,team)
    if t.breach and t.breach>s.time then return true end
    for _,v in ipairs(s.drill.units) do
        if v.team==team and v.hp>0 and (not t.lane or t.lane==v.lane) and distance(t,v)<=16^2 then
            t.breach=s.time+3
            return true
        end
    end
    return false
end
local function siegeDamage(s,t,amount,team,worker)
    local armour=t.armour or 0
    local factor=1-armour/100
    if t.role=="Tower" and armour==0 then
        factor=factor*(.45+.55*math.min(s.time/540,1))
    elseif t.role=="Core" then
        -- A decisive first Dredge push can still win. Later waves need
        -- progressively less time on the exposed core to finish the siege.
        factor=.25+.75*math.min(1,math.max(0,(s.time-1260)/420))
    else
        -- Inner defences wear down throughout the objective phase.
        factor=factor*(.35+.65*math.min(s.time/1320,1))
    end
    local buff=team==1 and s.dredge or team==2 and s.enemyDredge
    -- Siege crews gain pressure after 25 minutes, capped at +50% at 35.
    if worker then
        factor=factor*(1+math.min(.5,math.max(0,(s.time-1500)/1200)))
        t.breach=s.time+3
    elseif not supported(s,t,team) then factor=factor*.24 end
    if buff and buff>s.time then factor=factor*(worker and 1.85 or 1.35) end
    -- Round up fractional hits without turning a floating-point residue into extra damage.
    return math.ceil(amount*factor-1e-8)
end
local function wreck(s,t,amount,source)
    if t.hp<=0 or t.locked then return end
    t.hp=math.max(0,t.hp-amount)
    if t.hp>0 then return end
    if t.warder then Sound.near(s,t,"TowerFall",.5,.22,true) Warder.breakApart(s,t)
    elseif t.object then t.object.active=false end
    if s.focus==t then s.focus=nil end
    if t.role=="Inhibitor" then t.rebuild=s.time+300 end
    if t.role=="Core" then s.result=t.team==2 and "VICTORY" or "DEFEAT" end
    for _,actor in ipairs(s.teams) do
        if actor.team~=t.team then
            local gold=source==actor and 175 or 50
            actor.gold=actor.gold+gold
            if actor==s then Hud.reward(s,t.x,t.z,gold,0) end
        end
    end
    local name=t.role=="Tower" and "turret" or t.role:lower()
    announce(s,{team=3-t.team,killer=source==s and s.champion or source.heroId or "Wave",
        victim=t.role,title=(t.team==1 and "Allied " or "Enemy ")..name.." destroyed!",final=t.role=="Core"})
    Impact.hit(s,t.x,t.z,t.team,"siege")
    gates(s)
end

function Match.structureHit(s,t,amount)
    if t.locked then notice(s,"Protected   /   Break the previous defence") return end
    local hit=siegeDamage(s,t,amount,1)
    if s.herald and t.role=="Tower" then hit=hit+850 s.herald=nil end
    Hud.damage(s,t.x,t.z,hit)
    Impact.basic(s,s,t)
    wreck(s,t,hit,s)
end

function Match.jungleDeath(s,u,gold,xp,source)
    source=source or s
    Combat.gain(source,xp)
    if source==s then
        Hud.reward(s,u.x,u.z,gold,xp)
    end
    Impact.hit(s,u.x,u.z,source.team,"last")
    source.cs=source.cs+4
    if not u.epic then return end
    s.objectives=s.objectives or {}
    local tally=s.objectives[u.role] or {0,0}
    tally[source.team]=tally[source.team]+1
    s.objectives[u.role]=tally
    local allied=source.team==1
    announce(s,{team=source.team,killer=source.heroId or s.champion,victim=u.role,
        title=(allied and "Allies took " or "Enemies took ")..u.name.."!"})
    if u.role=="dragon" then
        local key=allied and "drakes" or "enemyDrakes"
        if (s[key] or 0)<4 then
            for _,v in ipairs(s.bots) do
                if v.team==source.team then v.damage=v.damage+3 end
            end
        end
        s[key]=(s[key] or 0)+1
    end
    if not allied then
        if u.role=="herald" then s.enemyHerald=true end
        if u.role=="baron" then s.enemyDredge=s.time+180 end
        return
    end
    if u.role=="dragon" and s.drakes<=4 then
        s.attackDamage=s.attackDamage+3
    elseif u.role=="herald" then
        s.herald=true
    elseif u.role=="baron" then
        s.dredge=s.time+180
    end
end

-- Track each contributor separately. A tower finish credits the last champion
-- to tag the victim. An unassisted execution does not add a team kill.
local function tag(s,v,source)
    if source==s or source.bot then
        v.contributors=v.contributors or {}
        v.contributors[source.botIndex or 0]=s.time
        v.lastHitBy=source.botIndex or 0
    end
end

local function award(s,v)
    local hits=v.contributors
    v.contributors=nil
    if not hits or not hits[v.lastHitBy] or s.time-hits[v.lastHitBy]>10 then return end
    for index,at in pairs(hits) do
        if s.time-at<=10 then
            local actor=index==0 and s or s.bots[index]
            local kill=index==v.lastHitBy
            local gold,xp=kill and 300 or 125,kill and 75 or 35
            actor.gold=actor.gold+gold
            if kill then actor.kills=actor.kills+1 else actor.assists=actor.assists+1 end
            if kill then
                announce(s,{team=actor.team,killer=actor.heroId or s.champion,
                    victim=v.heroId or s.champion,personal=actor==s,fallen=v==s})
            end
            Combat.gain(actor,xp)
            if kill and actor.hp>0 then actor.hp=math.min(actor.maxHp,actor.hp+90) end
            if actor==s then
                Hud.reward(s,v.x,v.z,gold,xp)
                if kill then
                    local chain=s.killChain
                    local link=chain and chain.count<5 and s.time-chain.at<=(chain.count==4 and 25 or 10)
                    local count=link and chain.count+1 or 1
                    s.killChain={at=s.time,count=count,victim=v.heroId,name=v.summoner}
                    if s.board then s.board.call.count=count end
                    s.newsEnd=nil
                end
            end
        end
    end
end

-- A champion hit interrupts minion priority on the next shot. Never redirect
-- a projectile already in flight or hand off a live lock to a second attacker.
local function defending(s,t)
    local u=t.aggressor
    if u and (u.hp<=0 or u.unseen or s.time>=t.alertUntil or distance(t,u)>144) then
        t.aggressor=nil
    end
    return t.aggressor
end

local function alert(s,v,u)
    if not u or (u~=s and not u.bot) or u.team==v.team or u.hp<=0 then return end
    for _,t in ipairs(s.structures) do
        if t.role=="Tower" and t.team==v.team and t.hp>0 and distance(t,u)<=144 then
            if not defending(s,t) or t.aggressor==u then
                t.aggressor,t.alertUntil=u,s.time+3
            end
        end
    end
    Waves.rally(s,v,u)
end

local function hurtBot(s,u,amount,source)
    if u.hp<=0 then return end
    if amount>0 then alert(s,u,source) end
    amount=Spells.absorb(s,u,amount)
    if amount<=0 then return end
    u.lastHurt=s.time
    u.recall=nil
    tag(s,u,source)
    u.shopAfter=s.time+4
    u.hp,u.flash=math.max(0,u.hp-amount),.13
    if u.hp>0 then return end
    u.deaths,u.respawn,u.burn=u.deaths+1,Combat.deathDelay(s),0
    if s.focus==u then s.focus=nil end
    award(s,u)
    Impact.hit(s,u.x,u.z,u.team,"hero")
end
function Match.rivalHit(s,u,amount,kind)
    s:onPlayerHit(u,amount,kind)
    hurtBot(s,u,amount,s)
end
local function resolve(s,u,t,amount,basic,kind)
    if t.hp<=0 then return end
    if t==s or t.bot then
        -- Basic attacks, towers, workers and monsters deal physical damage.
        kind=kind or ((basic or not u.heroId) and "physical" or Combat.spellType(u))
        amount=Combat.mitigate(t,amount,kind)
    end
    if u.warder then Sound.near(s,t,"TowerHit",.32,.11,true)
    elseif u.bot and u.heroId and not u.hidden and amount>0 then
        Sound.near(s,t,basic and u.heroId.."Strike" or "Hit",t==s and .38 or .25,.09,t==s)
    end
    if t==s then
        if basic and u.bot and Gear.has(s,21) then amount=math.floor(amount*.94+.5) end
        if amount>0 then alert(s,s,u) end
        local hp=s.hp
        Combat.hurt(s,amount)
        if s.hp<hp then tag(s,s,u) end
        if s.hp<=0 then award(s,s) end
    elseif t.bot then hurtBot(s,t,amount,u)
    elseif t.neutral then Jungle.damage(s,t,amount,u)
    elseif t.structure then
        local key=u.team==1 and "herald" or "enemyHerald"
        amount=siegeDamage(s,t,amount,u.team)
        if s[key] and t.role=="Tower" and not t.locked then amount=amount+850 s[key]=nil end
        wreck(s,t,amount,u)
    elseif Waves.strike(s,t,amount,u) and u.bot then Combat.lastHit(u,t) end
    if u.bot then
        if basic then Impact.basic(s,u,t) else Impact.contact(s,u,t) end
        return
    end
    -- Waves and Jungle already emit their own contact at the strike.
    if u.slot or u.neutral then return end
    Impact.hit(s,t.x,t.z,u.team,u.warder and "tower" or u.structure and "siege" or "hit",
        u.warder and t.x-u.x or nil,u.warder and t.z-u.z or nil)
end
Match.resolve=resolve
function Match.attack(s,u,t,amount)
    if u.bot then u.revealedUntil=s.time+1.5 end
    if u.structure or u.range>4 then
        local duration=math.max(.08,math.sqrt(distance(u,t))/32)
        if u.warder then
            Warder.fire(s,u,t)
            Sound.near(s,u,"TowerFire",.27,.12,true)
            if t==s then Sound.play(s,"Alert",.39,1.7) end
        end
        Impact.shot(s,u.x,u.z,t.x,t.z,u.team,u.structure and "Siege" or "Ranged",duration,t,
            u.warder and u.warder.slot,u.heroId)
        u.pendingShot,u.lands,u.amount=t,s.time+duration,amount
    else
        if not u.heroId then Impact.hit(s,t.x,t.z,u.team,"slash") end
        resolve(s,u,t,amount,true)
    end
end
local function land(s,u)
    if u.pendingShot and s.time>=u.lands then
        resolve(s,u,u.pendingShot,u.amount,true)
        u.pendingShot=nil
    end
end
local function siegeEligible(u,t)
    return t.team~=u.team and not t.locked and t.hp>0 and (not t.lane or t.lane==u.lane)
        and distance(u,t)<=(t.lane and 8+t.radius or 16)^2
end

function Match.siege(s,u,dt)
    if not s.structures or not (u.formed or u.push) or u.attack or (u.target and u.target.hp>0)
        or (u.aggro or 0)>0 then return false end
    local t=u.siege
    if not t or not siegeEligible(u,t) then
        t=nil
        for _,candidate in ipairs(s.structures) do
            if siegeEligible(u,candidate) and (not t or distance(u,candidate)<distance(u,t)) then
                t=candidate
            end
        end
        u.siege=t
    end
    if not t then return false end
    if distance(u,t)>Waves.structureReach(u,t)^2 then
        if not Waves.closeOnStructure(u,t,dt,s.drill.time) then return false end
        u.cd=u.cd-dt
        return true
    end
    u.moving=false
    u.yaw=math.atan(u.x-t.x,u.z-t.z)
    u.cd=u.cd-dt
    if u.cd<=0 and not u.shot then
        u.cd,u.attack,u.strike=u.stats.period,0,t
    end
    return true
end
function Match.siegeHit(s,u,t)
    if t.hp>0 and not t.locked then
        wreck(s,t,siegeDamage(s,t,u.damage,u.team,true),u)
    end
end
local function acquire(s,t,group)
    local best,d=nil,12^2
    for _,v in ipairs(group) do
        if v.team~=t.team and not v.unseen and v.hp>0 then
            local r=distance(t,v)
            if r<=d then best,d=v,r end
        end
    end
    return best
end
-- Each final follows the first branch of its real recipe. Credit the component
-- at full cost and replace its slot. Existing completed purchases survive reload.
local front={14,16,18,13}
local carry={13,15,16,14,18}
local support={18,14,13,15}
local jungle={16,15,18,14,13}
local function buy(u)
    local order
    if u.botIndex==2 or u.botIndex==6 then order=jungle
    elseif u.botIndex==4 or u.botIndex==9 then order=support
    elseif u.range>4 then order=carry
    else order=front end
    local slot=#u.items
    local old=Shop.items[u.items[slot]]
    if not old or u.items[slot]>=13 then
        old=nil
        slot=slot+1
    end
    local id=order[slot]
    if not id then return end
    if not old then id=Shop.items[Shop.items[id].parts[1]].parts[1]
    elseif u.items[slot]<=6 then id=Shop.items[id].parts[1] end
    local price,capped=Shop.botPrice(u,id,slot)
    if capped and id~=order[slot] then
        id=order[slot]
        price,capped=Shop.botPrice(u,id,slot)
    end
    if not price then u.buildComplete=capped return end
    local oldAd,oldHp,oldMana,oldHaste=u.cart.ad,u.cart.hp,u.cart.mp,u.cart.haste
    u.items[slot],u.gold=id,u.gold-price
    u.buildComplete=slot==#order and id==order[slot]
    local ad,hp,mp,haste=Shop.totals(u.items)
    local life=hp-oldHp
    local capacity=u.maxMana or Spells.maxMana
    u.maxMana=capacity+mp-oldMana
    if u.book then u.book.mana=u.book.mana*u.maxMana/capacity end
    u.damage,u.period=u.damage+ad-oldAd,u.period+(oldHaste-haste)/1000
    u.hp,u.maxHp=u.hp*(u.maxHp+life)/u.maxHp,u.maxHp+life
end

local function progress(s,u)
    if s.time<(u.nextProgress or 0) then return end
    u.nextProgress=s.time+.45+.013*(u.seat or u.botIndex)
    if u.buildComplete or u.gold<250 or not Shop.atFountain(u) then return end
    buy(u)
end

function Match.update(s,dt)
    if s.structures[30] and (s.structures[1].maxHp~=durability(1) or s.structures[30].maxHp~=durability(15)) then
        -- Preserve damage and destroyed structures across live balance edits.
        for i,t in ipairs(s.structures) do
            local hp=durability((i-1)%15+1)
            t.hp,t.maxHp=math.ceil(t.hp*hp/t.maxHp),hp
        end
        gates(s)
    end
    if s.openUntil and s.time>=s.openUntil then s.openUntil=nil end
    Spells.tick(s)
    local income=math.max(0,math.floor((s.time-65)*2.04))
    local earned=income-s.passive
    s.gold,s.passive=s.gold+earned,income
    if s.dredge and s.time>=s.dredge then s.dredge=nil end
    if s.enemyDredge and s.time>=s.enemyDredge then s.enemyDredge=nil end
    for _,t in ipairs(s.structures) do
        land(s,t)
        if t.rebuild and s.time>=t.rebuild then
            t.hp,t.rebuild=t.maxHp,nil
            if t.object then t.object.active=true end
            gates(s)
        end
        if t.vault then Vault.update(s,t) end
        local priority=t.aggressor and defending(s,t)
        if t.role=="Tower" and t.hp>0 and s.time>=t.cd then
            local target=priority or acquire(s,t,s.drill.units) or acquire(s,t,s.teams or s.bots)
            if not s.teams and not target and t.team==2 and not s.unseen and s.hp>0 and distance(s,t)<=144 then target=s end
            if target then
                -- Consecutive shots on one champion heat up by 40% each, to at most +120%.
                local champion=not target.slot and target or nil
                t.heat=champion and champion==t.heated and math.min(3,(t.heat or 0)+1) or 0
                t.heated=champion
                local amount=target.slot and math.floor(target.maxHp*(target.reinforced and .07 or towerShare[target.role])+.5)
                    or math.floor(138*(1+.4*t.heat)+.5)
                Match.attack(s,t,target,amount)
                t.cd=s.time+1.55
            else t.cd=s.time+.15 end
        end
        if t.warder and (t.warder.shot or t.warder.fall) then Warder.update(s,t) end
    end
    for _,u in ipairs(s.bots) do
        land(s,u)
        u.gold=u.gold+earned
        progress(s,u)
        u.flash=math.max(0,u.flash-dt)
        if u.hp<=0 then
            u.respawn=u.respawn-dt
            if u.respawn<=0 then
                u.x,u.z,u.hp,u.respawn=u.homeX,u.homeZ,u.maxHp,0
                if u.book then u.book.mana,u.book.last=u.maxMana or Spells.maxMana,s.time end
                Bots.reset(u)
            end
        end
    end
    Bots.update(s,dt)
end
return Match
