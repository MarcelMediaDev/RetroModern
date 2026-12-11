-- LightPuzzle.lua: waits until all the lamps named in `lights` (separated by commas) are on, then shows the star named
-- in `star`. It looks at the lamps every frame, so it does not matter how they were switched.
local Script = {
    properties = {
        lights = "Light Red,Light Green,Light Blue",
        star = "Star Light",
    },
}

function Script:onStart()
    self.lamps = {}
    for name in string.gmatch(self.properties.lights, "[^,]+") do
        local lamp = rm.scene.find(name)
        if lamp ~= nil then
            self.lamps[#self.lamps + 1] = lamp
        end
    end
    self.star = rm.scene.find(self.properties.star)
    self.done = false
end

function Script:onUpdate(dt)
    if self.done or self.star == nil then
        return
    end
    for _, lamp in ipairs(self.lamps) do
        if not lamp.active then
            return
        end
    end
    self.done = true
    self.star.active = true
    rm.events.emit("toast", "ALL THREE LIGHTS ARE ON!")
end

return Script
