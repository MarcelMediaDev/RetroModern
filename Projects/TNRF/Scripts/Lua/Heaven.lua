-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Heaven.lua
--  Description: The Divine Lottery, from the opening card to the white handoff above the Severn.
-- =====================================================================================================================

local NightShift=require("NightShift")
local Heaven={properties={
    score="",veil="",paper="",cherub="",halo="",edict="",
    order="",answer="",mistake="",temple="",mist="",floss="",
    puff="",dust0="",dust1="",dust2="",wingL="",wingR="",
    tail0="",tail1="",tail2="",tail3="",tail4="",tail5="",
    tail6="",tail7="",tail8="",tail9="",incident="",when="",
    where="",thanks="",volunteer="",lunch="",breakTime="",since="",
    go="",restart="",wait="",clock="",minute="",hour="",
    hatch="",lift="",finL="",finR="",chief="",staff0="",
    staff1="",staff2="",staff3="",staff4="",staff5="",staff6="",
    staff7="",staff8="",staff9="",staff10="",staff11="",staff12="",
    staff13="",staff14="",staff15="",quotation="",location="",speech15="",
    speech16="",speech17="",speech18="",speech19="",speech20="",speech21="",
    speech22="",lot0="",lot1="",lot2="",lot3="",lot4="",
    winner="",haloDraw="",doorR="",pageL="",doorL="",pageR="",
    memo="",ticket="",bolt="",party0="",party1="",party2="",
    assistant="",officeL="",officeR="",beyond="",rays="",flecks="",
    portrait="",registry="",brass="",lamp="",drapeL="",drapeL1="",
    drapeL2="",drapeL3="",drapeL4="",drapeL5="",drapeL6="",drapeL7="",
    drapeL8="",drapeL9="",drapeR="",drapeR1="",drapeR2="",drapeR3="",
    drapeR4="",drapeR5="",drapeR6="",drapeR7="",drapeR8="",drapeR9="",
    binding="",lever="",directorPlate="",indicator="",speech23="",speech24="",
    speech25="",speech26="",speech27="",speech28="",speech29="",bossLeft="",
    bossRight="",clerkLeft="",clerkRight="",lot5="",lot6="",lot7="",
    lot8="",lot9="",lot10="",lot11="",lot12="",lot13="",
    lot14="",lot15="",lot16="",lot17="",lot18="",lot19="",
    lot20="",lot21="",lot22="",lot23="",lot24="",lot25="",
    lot26="",lot27="",lot28="",lot29="",lot30="",lot31="",
    prize1="",prize2="",prize3="",prize4="",prize5="",handles="",
    law="",decree="",doze="",files0="",files1="",files2="",
}}
local function ease(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end

function Heaven:onStart()
    self.time=0
    self.camera=self.gameObject:getTransform()
    self.o={}
    for k,id in pairs(self.properties) do self.o[k]=assert(rm.scene.findByGuid(id),k) end
    self.shift=NightShift.start(self.o)
    rm.scene.setSmoothRendering(true)
    rm.scene.setRenderBudget(1080,2048)
    rm.scene.setFog(Vec3(.016,.034,.072),163,606)
    rm.scene.setCinematicLighting(.31)
    rm.audio.play(self.o.score)
end

function Heaven:onUpdate(dt)
    if self.finished then return end
    local t=self.time+dt
    self.time=t
    local skip=rm.input.wasKeyPressed("Enter") or rm.input.wasKeyPressed("Space") or rm.input.wasGamepadPressed("South")
    -- Scene requests take effect next update. Queue on the last displayed frame.
    if skip or t>=116 or (dt<.1 and t+dt>=116) then
        self.finished=assert(rm.scene.requestLoad(skip and "Scenes/Flat.rmscene" or "Scenes/Severn.rmscene",rm.scene.arrival()))
        if skip or t>=116 then return end
    end
    local x,y,z,yaw,pitch,lens=0,0,13.9,0,0,.444
    if t>=7 then x,y,z,yaw,pitch,lens=NightShift.camera(t) end
    local rotation=Quat.fromEuler(pitch,yaw,0)
    self.camera.position=Vec3(x,y,z)
    self.camera.rotation=rotation
    self.gameObject:setProperty("Camera","verticalFov",lens)
    NightShift.update(self.shift,t,dt,rotation)
    local flash=1-ease(math.abs(t-85.66)/(t<85.66 and .052 or .32))
    local cover=1-ease((t-.46)/.94)+ease((t-5.4)/1.24)-ease((t-7)/1.23)
        +.58*flash+ease((t-115.32)/.54)
    self.o.veil.active=cover>0
    if cover>0 then self.o.veil:setProperty("UiPanel","opacity",cover) end
end
return Heaven
