-- EventButton.lua: a button that sends the event named in `event` when it is used. Scripts that listen to the event
-- (rm.events.on) react, so the button needs to know nothing about them.
local Script = {
    properties = {
        event = "elevator",
        sound = "",
    },
}

function Script:onInteract(interactor)
    if self.properties.sound ~= "" then
        rm.audio.playOneShot(self.properties.sound, self.gameObject:getTransform():worldPosition(), 0.8)
    end
    rm.events.emit(self.properties.event)
end

return Script
