-- Exhibit.lua: an object the player can look at. While it is in view (and within reach) the HUD shows its title and
-- text. Put it on any object with an Interactable; the two settings are set per object in the Inspector.
local Script = {
    properties = {
        title = "Exhibit",
        body = "",
    },
}

function Script:onFocus()
    rm.events.emit("info", self.properties.title, self.properties.body)
end

function Script:onUnfocus()
    rm.events.emit("infoClear", self.properties.title)
end

return Script
