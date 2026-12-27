-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Scripts/Lua/DebtShow.lua
--  Description: Keep Crazy Wheel in its Debt365 tab and map the live picture onto Gander's window.
-- =====================================================================================================================

local Ledger = require("DebtLedger")
local Site = require("DebtSite")
local Show = {}

-- Borrow the maximised desktop footprint only when Gander was restored.
-- Window dragging and the native restore button still take precedence.
local function size(p,show,expanded)
    local w=p.windows[2]
    if expanded and not w.max then
        w.max,show.borrowed=true,true
    elseif not expanded and show.borrowed then
        w.max,show.borrowed=false,nil
    end
    show.theatre,show.resize=expanded,nil
    show.x,show.armed=nil,false
end

function Show.close(p,message)
    if p.debtShow then
        size(p,p.debtShow,false)
        rm.guest.focus(false)
        rm.guest.stop()
    end
    p.debtShow,p.debtRequest,p.debtError=nil,nil,message
end

local function onSite(t)
    local url=t.log[t.idx]
    return url=="debt365" or url:sub(1,8)=="debt365/"
end

-- Start the muted lobby feed while Gander resolves the site. A click just
-- expands the same feed, even if another Debt365 tab already has the player.
function Show.tune(p)
    local owner=p.tabs[p.tab]
    local join=p.debtRequest==owner
    p.debtRequest=nil
    if not (join or (not p.debtShow and not p.debtError and onSite(owner))) then return false end
    if p.page~=2 or not p.windows[2].open or p.windows[2].min or p.system or p.drag or p.motion
        or p.moving or p.typing or p.overview or p.dock or p.menu then return false end
    if not p.debtShow then
        if p.matchDisplay or p.matchHandoff or p.lr and p.lr.suspended then
            if join then p.debtError="Finish the League match before opening Crazy Wheel." end
            return join
        elseif p.cabinet or rm.guest.running() then
            if join then p.debtError="Close the other game before opening Crazy Wheel." end
            return join
        elseif not rm.guest.start("CrazyWheel") then
            p.debtError="The studio is unavailable. Try again later."
            return true
        end
        p.debtShow={age=0}
    end
    if join then
        local show=p.debtShow
        size(p,show,false)
        show.guide=nil
        show.tab,show.url,show.armed=owner,owner.log[owner.idx],false
        p.press,p.debtError=nil,nil
        p.webFocus,p.top,p.reveal=0,true,nil
    end
    return true
end

-- Drain the previous frame before a tab close or another game takes the slot.
function Show.receive(p,dt)
    local show=p.debtShow
    if not rm.guest.running() then
        Show.close(p,"The studio disconnected. Reopen the show to continue.")
        return true
    end
    local changed=false
    while true do
        local name,a,b,c,d,e,f,g=rm.guest.receive()
        if not name then break end
        if name=="cw.air" then
            -- The lobby strap is the only place that repeats the studio
            -- clock. Never rebuild the interactive player every second.
            if not show.phase then show.sentMute=nil end
            local tab=p.tabs[p.tab]
            if p.page==2 and not p.typing and (not show.live or
                (show.tab~=tab and tab.log[tab.idx]=="debt365/live")) then changed=true end
            show.live,show.phase,show.seconds=true,a,b
        else
            local ok,errorText=Ledger.receive(p,name,a,b,c,d,e,f,g)
            if not ok then
                Show.close(p,errorText)
                return true
            end
            if name=="cw.ready" then show.connected=true end
        end
    end
    if not show.live then
        show.age=show.age+dt
        if show.age>10 then
            Show.close(p,"The studio did not respond. Reopen the show to try again.")
            return true
        end
    end
    return changed
end

-- Gander scales the window with a transform. Guest picking reads the image's
-- layout rectangle in monitor pixels. Composite it beside the window at its
-- own depth so the picture and its hit box agree at every desktop scale.
function Show.picture(p,x,y,sx,sy)
    local show=p.debtShow
    if not show.live or show.muted then return "" end
    local function pixel(v) return math.floor(v+.5) end
    -- Account for the one-pixel window border and the slightly different
    -- vertical scale of maximised windows. Keep the image and hit test on
    -- the very same integer pixels, including the letterbox edges.
    local layout=Site.layout(show)
    local left,top=pixel(x+sx),pixel(y+(layout.bar+1)*sy)
    local width=pixel(x+(layout.width+1)*sx)-left
    local height=pixel(y+(layout.height+layout.bar+1)*sy)-top
    show.w,show.h=math.min(width,pixel(height*16/9)),math.min(height,pixel(width*9/16))
    show.x,show.y=left+(width-show.w)//2,top+(height-show.h)//2
    return string.format('<img src="guest.view" data-action="cwVideo" style="position:absolute;left:%dpx;top:%dpx;width:%dpx;height:%dpx;"/>',
        show.x,show.y,show.w,show.h)
end

function Show.inside(show,u)
    return show.live and not show.muted and show.x and u.mouseX and u.mouseY and u.mouseX>=show.x and u.mouseX<show.x+show.w
        and u.mouseY>=show.y and u.mouseY<show.y+show.h
end

function Show.sync(p,u,active)
    local show=p.debtShow
    local t,w=show.tab,p.windows[2]
    local site,player=false,false
    for _,tab in ipairs(p.tabs) do
        if onSite(tab) then
            site=true
            if tab==t and t.log[t.idx]==show.url then player=true end
        end
    end
    if not site or not w.open or p.matchHandoff or p.matchDisplay then
        Show.close(p)
        return true
    end
    local changed=false
    if not w.max then show.borrowed=nil end
    if show.leave or (t and not player) then
        size(p,show,false)
        show.guide=nil
        show.leave,show.tab,show.url=nil,nil,nil
        if t==p.tabs[p.tab] then p.webFocus,p.top,p.reveal=0,true,nil end
        changed=true
    elseif show.resize then
        size(p,show,not show.theatre)
        p.top,p.reveal=true,nil
        changed=true
    end
    -- The guest clock is independent of focus. Only the expanded, foreground
    -- player routes sound and clicks. A thumbnail can never accept a bet.
    local muted=not (active and p.page==2 and show.tab==p.tabs[p.tab] and not (p.dock or p.menu or p.system
        or w.min or w.ready or p.typing or p.overview or t.load or p.drag or p.tabDrag or p.motion
        or p.moving or p.fs.drag or p.dropMenu or (p.signIn and p.clock-p.signIn<.38)))
    if show.muted~=muted then
        show.muted,show.armed,show.x=muted,false,nil
        changed=true
    end
    if (show.connected or show.live) and show.sentMute~=muted and rm.guest.send("cw.mute",muted) then
        show.sentMute=muted
    end
    if show.live and not muted then
        local inside=Show.inside(show,u)
        -- Never start a bet with the click that opened, moved or resumed a tab.
        if not u.down and not rm.input.isMouseDown("Right") then show.armed=true
        elseif not inside then show.armed=false end
        if inside and show.armed and not (rm.input.isKeyDown("LeftCtrl") or rm.input.isKeyDown("RightCtrl")) then
            rm.guest.focus(true)
        end
    end
    return changed
end

return Show
