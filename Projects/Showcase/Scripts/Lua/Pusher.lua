-- Pusher.lua: a heavy block with a Scripted rigid body. Using it slides it `distance` metres along (dirX, dirZ), where
-- it shoves whatever stands there, waits a moment and slides back. A Scripted body follows its Transform and cannot
-- be pushed, so it is how to build pistons, doors and platforms.
local Script = {
    properties = {
        dirX = 0.0,
        dirZ = -1.0,
        distance = 3.0,
        speed = 3.5,
        wait = 1.5,
    },
}

function Script:onStart()
    self.transform = self.gameObject:getTransform()
    self.home = self.transform.position
    self.progress = 0.0 -- 0 at home, 1 at the far end
    self.state = "idle"
    self.pause = 0.0
end

function Script:onInteract(interactor)
    if self.state == "idle" then
        self.state = "out"
    end
end

function Script:onFixedUpdate(dt)
    local step = self.properties.speed * dt / self.properties.distance
    if self.state == "out" then
        self.progress = math.min(1.0, self.progress + step)
        if self.progress >= 1.0 then
            self.state = "wait"
            self.pause = self.properties.wait
        end
    elseif self.state == "wait" then
        self.pause = self.pause - dt
        if self.pause <= 0.0 then
            self.state = "back"
        end
    elseif self.state == "back" then
        self.progress = math.max(0.0, self.progress - step * 0.5)
        if self.progress <= 0.0 then
            self.state = "idle"
        end
    else
        return
    end
    local offset = Vec3(self.properties.dirX, 0, self.properties.dirZ) * (self.progress * self.properties.distance)
    self.transform.position = self.home + offset
end

return Script
