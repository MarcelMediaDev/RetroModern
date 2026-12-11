-- Spinner.lua: turns around the up axis, and floats up and down when `bob` is more than 0 (metres).
local Script = {
    properties = {
        speed = 45.0, -- degrees per second
        bob = 0.0,    -- how far it floats up and down, in metres
        rate = 2.0,   -- how fast it floats
    },
}

function Script:onStart()
    self.angle = 0.0
    self.transform = self.gameObject:getTransform()
    self.base = self.transform.position
end

function Script:onUpdate(dt)
    self.angle = (self.angle + self.properties.speed * dt) % 360.0
    self.transform.rotation = Quat.fromEuler(0, self.angle, 0)
    if self.properties.bob ~= 0.0 then
        local lift = math.sin(rm.time.elapsed() * self.properties.rate) * self.properties.bob
        self.transform.position = self.base + Vec3(0, lift, 0)
    end
end

return Script
