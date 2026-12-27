-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Crew.lua
--  Description: Pose the pooled council workers along the three lane routes.
-- =====================================================================================================================

local Waves=require("Waves")
local Den=require("Den")
local refs=require("CrewRefs")
local Crew={}
local sin,deg=math.sin,math.deg

function Crew.start(s)
    s.drill=Waves.new()
    for slot,row in ipairs(refs) do
        local rig={}
        for i,id in ipairs(row) do
            local obj=assert(rm.scene.findByGuid(id),"Missing council rig "..slot)
            local t=obj:getTransform()
            rig[i]={obj=obj,t=t,rest=t.position}
        end
        rig.active=rig[1].obj.active
        rig.den=Den.worker(slot)
        s.drill.pool[slot].rig=rig
    end
end

local function lift(part,y)
    local p=part.rest
    part.t.position=Vec3(p.x,p.y+y,p.z)
end

local function pose(u,dt,time,floor)
    local rot=Quat.fromEuler
    local rig=u.rig
    local root=rig[1].t
    local fall=math.min(1,(u.dead or 0)/.38)
    local fade=math.min(1,(.7-(u.dead or 0))/.30)
    local size=math.max(.001,math.min(1,.05+u.distance*1.65,fade))
    if rig.size~=size then
        root.scale=Vec3(size,size,size)
        rig.size=size
    end
    local turn=(u.yaw-(rig.yaw or u.yaw)+math.pi)%(2*math.pi)-math.pi
    rig.yaw=u.yaw-turn*math.exp(-18*dt)
    -- The spade reaches its target at .45. Ranged units kick back on release.
    local t=u.attack or 0
    local wind=sin(math.pi*math.min(1,t/.42))
    local punch=t<.45 and (t/.45)^5 or ((1-t)/.55)^3
    local recoil=u.flash/.13
    local shove=u.role=="Melee" and .29*punch or -.14*punch
    local kick,liftY=0,0
    if u.impactTime and u.impactWave==u.wave then
        local age=time-u.impactTime
        if age<.24 then
            local t=age/.24
            kick=sin(math.min(1,t*4)*math.pi*.5)*(1-t*t)^3
            liftY=kick*(u.role=="Siege" and .035 or .105)
        end
    end
    local offset=shove-.13*wind-.19*recoil*(1-kick)-.37*fall
    local flop=fall*fall*(3-2*fall)
    root.rotation=rot(0,180+deg(rig.yaw),0)*rot(-9*recoil-81*flop,0,12*flop)
    root.position=Vec3(u.x-sin(rig.yaw)*offset+kick*(u.impactX or 0),
        floor+.018+.29*flop+.22*sin(math.pi*fall)+liftY,
        u.z-math.cos(rig.yaw)*offset+kick*(u.impactZ or 0))
    if rig.den then return Den.march(u,time) end
    local beat=time*3+u.slot*1.87
    if u.role=="Siege" then
        local spin=rot(deg(u.distance/.56)%360,0,0)
        rig[3].t.rotation,rig[4].t.rotation=spin,spin
        rig[5].t.rotation=rot(0,(u.distance*145+time*55)%360,0)
        lift(rig[2],.016*sin(beat*3)+.055*punch)
        rig[2].t.rotation=rot(-9*punch,0,0)
    else
        local phase=u.distance*math.pi/.65+u.slot*1.67
        local gait=u.moving and 1 or (rig.gait or 0)*math.exp(-15*dt)
        rig.gait=gait
        local step=sin(phase)*gait
        local bob=.048*step*step+.014*sin(beat)
        lift(rig[2],bob)
        lift(rig[5],bob)
        local high=.105*math.cos(phase)*gait
        lift(rig[3],math.max(0,high))
        lift(rig[4],math.max(0,-high))
        rig[3].t.rotation=rot(38*step,0,0)
        rig[4].t.rotation=rot(-38*step,0,0)
        local melee=u.role=="Melee"
        local swing=melee and 66*wind-39*punch or 6*wind+13*punch
        rig[5].t.rotation=rot(17*step+3*sin(beat)+swing+42*flop,0,melee and -14*wind or 0)
        rig[2].t.rotation=rot(9*punch-5*wind,-6*step+13*(wind-punch),2*step)
    end
end

function Crew.update(s,dt)
    local drill=s.drill
    Waves.update(drill,dt,s)
    for _,u in ipairs(drill.units) do
        local floor=s:height(u.x)
        local x,y=s:project(u.x,floor+1,u.z)
        if not u.hidden and x and x>-.2 and x<1.2 and y>-.3 and y<1.3 then
            u.rig.draw=true
            pose(u,dt,s.time,floor)
        end
    end
    for _,u in ipairs(drill.pool) do
        local rig=u.rig
        if rig.active~=(rig.draw or false) then
            rig.active=not rig.active
            rig[1].obj.active=rig.active
            if not rig.active then rig.yaw,rig.gait=nil,0 end
        end
        rig.draw=false
    end
end

return Crew
