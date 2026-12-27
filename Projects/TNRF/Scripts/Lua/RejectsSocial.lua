-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Scripts/Lua/RejectsSocial.lua
--  Description: Local friends, match invitations and season rewards.
-- =====================================================================================================================
local friends=require("LootClient").friends
local Social={}
local answers={
    "One game. If I say that again, unplug my router.",
    "I can jungle. Just need to find the actual jungle.",
    "Tell Josh I am not swapping. Either Josh.",
    "Two minutes. My mouse is updating.",
    "Just top four in Tactics. Out of four.",
    "Away from keyboard. Sent from my keyboard."
}
local function action(key,label)
    return '<div class="soAction" data-action="12:so:'..key..'">'..label..'</div>'
end
local function panel(title,body)
    return '<div class="soDismiss" data-action="12:so:close"></div><div class="soPanel"><div class="soHeader">'..
        title..'<span data-action="12:so:close">X</span></div>'..body..'</div>'
end
local function row(label,text)
    return '<div class="soRow"><b>'..label..'</b><div>'..text..'</div></div>'
end
local suggestions={"Bin Day Barry","ParkingFine","Gull Enjoyer"}
local ranges={"A - F","G - L","M - R","S - Z"}
function Social.draw(l)
    local v=l.panel
    if not v then return "" end
    if v=="friend" then
        local i=l.contact
        local f=friends[i]
        local history=l.messages and l.messages[i]
        local body='<div class="soBio"><img src="art/lr/av-'..f[2]..'.png"/>'..f[3]..'</div>'
        if history then
            body=body..row("You",history)
            if answers[i] then body=body..row(f[1],history=="Good game!" and "Were we in the same match?" or answers[i])
            else body=body..row("Offline","Queued for delivery") end
        end
        return panel(f[1],body..action("ping","One more?")..action("gg","Good game!"))
    elseif v=="search" then
        local body=""
        for i,name in ipairs(ranges) do body=body..action("range:"..i,name) end
        for i,f in ipairs(friends) do
            local initial=f[1]:byte()
            local n=initial<=70 and 1 or initial<=76 and 2 or initial<=82 and 3 or 4
            if n==(l.range or 1) then body=body..action("friend:"..i,f[1]) end
        end
        return panel("Find a friend",body)
    elseif v=="addfriend" then
        local body=row("Recently played","Send a friend request")
        for i,name in ipairs(suggestions) do
            body=body..action("add:"..i,name..(l.requests and l.requests[i] and "  /  Sent" or "  +"))
        end
        return panel("Add friends",body)
    elseif v=="missions" then
        return panel("Daily missions",row("Clocking in","Sign in to the client   1 / 1")..
            (l.claimed and row("Reward collected","+ 150 crystals") or action("claim","Claim 150 crystals"))..
            row("A civil evening","Win without blaming the jungle   0 / 1")..row("Council business","Play as Sir Binlid   0 / 3"))
    elseif v=="bell" then
        return panel("Notifications",row("Ranked maintenance","Queues close at 03:00. Your loss streak will be preserved.")..
            row("Loot Games","We have updated the terms you accepted without reading.")..action("notes","Read patch notes"))
    elseif v=="mic" then
        return panel("Party voice",row("Default input",l.muted and "Muted" or "Open mic")..action("toggle",l.muted and "Unmute" or "Mute microphone"))
    elseif v=="bug" then
        return panel("Report a bug",l.reported and row("Ticket 404","Filed under intended behaviour.") or
            action("report","Missing rewards")..action("report","Invisible opponents")..action("report","My team"))
    elseif v=="help" then
        return panel("Player support",row("Connection issues","Close the game window and choose Reconnect in the client.")..
            action("notes","Patch 26.24")..action("bug","Report a bug"))
    end
    return ""
end
function Social.command(l,a)
    local id=tonumber(a:match(":(%d+)$"))
    if a=="close" then l.panel=nil
    elseif a=="fold" then l.fold=not l.fold
    elseif a=="folder" then l.onlineOnly,l.fold=not l.onlineOnly,false
    elseif a=="list" then l.compact=not l.compact
    elseif a=="notes" then l.panel,l.tab=nil,"notes"
    elseif a=="report" then l.reported=true
    elseif a=="toggle" then l.muted=not l.muted
    elseif a=="claim" and not l.claimed then l.claimed,l.crystals=true,(l.crystals or 141000)+150
    elseif a=="chat" or (a:match("^friend:") and friends[id]) then
        l.contact,l.panel=id or l.contact or 1,"friend"
    elseif a=="ping" or a=="gg" then
        l.messages=l.messages or {}
        l.messages[l.contact]=a=="ping" and "One more?" or "Good game!"
    elseif a:match("^range:") then l.range=id
    elseif a:match("^add:") then
        l.requests=l.requests or {}
        l.requests[id]=true
    else
        if a=="bell" then l.notified=true end
        l.panel=l.panel~=a and a or nil
    end
end
return Social
