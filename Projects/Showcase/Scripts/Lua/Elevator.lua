-- Elevator.lua: a platform with a Scripted rigid body. When the `elevator` event arrives it goes to the other floor,
-- `rise` metres above or below where it was placed.
local Script = {
    properties = {
        rise = 3.6,
        speed = 1.6,
    },
}

function Script:onStart()
    self.transform = self.gameObject:getTransform()
    self.bottom = self.transform.position
    self.height = 0.0
    self.target = 0.0
    local lift = self
    rm.events.on("elevator", function()
        lift.target = (lift.target == 0.0) and lift.properties.rise or 0.0
    end)
end

function Script:onFixedUpdate(dt)
    if self.height == self.target then
        return
    end
    local step = self.properties.speed * dt
    if self.height < self.target then
        self.height = math.min(self.target, self.height + step)
    else
        self.height = math.max(self.target, self.height - step)
    end
    self.transform.position = self.bottom + Vec3(0, self.height, 0)
end

return Script
