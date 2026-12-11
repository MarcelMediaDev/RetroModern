-- MusicToggle.lua: the Music button of the HUD. It mutes and unmutes the Music bus (the jukebox in the Audio Garden
-- plays on it) and writes the state on its label.
local Script = {}

function Script:onClick()
    local volume = rm.audio.getBusVolume("Music")
    local on = volume <= 0.0
    rm.audio.setBusVolume("Music", on and 1.0 or 0.0)
    local label = self.gameObject:getChildren()[1]
    if label ~= nil then
        label:setProperty("UiText", "text", on and "MUSIC ON" or "MUSIC OFF")
    end
end

return Script
