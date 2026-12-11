-- Footsteps.lua: on the player. Plays a step sound every couple of metres while it walks on the ground.
local Script = {
    properties = {
        sound = "",
        stride = 2.1,   -- metres between two steps
        volume = 0.5,
    },
}

function Script:onStart()
    self.travelled = 0.0
end

function Script:onUpdate(dt)
    local state = rm.physics.getCharacterState(self.gameObject)
    if state == nil or not state.onGround then
        return
    end
    local speed = Vec3(state.velocity.x, 0, state.velocity.z):length()
    if speed < 0.5 then
        return
    end
    self.travelled = self.travelled + speed * dt
    if self.travelled >= self.properties.stride then
        self.travelled = self.travelled - self.properties.stride
        if self.properties.sound ~= "" then
            rm.audio.playOneShot(self.properties.sound, self.gameObject:getTransform():worldPosition(), self.properties.volume)
        end
    end
end

return Script
