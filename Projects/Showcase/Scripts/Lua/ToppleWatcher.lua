-- ToppleWatcher.lua: watches a pile of crates named "<prefix> 1" to "<prefix> <count>". When `needed` of them have been
-- knocked more than `distance` metres from where they stood, the star named in `star` appears.
local Script = {
    properties = {
        prefix = "Crate",
        count = 14,
        needed = 5,
        distance = 1.2,
        star = "Star Physics",
    },
}

function Script:onStart()
    self.crates = {}
    self.homes = {}
    for index = 1, self.properties.count do
        local crate = rm.scene.find(self.properties.prefix .. " " .. index)
        if crate ~= nil then
            self.crates[#self.crates + 1] = crate
            self.homes[#self.homes + 1] = crate:getTransform():worldPosition()
        end
    end
    self.star = rm.scene.find(self.properties.star)
    self.done = false
end

function Script:onUpdate(dt)
    if self.done or self.star == nil then
        return
    end
    local moved = 0
    for index, crate in ipairs(self.crates) do
        if crate:isValid() and crate:getTransform():worldPosition():distanceTo(self.homes[index]) > self.properties.distance then
            moved = moved + 1
        end
    end
    if moved >= self.properties.needed then
        self.done = true
        self.star.active = true
        rm.events.emit("toast", "THE PYRAMID FELL!")
    end
end

return Script
