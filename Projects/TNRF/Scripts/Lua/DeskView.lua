-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/DeskView.lua
--  Description: Bind escaped fields and trusted children from the current desktop templates.
-- =====================================================================================================================

local templates={}
local View={}
local revision,original
local function compatible(previous,text)
    if text=="" then return false end
    for open,key,close in text:gmatch("([%[{]+)([%w_]+)([%]}]+)") do
        if not ((open=="[[" and close=="]]") or (open=="{" and close=="}")) then return false end
        if not previous:find(open..key..close,1,true) then return false end
    end
    return true
end

function View.load()
    local current=rm.screen.templateRevision and rm.screen.templateRevision() or 0
    if current==revision then return false end
    local replacement={}
    for _,name in ipairs({"overview","post","blank","boot","lock","off","patchnotice","rollup","control","power","desktop","recent","context","process","manager","performance","meter","splash","shortcut","task","window","menu","entry","tray","forecast","studio","voice",
        "member","mail","message","arcade","cabinet","lane","browser","loading","browsertab","gander","wire-header","wire-front","wire-story","files","file","place","crumb","choice","pad","prompt","dragfile",
        "lr-lootsplash","lr-login","lr-launch","lr-lfriend","lr-splash","lr-entry","lr-hub","lr-client","lr-friend","lr-tab","lr-home","lr-modes","lr-queue","lr-lobby",
        "lr-banner","lr-found","lr-gates","lr-select","lr-slot","lr-tile","lr-reconnect","lr-loading","lr-card","lr-own"}) do
        local text=rm.screen.template("Desktop/"..name..".html")
        assert(text~="", "Missing desktop template "..name)
        if original and not compatible(original[name],text) then
            revision=current
            print("Rejected incompatible desktop template "..name..". Update the controller to supply new fields.")
            return false
        end
        replacement[name]=text
    end
    original=original or replacement
    templates,revision=replacement,current
    return true
end

-- Double brackets splice trusted children. Single braces always escape values,
-- including quotes in attributes. Never interpret inserted text as a template.
function View.html(name,fields)
    return (templates[name]:gsub("([%[{]+)([%w_]+)([%]}]+)",function(open,key,close)
        local value=assert(fields[key],"Missing "..name.." field "..key)
        if open=="[[" and close=="]]" then return value end
        assert(open=="{" and close=="}")
        return (tostring(value):gsub("&","&amp;"):gsub("<","&lt;"):gsub(">","&gt;"):gsub('"',"&quot;"))
    end))
end
return View
