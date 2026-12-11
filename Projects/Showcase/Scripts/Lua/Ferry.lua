-- Ferry.lua: a platform with a Scripted rigid body that glides to and fro along (dirX, dirZ), `range` metres to each
-- side of where it was placed. The player standing on it rides along.
local Script = {
    properties = {
        dirX = 1.0,
        dirZ = 0.0,
        range = 3.0,
        speed = 0.5, -- radians per second of the sine; one full there-and-back takes 2 pi / speed seconds
    },
}

function Script:onStart()
    self.transform = self.gameObject:getTransform()
    self.home = self.transform.position
    self.time = 0.0
end

function Script:onFixedUpdate(dt)
    self.time = self.time + dt
    local along = math.sin(self.time * self.properties.speed) * self.properties.range
    self.transform.position = self.home + Vec3(self.properties.dirX, 0, self.properties.dirZ) * along
end

return Script
