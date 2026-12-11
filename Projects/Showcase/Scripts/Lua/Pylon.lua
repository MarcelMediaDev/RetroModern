-- Pylon.lua: one of the six pillars around the monument. It takes the gold material when the star of its pavilion
-- is found (the `starCollected` event carries the pavilion's name).
local Script = {
    properties = {
        star = "",
        litMaterial = "",
        title = "",
        body = "",
    },
}

function Script:onStart()
    local pylon = self
    rm.events.on("starCollected", function(label)
        if label == pylon.properties.star then
            local object = pylon.gameObject
            for _, slot in ipairs({ "top", "sides", "bottom", "trim" }) do
                object:setProperty("SurfaceMaterials", slot, pylon.properties.litMaterial)
            end
        end
    end)
end

function Script:onFocus()
    rm.events.emit("info", self.properties.title, self.properties.body)
end

function Script:onUnfocus()
    rm.events.emit("infoClear", self.properties.title)
end

return Script
