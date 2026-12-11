-- Hud.lua: the interface of the Showcase. It sits on the HUD canvas and listens to the events the rest of the world
-- sends through `rm.events`:
--   info(title, body)    an exhibit is in view: show its text
--   infoClear(title)     it left the view
--   objective(text)      replace the line at the top
--   starCollected(name)  a star was taken: count it, show a message, light the way to the next goal
--   toast(text)          a big message in the middle for a moment
local Script = {
    properties = {
        fanfare = "", -- the sound of the last star
        stars = 7,    -- how many there are
    },
}

local PAVILIONS = { "Shapes", "Light", "Physics", "Audio", "Lua", "Visual" }
local LINE_WIDTH = 50 -- characters that fit in the information panel

-- Breaks `text` into lines of at most `width` characters at the spaces; line breaks in the text are kept.
local function wrap(text, width)
    local lines = {}
    for paragraph in (text .. "\n"):gmatch("(.-)\n") do
        local line = ""
        for word in paragraph:gmatch("%S+") do
            if #line > 0 and #line + #word + 1 > width then
                lines[#lines + 1] = line
                line = word
            elseif #line > 0 then
                line = line .. " " .. word
            else
                line = word
            end
        end
        lines[#lines + 1] = line
    end
    return table.concat(lines, "\n")
end

local function setText(object, text)
    object:setProperty("UiText", "text", text)
end

function Script:onStart()
    local hud = self
    local find = rm.scene.find
    self.starsText = find("Stars Text")
    self.objectiveText = find("Objective Text")
    self.infoPanel = find("Info Panel")
    self.infoTitle = find("Info Title")
    self.infoBody = find("Info Body")
    self.toast = find("Toast")
    self.victory = find("Victory Panel")
    self.found = {}
    self.count = 0
    self.shownTitle = nil
    self.toastLeft = 0.0

    rm.events.on("info", function(title, body)
        hud.shownTitle = title
        setText(hud.infoTitle, string.upper(title))
        setText(hud.infoBody, wrap(body, LINE_WIDTH))
        hud.infoPanel.active = true
    end)
    rm.events.on("infoClear", function(title)
        if hud.shownTitle == title then
            hud.shownTitle = nil
            hud.infoPanel.active = false
        end
    end)
    rm.events.on("objective", function(text)
        setText(hud.objectiveText, text)
    end)
    rm.events.on("toast", function(text)
        hud:showToast(text)
    end)
    rm.events.on("starCollected", function(name)
        hud:onStar(name)
    end)
end

function Script:showToast(text)
    setText(self.toast, text)
    self.toast.active = true
    self.toastLeft = 2.6
end

function Script:remaining()
    local left = {}
    for _, name in ipairs(PAVILIONS) do
        if not self.found[name] then
            left[#left + 1] = name
        end
    end
    return left
end

function Script:onStar(name)
    if self.found[name] then
        return
    end
    self.found[name] = true
    self.count = self.count + 1
    local total = math.floor(self.properties.stars)
    setText(self.starsText, "STARS " .. self.count .. "/" .. total)
    self:showToast("STAR " .. self.count .. "/" .. total .. ": " .. string.upper(name))

    local left = self:remaining()
    if name == "Final" then
        setText(self.objectiveText, "You found them all. Well done!")
        self.victory.active = true
        local player = rm.player.get()
        if self.properties.fanfare ~= "" and player ~= nil then
            rm.audio.playOneShot(self.properties.fanfare, player:getTransform():worldPosition(), 1.0)
        end
    elseif #left == 0 then
        setText(self.objectiveText, "All six done! The last star is at the monument.")
        local final = rm.scene.find("Star Final")
        if final ~= nil then
            final.active = true
        end
    else
        setText(self.objectiveText, "Still to find: " .. table.concat(left, ", "))
    end
end

function Script:onUpdate(dt)
    if self.toastLeft > 0.0 then
        self.toastLeft = self.toastLeft - dt
        if self.toastLeft <= 0.0 then
            self.toast.active = false
        end
    end
end

return Script
 