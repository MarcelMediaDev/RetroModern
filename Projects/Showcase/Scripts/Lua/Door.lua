-- Door.lua: a sliding door with a Scripted rigid body. It is locked until the `keyFound` event arrives. Using it then
-- slides it up `height` metres, or down again.
local Script = {
    properties = {
        height = 3.0,
        speed = 2.5,
        sound = "",
    },
}

function Script:onStart()
    self.transform = self.gameObject:getTransform()
    self.closedAt = self.transform.position
    self.locked = true
    self.open = false
    self.lift = 0.0
    local door = self
    rm.events.on("keyFound", function()
        door.locked = false
        rm.events.emit("toast", "YOU FOUND THE KEY!")
    end)
end

function Script:onInteract(interactor)
    if self.locked then
        rm.events.emit("toast", "LOCKED. FIND THE KEY OUTSIDE.")
        return
    end
    self.open = not self.open
    if self.properties.sound ~= "" then
        rm.audio.playOneShot(self.properties.sound, self.transform:worldPosition(), 1.0)
    end
end

function Script:onFixedUpdate(dt)
    local target = self.open and self.properties.height or 0.0
    if self.lift == target then
        return
    end
    local step = self.properties.speed * dt
    if self.lift < target then
        self.lift = math.min(target, self.lift + step)
    else
        self.lift = math.max(target, self.lift - step)
    end
    self.transform.position = self.closedAt + Vec3(0, self.lift, 0)
end

return Script
