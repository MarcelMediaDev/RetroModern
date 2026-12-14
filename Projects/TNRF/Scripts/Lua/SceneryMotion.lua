-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/SceneryMotion.lua
--  Description: Animates authored scenery around its initial local transform.
-- =====================================================================================================================

local Motion = {
    properties = {
        x = 0, y = 0, z = 0,
        period = 4, phase = 0,
        pitch = 0, yaw = 0, roll = 0, sway = 0, blink = false
    }
}

function Motion:onStart()
    local transform = self.gameObject:getTransform()
    self.size = transform.scale
    self.position = transform.position
    self.rotation = transform.rotation
    self.elapsed = 0
end

function Motion:onUpdate(dt)
    self.elapsed = self.elapsed + dt
    local p = self.properties
    local phase = math.pi * 2 * (self.elapsed / math.max(0.1, p.period) + p.phase)
    local transform = self.gameObject:getTransform()
    transform.position = self.position + Vec3(
        math.sin(phase) * p.x,
        math.sin(phase + math.pi / 2) * p.y,
        math.cos(phase) * p.z)
    transform.rotation = self.rotation * Quat.fromEuler(
        self.elapsed * p.pitch % 360,
        self.elapsed * p.yaw % 360,
        self.elapsed * p.roll % 360 + p.sway * math.sin(phase))
    if p.blink then
        local opening = math.max(0.06, math.min(1, math.abs(phase % (2 * math.pi) - math.pi) * 7))
        transform.scale = Vec3(self.size.x, self.size.y * opening, self.size.z)
    end
end

return Motion
