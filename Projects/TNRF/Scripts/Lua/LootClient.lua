-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Scripts/Lua/LootClient.lua
--  Description: The Loot Client on Marcel's PC: animated splash, sign-in, the patching launcher and the friends list.
--               Play hands off to the League of Rejects app, which runs in its own window.
-- =====================================================================================================================

local html=require("DeskView").html
local Loot={}

-- Marcel's Loot account friends: name, portrait, status, tone. League of Rejects shows the same list.
Loot.friends={
    {"FinAFK","dart","Online","on"},{"GeorgeOfTheJungle","badger","Online","on"},{"PBJosh","warden","Online","on"},
    {"JoshHandsOfStone","lollipop","Online","on"},{"Finlay","pylon","In Game · Tactics","game"},{"Lauren","seer","Away","away"},
    {"Uncle Gaz","off","Offline","off"},{"Nan's iPad","off","Offline","off"},{"Chippy Dave","off","Offline","off"},
    {"Kev From Work","off","Offline","off"},{"Big Sam","off","Offline","off"},{"Mr Hughes","off","Offline","off"},
}

local user,password="marcelplays",12
local patchTime=7
local patchLine="Downloading 3.4 GB of seagull voice lines..."
-- Seconds spent in each timed stage and its successor.
local timed={splash={2.35,"enter"},enter={.45,"login"},signing={1.3,"reveal"},reveal={.45,"launcher"},launching={2.5,"launcher"}}
local anims={enter="lrAnimIn",reveal="lrAnimIn"}
-- Stages drawn without the window frame, so the art floats over the desktop.
local ghost={splash=true,enter=true,reveal=true}

function Loot.open(p)
    if not p.loot then p.loot={stage="splash",t=0,user=0,pass=0,stay=true} end
end
function Loot.close(p) p.loot=nil end
function Loot.title() return "Loot Client" end
-- The window is styled before its content first draws, so no state yet means the opening splash.
function Loot.style(p)
    return (not p.loot or ghost[p.loot.stage]) and " lrGhost" or ""
end

local function playing(p) return p.windows[12].open end

local function step(p,dt)
    local l=p.loot
    l.t=l.t+dt
    local s=l.stage
    local span=timed[s]
    if span and l.t>=span[1] then
        if s=="signing" then p.lrRemember=l.stay end
        if s=="launching" then p.lootHandoff="minimise" end
        l.stage,l.t=span[2],0
        if l.stage=="enter" and p.lrRemember then l.stage="reveal" end
        return l.stage
    end
    if s=="login" then
        if l.typing=="user" then l.user=math.min(#user,l.user+dt*16) end
        if l.typing=="pass" then l.pass=math.min(password,l.pass+dt*20) end
        return s..math.floor(l.user)..":"..math.floor(l.pass)
    elseif s=="launcher" then
        if not p.lrPatched and l.t>=patchTime then p.lrPatched=true end
        return s..(p.lrPatched and "done" or "patching")..tostring(playing(p))
    end
    return s
end

function Loot.tick(p,dt)
    if not p.loot or not p.windows[11].open then return false end
    local mark=step(p,dt)
    if mark==p.loot.mark then return false end
    p.loot.mark=mark
    return true
end

local function login(l)
    local typed=math.floor(l.pass)
    local ready=math.floor(l.user)==#user and typed==password
    return html("lr-login",{anim=anims[l.stage] or "",user=user:sub(1,math.floor(l.user)),pass=string.rep("•",typed),
        userState=l.typing=="user" and "lrActive" or "",passState=l.typing=="pass" and "lrActive" or "",
        stay=l.stay and "on" or "",arrowState=ready and "" or "hidden",busy=l.stage=="signing" and "" or "hidden"})
end

local function friends()
    local online,offline={},{}
    for _,f in ipairs(Loot.friends) do
        local row=html("lr-lfriend",{state=f[4],avatar="av-"..f[2],name=f[1],status=f[3]})
        if f[4]=="off" then offline[#offline+1]=row else online[#online+1]=row end
    end
    return '<div class="lrLHead">Online '..#online..'</div>'..table.concat(online)..
        '<div class="lrLHead">Offline '..#offline..'</div>'..table.concat(offline)
end

local function launcher(p,l)
    local done=p.lrPatched
    local busy=l.stage=="launching"
    local live=playing(p) and not busy
    local ready=done and not busy and not live
    return html("lr-launch",{anim=anims[l.stage] or "",friends=friends(),
        playState=ready and "" or done and "off" or "off small",playImg=ready and "lplay" or "lplay-off",
        playIcon=ready and "i-play-dark" or "i-play-off",caretImg=ready and "lcaret" or "lcaret-off",
        caretIcon=ready and "i-caret-dark" or "i-caret-off",
        label=not done and "Updating" or live and "Playing" or "Play",
        bar=done and "" or '<div id="lrPatch" class="lrLBar"></div>',status=done and "" or patchLine,statusState=""})
end

-- Taskbar notifications can replace the desktop during a download. Keep
-- progress on the launcher clock, including the first frame after a redraw.
function Loot.progress(p,u)
    local l=p.loot
    if l and not p.lrPatched and not p.windows[11].min and (l.stage=="launcher" or l.stage=="reveal") then
        u.place("lrPatch",0,0,l.stage=="reveal" and .001 or math.max(.001,math.min(1,l.t/patchTime)),1)
    end
end

function Loot.draw(p)
    Loot.open(p)
    local l=p.loot
    local s=l.stage
    if s=="splash" then return html("lr-lootsplash",{})
    elseif s=="enter" or s=="login" or s=="signing" then return login(l) end
    return launcher(p,l)
end

-- `a` is the window-local action. Enter takes the screen's main action.
function Loot.command(p,a,enter)
    Loot.open(p)
    local l=p.loot
    if l.stage=="login" then
        local ready=math.floor(l.user)==#user and math.floor(l.pass)==password
        if a=="user" or a=="pass" then l.typing=a
        elseif a=="stay" then l.stay=not l.stay
        elseif (a=="signin" or enter) and ready then l.stage,l.t,l.typing="signing",0,nil
        elseif enter then l.typing=math.floor(l.user)<#user and "user" or "pass" end
    elseif l.stage=="launcher" and (a=="launch" or enter) and p.lrPatched then
        if playing(p) then p.lootHandoff="launch" else l.stage,l.t="launching",0 end
    end
    l.mark=nil
end

return Loot
