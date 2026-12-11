-- Pickup.lua: a star, key or coin. The player takes it by touching it (the object has a trigger Collider). It plays a
-- sound, tells the other scripts through `rm.events` and goes away. While waiting it turns and floats.
local Script = {
    properties = {
        event = "starCollected", -- the event it emits, with `label` as the argument
        label = "",
        sound = "",
        volume = 1.0,
        spin = 70.0,
        bob = 0.12,
    },
}

function Script:onStart()
    self.angle = 0.0
    self.transform = self.gameObject:getTransform()
    self.base = self.transform.position
    self.taken = false
end

function Script:onUpdate(dt)
    self.angle = (self.angle + self.properties.spin * dt) % 360.0
    self.transform.rotation = Quat.fromEuler(0, self.angle, 0)
    local lift = math.sin(rm.time.elapsed() * 2.2) * self.properties.bob
    self.transform.position = self.base + Vec3(0, lift, 0)
end

function Script:onTriggerEnter(other)
    if self.taken then
        return
    end
    local player = rm.player.get()
    if player == nil or other ~= player then
        return
    end
    self.taken = true
    if self.properties.sound ~= "" then
        rm.audio.playOneShot(self.properties.sound, self.transform:worldPosition(), self.properties.volume)
    end
    rm.events.emit(self.properties.event, self.properties.label)
    self.gameObject:destroy()
end

return Script
