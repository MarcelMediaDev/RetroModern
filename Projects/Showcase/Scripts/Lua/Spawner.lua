-- Spawner.lua: on an Interactable. Each use makes a copy of the prepared object named in `template` (a switched-off
-- object kept in the scene) at the object named in `spawnAt`. It keeps at most `limit` copies and removes the oldest.
local Script = {
    properties = {
        template = "",
        spawnAt = "",
        limit = 10,
    },
}

function Script:onStart()
    self.copies = {}
end

function Script:onInteract(interactor)
    local template = rm.scene.find(self.properties.template)
    local place = rm.scene.find(self.properties.spawnAt)
    if template == nil or place == nil then
        rm.log.warn("Spawner: '" .. self.properties.template .. "' or '" .. self.properties.spawnAt .. "' is missing")
        return
    end
    local copy = template:clone(place:getTransform():worldPosition())
    self.copies[#self.copies + 1] = copy
    while #self.copies > self.properties.limit do
        local oldest = table.remove(self.copies, 1)
        if oldest:isValid() then
            oldest:destroy()
        end
    end
end

return Script
