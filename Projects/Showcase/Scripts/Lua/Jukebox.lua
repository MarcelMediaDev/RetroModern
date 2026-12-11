-- Jukebox.lua: starts and stops the music of the object's Audio Source (a looping 3D sound on the Music bus). The
-- Music button of the HUD turns that whole bus up and down.
local Script = {}

function Script:onInteract(interactor)
    if rm.audio.isPlaying(self.gameObject) then
        rm.audio.stop(self.gameObject)
        rm.events.emit("toast", "JUKEBOX OFF")
    else
        rm.audio.play(self.gameObject)
        rm.events.emit("toast", "JUKEBOX ON")
    end
end

return Script
