-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Jungle.lua
--  Description: Run the six dens and the two river pits, including dodge windows and respawns.
-- =====================================================================================================================

local Sound=require("Sound")
local Impact=require("Impact")
local refs=require("BeastRefs")
local Den=require("Den")
local Jungle={}
local pi,sin,min,max=math.pi,math.sin,math.min,math.max
-- Coordinates are the centred recesses in Art/towers.py, in game X/Z.
local sites={
    {"Drain Crab","camp",-32,-19,55,120,610,36,55,38,.94},
    {"Fly Agaric","camp",-14,-23,67,120,470,31,44,31,.83},
    {"Kiln Ogre","camp",-27,30,67,120,740,53,68,44,1.04},
    {"Drain Crab","camp",32,19,55,120,610,36,55,38,.94},
    {"Fly Agaric","camp",14,23,67,120,470,31,44,31,.83},
    {"Kiln Ogre","camp",27,-30,67,120,740,53,68,44,1.04},
    {"Severn Drake","dragon",-3.5,40.5,300,300,1880,84,150,105,1.37},
    {"Toll Collector","herald",3.5,-39.5,840,0,2480,108,190,125,1.7},
    {"Lord Dredge","baron",3.5,-39.5,1200,360,3800,122,240,170,1.65}
}

local function bind(ids)
    local rig={}
    for i,id in ipairs(ids) do
        local obj=rm.scene.findByGuid(id)
        if not obj then return end
        rig[i]={obj=obj,t=obj:getTransform(),active=obj.active}
    end
    return rig
end

local function create()
    local j={units={}}
    for i,row in ipairs(sites) do
        local rig=bind(refs[i])
        -- A loaded scene predating the models cannot host invisible attackers.
        if not rig then return {units={}} end
        rig.den=Den.creature(i)
        local name,role,x,z,spawn,respawn,hp,damage,gold,xp,size=table.unpack(row)
        local yaw=math.atan(-x,-z)
        j.units[i]={name=name,role=role,neutral=true,team=2,x=x,z=z,spawnAt=spawn,
            respawn=respawn,hp=0,maxHp=hp,baseHp=hp,damage=damage,gold=gold,xp=xp,
            height=role=="camp" and 2.95 or role=="dragon" and 5.5 or role=="baron" and 6.7 or 4.8,
            epic=role~="camp",radius=size*.86,scale=size,yaw=yaw,homeYaw=yaw,rig=rig,flash=0,burn=0}
    end
    return j
end

local function show(node,visible)
    if node.active~=visible then
        node.obj.active=visible
        node.active=visible
    end
end

local function retire(u)
    u.attackers,u.threat,u.lost=nil,nil,0
    u.hp,u.burn,u.flash=0,0,0
    u.tell,u.pulse,u.alert,u.strike,u.volley=nil,nil,nil,nil,nil
    show(u.rig[4],false)
    show(u.rig[5],false)
end

function Jungle.damage(s,u,amount,source)
    if u.hp<=0 or amount<=0 then return end
    source=source or s
    if u.epic then
        -- Champion keys are stable across frames and remain bounded by the roster.
        u.attackers=u.attackers or {}
        u.attackers[source.botIndex or 0]=s.time
    end
    if not u.alert or not u.threat or u.threat.hp<=0 or (u.lost or 0)>0 then
        u.threat,u.lost=source,0
    end
    u.hp=max(0,u.hp-amount)
    u.flash=.16
    if u.hp==0 then
        retire(u)
        u.death=s.time
        Impact.monster(s,u,"death")
        u.spawnAt=u.respawn>0 and s.time+u.respawn or nil
        u.threat=nil
        source.gold=source.gold+u.gold
        if s.onJungleDeath then s:onJungleDeath(u,u.gold,u.xp,source) end
    elseif not u.alert then
        u.alert,u.cooldown,u.round=true,.26,0
    end
end

local function warn(u,s)
    u.round=u.round+1
    local heavy=u.epic and u.round%3==0
    u.tx,u.tz=s.x,s.z
    u.radius=heavy and 3.85 or u.epic and 2.35 or 1.55
    u.delay=heavy and 1.04 or u.epic and .72 or .57
    if u.volley then
        u.delay,u.radius=.46,2.5
        u.volley=u.volley-1
        if u.volley==0 then u.volley=nil end
    elseif heavy and u.role=="baron" then
        u.volley=2
    elseif heavy and u.role=="herald" then
        u.tx,u.tz,u.radius=u.x,u.z,5.2
    elseif heavy and u.role=="dragon" then
        -- The dive lands ahead of retreating players. Sidestep or close in.
        u.tx,u.tz=s.x+sin(u.yaw)*1.15,s.z+math.cos(u.yaw)*1.15
    end
    u.tell,u.heavy=u.delay,heavy
end

-- Keep a contested pit alive when its tank dies or steps behind the wall.
-- A passing champion who never joined the fight must not inherit aggro.
local function replacement(s,u,previous)
    if not u.attackers then return end
    local best,nearest=nil,14^2
    for _,v in ipairs(s.teams or {}) do
        local hit=u.attackers[v.botIndex or 0]
        if v~=previous and v.hp>0 and hit and s.time-hit<4 then
            local d=(v.x-u.x)^2+(v.z-u.z)^2
            if d<nearest and ((v==s and s:visible(u.x,u.z)) or
                (v.bot and s:botVisible(v,u.x,u.z))) then
                best,nearest=v,d
            end
        end
    end
    return best
end

local function fight(s,u,dt)
    local target=u.threat or s
    local dx,dz=target.x-u.x,target.z-u.z
    local reach=u.epic and 14 or 11
    if target.hp<=0 or dx*dx+dz*dz>reach*reach or
        (target==s and not s:visible(u.x,u.z)) or
        (target.bot and s.botVisible and not s:botVisible(target,u.x,u.z)) then
        u.lost=(u.lost or 0)+dt
        if u.lost>.8 or target.hp<=0 then
            local nextTarget=replacement(s,u,target)
            if nextTarget then
                u.threat,u.lost=nextTarget,0
                return
            end
            u.alert,u.tell,u.volley=nil,nil,nil
            u.threat,u.attackers=nil,nil
            u.burn=0
            return
        end
    else
        u.lost=0
    end
    if u.tell then
        u.tell=u.tell-dt
        if u.tell<=0 then
            u.tell,u.strike,u.pulse=nil,.32,.3
            u.px,u.pz,u.pr=u.tx,u.tz,u.radius
            Impact.monster(s,u,"strike")
            Sound.near(s,u,"Clout",.21,.23)
            u.cooldown=u.volley and .12 or u.heavy and 1.24 or u.epic and .64 or 1.21
            local damage=u.heavy and math.floor(u.damage*1.55) or u.damage
            if s.hp>0 and (s.x-u.tx)^2+(s.z-u.tz)^2<=u.radius^2 and s:visible(u.x,u.z) then
                s:onMinionStrike(u,damage)
                s:onImpact(u,s)
            end
            if s.bots and s.botMagic then
                for _,v in ipairs(s.bots) do
                    if v.hp>0 and (v.x-u.tx)^2+(v.z-u.tz)^2<=u.radius^2 and s:botVisible(v,u.x,u.z) then
                        s:botMagic(u,v,damage)
                    end
                end
            end
        end
    else
        local turn=(math.atan(dx,dz)-u.yaw+pi)%(2*pi)-pi
        u.yaw=u.yaw+turn*min(1,dt*10)
        u.cooldown=u.cooldown-dt
        if u.cooldown<=0 and u.lost==0 then
            warn(u,target)
            Impact.monster(s,u,"warn")
            Sound.near(s,u,u.role=="dragon" and "Drake" or u.epic and "Dredge" or "Beast",u.epic and .36 or .18,1.6)
        end
    end
end

local function present(s,u,dt)
    local rig=u.rig
    local t=s.time
    local fall=u.death and min(1,(t-u.death)/.6) or 0
    local wind=u.tell and 1-u.tell/u.delay or 0
    local hit=(u.strike or 0)/.32
    local bob=sin(t*2.5+u.x)
    local flap=sin(t*4.7+u.z)
    local kite=u.role=="dragon"
    local a=kite and 29*flap or u.role=="baron" and 16*bob or 5*flap
    local wing=a+wind*48-hit*56
    local body=rig[1].t
    local yaw=u.yaw
    local thrust=(hit*.85-wind*.31-u.flash*1.5)*u.scale
    local altitude=kite and 1.18+.34*flap+wind*.85-hit*.8 or .10+.075*bob
    body.position=Vec3(u.x+sin(yaw)*thrust,altitude*(1-fall)+.32*fall,u.z+math.cos(yaw)*thrust)
    local rot=Quat.fromEuler
    body.rotation=rot(0,math.deg(yaw),0)*rot(-4*bob-19*wind+hit*24-91*fall-u.flash*80,0,17*fall)
    local size=u.scale*max(.01,min(1,(t-u.born)*3.2,2-2*fall))
    if u.renderSize~=size then body.scale=Vec3(size,size,size) u.renderSize=size end
    if rig.den then
        Den.fight(u,t)
    else
        rig[2].t.rotation=rot(-28*wind+25*hit,0,-wing)
        rig[3].t.rotation=rot(-28*wind+25*hit,0,wing)
    end
    show(rig[4],u.tell~=nil)
    show(rig[5],u.pulse~=nil)
    if u.tell then
        rig[4].t.position=Vec3(u.tx,.14,u.tz)
        rig[4].t.scale=Vec3(u.radius,1,u.radius)
        rig[4].t.rotation=rot(0,wind*wind*65,0)
    end
    if u.pulse then
        local age=1-u.pulse/.3
        local r=u.pr*(1-(1-age)^3)
        rig[5].t.position=Vec3(u.px,.17-age^4,u.pz)
        rig[5].t.scale=Vec3(max(.04,r),u.heavy and 2.7 or 1.25,max(.04,r))
    end
end

function Jungle.update(s,dt)
    if not s.jungle then s.jungle=create() end
    for _,u in ipairs(s.jungle.units) do
        if u.role=="herald" and s.time>=1185 then
            if u.hp>0 then retire(u) end
            if s.focus==u then s.focus=nil end
            u.spawnAt,u.death=nil,nil
        elseif u.spawnAt and s.time>=u.spawnAt then
            u.maxHp=u.baseHp+min(12,math.floor(s.time/180))*(u.epic and 95 or 28)
            u.hp,u.spawnAt,u.born,u.yaw=u.maxHp,nil,s.time,u.homeYaw
        end
        if u.hp>0 then
            u.flash=max(0,u.flash-dt)
            if u.strike then u.strike=u.strike>dt and u.strike-dt or nil end
            if u.pulse then u.pulse=u.pulse>dt and u.pulse-dt or nil end
            if u.alert then fight(s,u,dt)
            elseif u.hp<u.maxHp then u.hp=min(u.maxHp,u.hp+u.maxHp*dt*.36) end
        end
        if u.death and s.time>=u.death+.6 then u.death=nil end
        local draw=false
        if not u.hidden and (u.hp>0 or u.death) then
            local x,y=s:project(u.x,1.5,u.z)
            draw=x~=nil and x>-.25 and x<1.25 and y>-.45 and y<1.45
        end
        show(u.rig[1],draw)
        if draw or not u.hidden and (u.tell or u.pulse) then present(s,u,dt)
        else show(u.rig[4],false) show(u.rig[5],false) end
    end
end
return Jungle
