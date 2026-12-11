-- Teleport.lua: a button of the HUD that takes the player to the object named in `target`. Press Esc to free the mouse,
-- then click it.
local Script = {
    properties = {
        target = "Teleport Hub",
    },
}

function Script:onClick()
    local player = rm.player.get()
    local marker = rm.scene.find(self.properties.target)
    if player == nil or marker == nil then
        rm.log.warn("Teleport: no player or no '" .. self.properties.target .. "'")
        return
    end
    player:getTransform().position = marker:getTransform():worldPosition()
end

return Script
