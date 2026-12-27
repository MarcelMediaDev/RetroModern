-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-15
--  File:        Projects/TNRF/Scripts/Lua/Viaduct.lua
--  Description: Foregate Street, a looping camera and railway study.
-- =====================================================================================================================

local Street=require("StreetJourney")
local Crowd=require("Crowd")
local Study={properties={
    score="",rainA="",rainB="",train="",taxi="",bulb13="",taxiFL="",
    taxiFR="",taxiRL="",taxiRR="",people=""
}}
function Study:onStart()
    self.time=0
    self.camera=self.gameObject:getTransform()
    self.parts={}
    for key,id in pairs(self.properties) do
        local obj=assert(rm.scene.findByGuid(id),key)
        self.parts[key]=obj:getTransform()
        if key=="score" then rm.audio.play(obj) end
    end
    self.crowd=Crowd.start(rm.scene.findByGuid(self.properties.people))
    rm.scene.setSmoothRendering(true)
    Street.enter()
end

function Study:onUpdate(dt)
    self.time=self.time+dt
    local x,y,z,yaw,pitch,taxiZ=Street.pose(self.parts,self.time%30)
    Crowd.update(self.crowd,dt,"street",taxiZ,x,z)
    self.camera.position=Vec3(x,y,z)
    self.camera.rotation=Quat.fromEuler(pitch,yaw,0)
end
return Study
