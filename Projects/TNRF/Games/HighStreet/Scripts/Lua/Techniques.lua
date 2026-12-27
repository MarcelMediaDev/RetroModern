-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Techniques.lua
--  Description: Share champion windups, targeting and crowd control between pilots.
-- =====================================================================================================================

local Sound=require("Sound")
local Impact=require("Impact")
local Combat=require("Combat")
local Arsenal=require("Arsenal")
local Mobility=require("Mobility")
local Signature=require("Signature")
local T={}
local min,max,sqrt=math.min,math.max,math.sqrt
local cost=Combat.costs
local wind={binlid=.46,forklift=.54,badger=.32,hedge=.42,kettle=.4,pylon=.34,
    warden=.44,dart=.27,lollipop=.48,seer=.36}
-- Reticles describe the footprint at the cursor. Directional shots use full reach.
local areas={hedge={Q=3.5,W=2.2,R=2.45},kettle={Q=3,W=4.5,R=4.5},
    badger={R=4.25},warden={Q=2.45,R=3.5},seer={E=3.75,R=4.75}}

local function spec(id,k)
    return Arsenal.info[id][k] or Mobility.info[id][k]
end
local function selfCast(id,k)
    return k=="R" and (id=="binlid" or id=="forklift") or spec(id,k)[3]==0
end
function T.describe(s)
    local id=s.champion
    if not id then return end
    for k in pairs(cost) do
        local a,p=s.abilities[k],spec(id,k)
        a.name,a.desc,a.range=p[1],p[2],p[3]
        a.radius=areas[id] and areas[id][k]
        a.directional=not a.radius and (k=="Q" or k=="R")
    end
end

function T.hit(s,u,v,n,kind,key)
    if v.hp<=0 or v.structure or (not v.neutral and v.team==u.team) then return end
    if key then n=math.floor(n*Combat.rankScale(u,key)+.5) end
    n=Signature.hit(s,u,v,n,key)
    if u==s then Combat.spellHit(s,v,n,kind) else s:botMagic(u,v,n) end
end

function T.cc(s,u,v,kind,seconds,strength)
    if v.hp<=0 or v.structure or v.neutral or v.team==u.team then return end
    local stop=s.time+seconds
    if kind~="slow" or not v.slot then Impact.control(s,v,kind,seconds) end
    if kind=="slow" then
        v.hindered,v.slowFactor=stop,strength
        return
    end
    Mobility.cancel(s,v)
    if kind=="root" then
        v.pinned=max(v.pinned or 0,stop)
        return
    end
    v.stunned=max(v.stunned or 0,stop)
    if kind=="knockup" then
        v.airUntil,v.airStart=stop,s.time
    elseif kind=="pull" then
        local dx,dz=u.x-v.x,u.z-v.z
        local d=sqrt(dx*dx+dz*dz)
        for i=min(strength,d-1.6),.1,-.35 do
            local x,z=v.x+dx*i/d,v.z+dz*i/d
            if s:botVisible(v,x,z) then
                if v.bot or v==s then
                    v.reel={a=v.x,b=v.z,x=x,z=z,start=s.time,span=seconds}
                else v.x,v.z=x,z end
                break
            end
        end
        v.gx,v.viaX=nil,nil
    end
    if v==s then
        Combat.stop(s)
        s.pose,s.phase,s.action,s.spell,s.victim,s.recall="idle",0,nil,nil,nil,nil
    elseif v.bot then
        v.cast,v.attack,v.strike=nil,nil,nil
    end
end

local function status(s,u)
    local now=s.time
    local reel=u.reel
    if reel then
        local t=min(1,(now-reel.start)/reel.span)
        local f=t*(2-t)
        if u.hp>0 then
            u.x,u.z=reel.a+(reel.x-reel.a)*f,reel.b+(reel.z-reel.b)*f
        end
        if t>=1 or u.hp<=0 then u.reel=nil end
    end
    u.airLift=0
    if (u.airUntil or 0)>now then
        u.airLift=1.75*math.sin(math.pi*(now-u.airStart)/(u.airUntil-u.airStart))
        u.controlLabel="AIRBORNE"
    elseif u.reel then u.controlLabel="PULLED"
    elseif (u.stunned or 0)>now then u.controlLabel="STUNNED"
    elseif (u.pinned or 0)>now then u.controlLabel="ROOTED"
    elseif (u.hindered or 0)>now then u.controlLabel="SLOWED"
    else u.controlLabel=nil end
end
function T.update(s,dt)
    Signature.update(s,dt)
    Mobility.update(s,dt)
    Arsenal.update(s,dt)
    for _,u in ipairs(s.teams) do status(s,u) end
end

local function action(id,key,x,z)
    local duration=key=="Q" and wind[id] or key=="R" and wind[id]+.36 or key=="E" and .29 or .32
    return {key=key,tx=x,tz=z,phase=0,duration=duration}
end
function T.release(s,u,c,phase)
    -- First claw extends 41 ms into the windup. The release sample contains
    -- the second and third strikes so an interrupted windup cannot finish it.
    if c.key=="Q" and (u==s and s.champion or u.heroId)=="badger" and not c.jab
        and not c.released and phase>=.041/.32 then
        c.jab=true
        if s.mix then Sound.near(s,u,"badgerStrike",u==s and .29 or .14,.075,true) end
    end
    if c.released or phase<(c.key=="R" and .52 or .4) then return end
    c.released=true
    if c.key=="Q" or c.key=="R" then
        u.revealedUntil=s.time+1.25
        Sound.spell(s,u,c.key)
        Arsenal.cast(s,u,c.key,c.tx,c.tz)
    end
end

function T.cast(s,key,x,z)
    local id=s.champion
    local a=s.abilities[key]
    if a.rank==0 then return end
    if selfCast(id,key) then x,z=s.x,s.z
    elseif not x then s.armed=key return end
    if key=="E" and Mobility.dash[id] then
        if (s.pinned or 0)>s.time then return end
        x,z=s:landing(x,z,spec(id,key)[3])
        if x==s.x and z==s.z then return end
    else
        local dx,dz=x-s.x,z-s.z
        local d=sqrt(dx*dx+dz*dz)
        local r=spec(id,key)[3]
        if d>r then x,z=s.x+dx*r/d,s.z+dz*r/d end
    end
    Combat.stop(s)
    a.cd,s.mana=a.duration,s.mana-a.cost
    s.action=action(id,key,x,z)
    s.spell,s.victim,s.castX,s.castZ=key,nil,x,z
    s.castFromX,s.castFromZ=s.x,s.z
    s.pose,s.phase,s.castDuration="cast",0,s.action.duration
    if x~=s.x or z~=s.z then s.facing=math.atan(s.x-x,s.z-z) end
    if key=="W" or key=="E" then Mobility.cast(s,s,key,x,z) end
    Impact.gather(s,s,s.action)
    Signature.cast(s,s,key)
end

local function choose(s,u,b,v,d)
    local id=u.heroId
    local hero=v==s or v.bot
    local urgent=u.hp<u.maxHp*.55
    local level=u.level or 6
    if level>=2 and b.W<=s.time and b.mana>=cost.W and d<=8 and
        (urgent or id=="hedge" or hero and d<4 and id~="kettle") then return "W" end
    if level>=6 and b.R<=s.time and b.mana>=cost.R and d<=spec(id,"R")[3] and
        (v.epic or hero and (v.hp<v.maxHp*.76 or urgent or (v.pinned or 0)>s.time)) then return "R" end
    if b.Q<=s.time and b.mana>=cost.Q and d<=spec(id,"Q")[3] then return "Q" end
    if level>=3 and b.E<=s.time and b.mana>=cost.E and (u.pinned or 0)<=s.time and
        (hero or v.neutral) and d<=spec(id,"E")[3]+1 and
        (not Mobility.dash[id] or u.range<5 and d>2 or u.range>=5 and d<4) then return "E" end
end

function T.bot(s,u,b,dt,clear)
    local c=u.cast
    if c then
        if not c.duration then u.cast=nil return false end
        c.phase=min(1,c.phase+dt/c.duration)
        T.release(s,u,c,c.phase)
        if c.phase>=1 then u.cast=nil end
        return true
    end
    local v,id=u.target,u.heroId
    if b.next>s.time or not v or v.unseen or v.hp<=0 or v.structure or (not v.neutral and v.team==u.team) or u.returning then return false end
    local dx,dz=v.x-u.x,v.z-u.z
    local d=sqrt(dx*dx+dz*dz)
    local k=choose(s,u,b,v,d)
    if not k or not clear(u.x,u.z,v.x,v.z) then return false end
    local x,z=v.x,v.z
    if selfCast(id,k) or k=="W" and id=="kettle" then x,z=u.x,u.z
    elseif k=="E" and Mobility.dash[id] then
        local r=spec(id,k)[3]
        local retreat=u.range>=5
        if d<.01 then return false end
        local sign=retreat and -1 or 1
        for i=retreat and r or min(d,r),.5,-.5 do
            x,z=u.x+sign*dx*i/d,u.z+sign*dz*i/d
            if clear(u.x,u.z,x,z) then break end
            x,z=u.x,u.z
        end
        if x==u.x and z==u.z then return false end
        u.gx,u.viaX=nil,nil
    end
    if (k=="Q" or k=="R") and not selfCast(id,k) and u.observed==v
        and (v.stunned or 0)<=s.time and (v.pinned or 0)<=s.time then
        local lead=k=="Q" and .16 or .29
        local a,b=x+lead*u.leadX,z+lead*u.leadZ
        if (a-u.x)^2+(b-u.z)^2<=spec(id,k)[3]^2 and clear(u.x,u.z,a,b) then
            x,z=a,b
            dx,dz=x-u.x,z-u.z
        end
    end
    -- Use the same aim cap as the human cast, including non-dash E.
    local reach=spec(id,k)[3]
    local length=sqrt((x-u.x)^2+(z-u.z)^2)
    if length>reach then
        x,z=u.x+(x-u.x)*reach/length,u.z+(z-u.z)*reach/length
    end
    u.yaw=math.atan(-dx,-dz)
    u.cast=action(id,k,x,z)
    b[k],b.next,b.mana=s.time+Combat.botCooldown(u,k),s.time+u.cast.duration+.28,max(0,b.mana-Combat.manaCost(u,k))
    if k=="W" or k=="E" then Mobility.cast(s,u,k,x,z) end
    Impact.gather(s,u,u.cast)
    Signature.cast(s,u,k)
    return true
end
return T
