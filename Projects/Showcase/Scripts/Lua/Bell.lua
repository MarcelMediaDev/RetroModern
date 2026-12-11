-- Bell.lua: a bell the player can ring. The sound comes from the object's own Audio Source (each bell has another
-- pitch). Ringing also tells the puzzle which bell it was through the `bellRung` event.
local Script = {
    properties = {
        index = 1,
    },
}

function Script:onInteract(interactor)
    rm.audio.stop(self.gameObject)
    rm.audio.play(self.gameObject)
    rm.events.emit("bellRung", self.properties.index)
end

return Script
