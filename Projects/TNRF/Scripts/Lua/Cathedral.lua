-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-15
--  File:        Projects/TNRF/Scripts/Lua/Cathedral.lua
--  Description: Under the arch, a looping river lighting study.
-- =====================================================================================================================

local Crowd=require("Crowd")
local Study={properties={
    score="",gold="",silver="",swan="",rain="",mist="",car="",
    placeA="",placeB="",carFL="",carFR="",carRL="",carRR="",people=""
}}

function Study:onStart()
    self.time=0
    self.camera=self.gameObject:getTransform()
    self.transforms={}
    for key,id in pairs(self.properties) do
        local obj=assert(rm.scene.findByGuid(id),key)
        self.transforms[key]=obj:getTransform()
        if key=="score" then rm.audio.play(obj) end
    end
    self.crowd=Crowd.start(rm.scene.findByGuid(self.properties.people))
    rm.scene.setSmoothRendering(true)
    rm.scene.setCinematicLighting(1.0)
    rm.scene.setRenderBudget(1080,2048)
    rm.scene.setFog(Vec3(.016,.034,.072),26,138)
end

function Study:onUpdate(dt)
    self.time=self.time+dt
    local x,y,z,yaw,pitch=Study.pose(self.transforms,self.time%18)
    Crowd.update(self.crowd,dt,"river",nil,x,z)
    self.camera.position=Vec3(x,y,z)
    self.camera.rotation=Quat.fromEuler(pitch,yaw,0)
end

-- Integral of the bank tangent length. Rolling follows the bend in the quayside.
local function arc(q)
    local h=math.sqrt(1+q*q)
    return .5*(q*h+math.log(q+h))
end

local function ease(u)
    u=math.max(0,math.min(1,u))
    return u*u*(3-2*u)
end

-- Keep the preview and the playable film on the same physical trajectory.
function Study.pose(p,t)
    local u=t/18
    p.swan.position=Vec3(3.8-.29*t,.014*math.sin(3*t),-3+.07*t)
    p.swan.rotation=Quat.fromEuler(0,12,1.45*math.sin(t*1.51))
    p.gold.position=Vec3(.16*math.sin(t*2),0,.135*math.cos(t*1.6))
    p.silver.position=Vec3(-.16*math.sin(t*2.2),0,.14*math.sin(t*2))
    local road=-32+t*3.2
    local bend=math.min(road,0)
    local slope=.46-.064*bend
    local distance=road<0 and (arc(.46)-arc(slope))/.064 or road*math.sqrt(1+.46*.46)
    p.car.position=Vec3(road,2,-21.45+.46*road-.032*bend*bend)
    p.car.rotation=Quat.fromEuler(0,math.deg(math.atan(1,slope)),0)
    local spin=Quat.fromEuler(math.deg(distance/.318)%360,0,0)
    p.carFL.rotation=spin
    p.carFR.rotation=spin
    p.carRL.rotation=spin
    p.carRR.rotation=spin

    -- A pair of raised metal lines settle over the water before flying past opposite sides of the lens.
    local enter=ease((t-4.2)/2.9)
    local trail=ease((t-4.9)/2.9)
    local leave=ease((t-13.3)/3.4)
    local cx=-6+4*u+.32
    p.placeA.position=Vec3(cx-11*(1-enter)+6*leave,1.24+.21*enter+.82*leave,5.03+3.61*leave)
    p.placeB.position=Vec3(cx+11*(1-trail)-6*leave,.84+.07*trail-.12*leave,5.09+3.55*leave)
    p.placeA.rotation=Quat.fromEuler(0,25*(1-enter)-16*leave,-4*(1-enter))
    p.placeB.rotation=Quat.fromEuler(0,-24*(1-trail)+19*leave,5*(1-trail))
    p.rain.position=Vec3(0,7-(8*t)%14,0)
    p.mist.position=Vec3(0,7-(8.3*t+7)%14,0)
    return -6+4*u,1.09+.41*u,14-7*u,-3+2*u,9+2.4*u
end
return Study
