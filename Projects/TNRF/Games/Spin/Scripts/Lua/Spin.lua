-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Games/Spin/Scripts/Lua/Spin.lua
--  Description: Turns the test guest's block so a live view, its input and its messages are easy to recognise.
-- =====================================================================================================================

local Spin={properties={degreesPerSecond=45}}

function Spin.onStart(self)
    self.angle=0
    self.speed=self.properties.degreesPerSecond
    self.wasDown=false
end

function Spin.onUpdate(self,dt)
    local before=self.speed
    while true do
        local name=rm.host.receive()
        if not name then break end
        if name=="reset" then self.angle=0 self.speed=self.properties.degreesPerSecond end
    end
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") then self.speed=math.max(-360,self.speed-180*dt) end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") then self.speed=math.min(360,self.speed+180*dt) end
    local pointer=rm.input.pointer()
    local down=pointer~=nil and pointer.down
    if down and not self.wasDown then self.speed=-self.speed end
    self.wasDown=down
    if math.floor(self.speed)~=math.floor(before) then rm.host.send("speed",math.floor(self.speed)) end

    self.angle=(self.angle+self.speed*dt)%360
    local pitch,roll=20,0
    if pointer then pitch,roll=20-pointer.y*30,-pointer.x*30 end
    self.gameObject:getTransform().rotation=Quat.fromEuler(pitch,self.angle,roll)
end

return Spin
