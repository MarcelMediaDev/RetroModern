-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Pocket.lua
--  Description: Chapter One handset, message delivery and offline apps. The phone owns input only while raised.
-- =====================================================================================================================

local View = require("PocketView")
local Web=require("NightWeb")
local Pocket = {}

-- Author bubbles at their intended reading width. A fourth field gives a second line and no sender means Marcel.
local earlier = {
    {"JP", "Has he pushed the build?", 279},
    {nil, "It's compiling.", 165},
    {"FB", "So that's a no.", 174},
    {"JH", "Put the kettle on.", 207}
}
local arrival = {
    {"FA", "Marcel. Blue light outside?", 283},
    {"JH", "Mine's pink. Has it got wings?", 309},
    {"GN", "Mine knocked.", 176}
}
local first = {
    {nil, "Mine came straight through.", 305},
    {nil, "Do we let them in?", 213}
}
local answer = {
    {"FB", "Through double glazing?", 261},
    {"FB", "Bit late. Mine's in the bath.", 283}
}
local mail = {"JP", "All six of us got the", 225, "same email."}
local desk = {"FA", "Check your PC.", 206, "Won't open here."}
local question = {"GN", "Marcel, what did you click?", 288}
local signature = {
    {nil, "I only signed for it.", 205},
    {nil, "Nothing legally binding.", 257}
}
local witness = {
    {"JH", "Mine just took a photo of me.", 310},
    {"JP", "Mine's underlined 'binding'.", 291}
}
local side = {
    {"FA", "Is Josh in here?", 183},
    {"GN", "No, it's just us three.", 228},
    {"FA", "Good. Love the logo.", 226},
    {"GN", "Quick question. Are we dead?", 311},
    {"FA", "Still got backache,", 216, "so I doubt it."}
}
local aside = {
    {nil, "I'll check my pulse.", 211},
    {nil, "Feels a bit damp for Heaven.", 301}
}
local asideAnswer = {
    {"GN", "Any idea where mine is?", 262},
    {"FA", "Fair point. It's still Worcester.", 308}
}

local function add(p, channel, line, when)
    local thread = p.threads[channel]
    thread[#thread+1] = {line=line, at=when}
end

local function start(s)
    local p = {
        threads={{count=0, unread=0}, {count=0, unread=0}}, time=0, channel=1, scroll=0, choice=1,
        page="chat", home=1, selected=1, dirty=true, checks={}, city=1, elapsed=0, calc={text="0"}
    }
    Web.init(p,s,true)
    p.services={}
    p.recents={1}
    p.previews,p.resume={},{[1]={page="chat",selected=1}}
    p.laps,p.lapCount,p.lastLap={},0,0
    s.pocket = p
    for _, line in ipairs(earlier) do add(p, 1, line, -8) end
    for _, line in ipairs(side) do add(p, 2, line, -8) end
    for i, line in ipairs(arrival) do add(p, 1, line, 1+(i-1)*2.4) end
    return p
end

local function replies(s,p)
    if p.channel == 2 then
        if not p.aside then return aside end
    elseif not s.replied then return first
    elseif s.accepted and not s.done then return signature end
end

local function send(s,p,choices,i)
    add(p, p.channel, choices[i], p.time)
    if choices == first then
        s.replied = true
        add(p, 1, answer[i], p.time+1.25)
        add(p, 1, mail, p.time+3.65)
        add(p, 1, desk, p.time+5.95)
    elseif choices == signature then
        s.done = true
        add(p, 1, witness[i], p.time+1.6)
        add(p, 1, {"FA", "Found us on the news.", 256}, p.time+4.8)
        add(p, 1, {"FA", "wire.local/1", 169, nil, "wire/1"}, p.time+5.75)
    else
        p.aside = true
        add(p, 2, asideAnswer[i], p.time+1.35)
    end
    p.choice, p.scroll = 1, 0
end

local function visit(p,page,channel)
    p.page, p.selected, p.dirty = page, 1, true
    p.navFocus,p.focusIcon,p.immersive,p.controls,p.rail=nil,nil,nil,nil,nil
    if channel then
        p.channel, p.choice, p.scroll = channel, 1, 0
        p.threads[channel].unread = 0
    end
    p.banner = nil
end

-- Catch up to the opening question on early access. Leave later messages paced, including while the PC is in use.
local function deliver(p,u,open)
    if p.banner and p.time >= p.bannerUntil then p.banner, p.dirty = nil, true end
    for channel, thread in ipairs(p.threads) do
        local reading = open and p.page == "chat" and p.channel == channel
        if reading then thread.unread = 0 end
        for i = thread.count+1, #thread do
            local message = thread[i]
            local catchUp = reading and channel == 1 and i <= #earlier+#arrival
            if message.at > p.time and not catchUp then break end
            thread.count, p.dirty = i, true
            if reading and p.scroll == 0 and message.at >= 0 and not catchUp then p.arrived = message end
            if p.channel == channel and p.scroll > 0 then p.scroll = p.scroll+1 end
            if message.line[1] and message.at >= 0 and not catchUp then
                if not p.muted then u.sound("ping") end
                if not reading then
                    thread.unread = thread.unread+1
                    if open and not p.muted then p.banner, p.bannerUntil = channel, p.time+3.5 end
                end
            end
        end
    end
end

local function calculate(c,key)
    if key == "AC" or c.text == "Error" then
        c.text, c.pending, c.left, c.replace = "0", nil, nil, nil
        if key == "AC" then return end
    end
    if tonumber(key) or key == "." then
        if c.replace then c.text, c.replace = "0", nil end
        if key == "." and string.find(c.text, ".", 1, true) then return end
        if #c.text+#key > 9 then return end
        c.text = (c.text == "0" and key ~= "." and "" or c.text)..key
        return
    end
    local value = tonumber(c.text)
    if key == "%" or key == "+/-" then
        value = key == "%" and value/100 or -value
        c.replace = false
    else
        if c.pending and not c.replace then
            if c.pending == "+" then value = c.left + value
            elseif c.pending == "-" then value = c.left - value
            elseif c.pending == "x" then value = c.left * value
            elseif value == 0 then c.text = "Error"; return
            else value = c.left / value end
        end
        c.left, c.pending, c.replace = value, key, true
        if key == "=" then c.pending = nil end
    end
    c.text = string.format("%.8g",value)
    if string.find(c.text, "e") then c.replace = true end
end

local function pressed(key,button)
    return rm.input.wasKeyPressed(key) or rm.input.wasGamepadPressed(button)
end

local function move(index,step,count)
    return (index-1+step)%count+1
end

local function remember(p,index)
    for j,id in ipairs(p.recents) do
        if id==index then table.remove(p.recents,j) break end
    end
    table.insert(p.recents,1,index)
    if p.recents[5] then
        local evicted=p.recents[5]
        p.previews[evicted],p.resume[evicted],p.recents[5]=nil,nil,nil
    end
    p.home=index
end

local function openService(p,index,url)
    remember(p,index)
    local site=View.apps[index][1]
    p.services[site]=p.services[site] or Web.app(p,site)
    p.activeService=p.services[site]
    if url then Web.go(p.activeService,url) end
    p.activeService.top=true
    visit(p,"native")
end

local function findInput(p,action,key)
    if not action then
        if key("Enter") or rm.input.wasGamepadPressed("South") then action="best"
        elseif key("Backspace") then action=p.query=="" and "home" or "erase"
        elseif key("Space") then action="space"
        elseif rm.input.wasGamepadPressed("East") then action="home"
        else
            local dir=(pressed("Left","DpadLeft") or pressed("Up","DpadUp")) and -1
                or (pressed("Right","DpadRight") or pressed("Down","DpadDown")) and 1 or 0
            if dir~=0 then
                p.selected=move(p.selected,dir,#View.matches(p)+1)
                p.dirty=true
                return
            end
            for k in ("abcdefghijklmnopqrstuvwxyz"):gmatch(".") do
                if key(k) then action="key"..k break end
            end
        end
    end
    if not action then return end
    if action=="best" then
        local id=View.matches(p)[p.selected]
        return id and "app"..id or "lookup"
    end
    if action=="erase" then p.query=p.query:sub(1,-2)
    elseif action=="space" then p.query=(p.query.." "):sub(1,20)
    elseif action:match("^key%a$") then p.query=(p.query..action:sub(-1)):sub(1,20)
    else return action end
    p.dirty,p.selected=true,1
end

local function toggle(p,index)
    if index==1 then
        p.muted=not p.muted
        if p.muted then p.banner=nil end
    elseif index==2 then
        p.photoWall=nil
        p.sunset=not p.sunset
    elseif index==4 then p.reduce=not p.reduce
    else visit(p,"lock") end
end

local function activate(s,p,action)
    if action=="controls" then
        p.controls=not p.controls
        return
    elseif action:match("^toggle%d") then
        toggle(p,tonumber(action:sub(-1)))
        return
    elseif action=="switcher" then
        visit(p,"recent")
        return
    elseif action=="previous" or action=="nextApp" then
        local prev=p.selected
        p.selected=math.min(#p.recents,math.max(1,prev+(action=="previous" and -1 or 1)))
        if not p.reduce then
            p.rail={at=p.time,x=(p.selected-prev)*304+(p.slide or 0)}
        end
        return
    elseif action=="resume" then
        local index=p.recents[p.selected]
        local state=p.resume[index]
        if state then
            remember(p,index)
            if state.page=="native" then openService(p,index)
            else visit(p,state.page) end
            p.selected=state.selected
            return
        end
        action="quick"..index
    elseif action=="mailPage" then p.selected=p.selected<6 and 6 or 1 return
    elseif action=="expand" then p.immersive=not p.immersive return
    elseif action=="wallpaper" then
        p.photoWall,p.sunset=p.selected,false
        return
    elseif action:match("^day%d") then p.day=tonumber(action:sub(4)) return
    elseif action=="resumeClock" then action="quick5" end
    local quick=action:match("^quick(%d+)$") or action:match("^widget(%d+)$")
    if quick then p.controls=nil action=quick end
    if action == "home" or action == "inbox" or action == "lock" then
        visit(p,action)
    elseif action=="find" then
        p.query=""
        visit(p,"finder")
    elseif action=="lookup" then
        remember(p,7)
        Web.action(p,"search")
        if p.query~="" then
            p.typing=p.query
            Web.action(p,"submit")
        end
        visit(p,"web")
    elseif action:sub(1,4) == "url:" then
        local url=action:sub(5)
        local site=url:match("^%w+")
        for i,app in ipairs(View.apps) do
            if app[4] and app[1]==site then
                openService(p,i,url)
                return
            end
        end
        remember(p,7)
        Web.openLink(p,url)
        visit(p,"web")
    elseif action == "close" then
        return true
    elseif action == "thread1" or action == "thread2" then
        remember(p,1)
        visit(p,"chat",action == "thread1" and 1 or 2)
    elseif not quick and p.page == "chat" then
        local choices = replies(s,p)
        if action == "older" then p.scroll = math.max(0,math.min(p.scroll+1,p.threads[p.channel].count-4))
        elseif action == "newer" then p.scroll = math.max(0,p.scroll-1)
        elseif action == "latest" then p.scroll = 0
        elseif choices and (action == "reply1" or action == "reply2") then
            send(s,p,choices,action == "reply1" and 1 or 2)
        end
    else
        local index = tonumber(action)
        if not index then return end
        if quick or p.page == "home" or p.page=="finder" then
            local app=View.apps[index]
            if app[4] then
                openService(p,index)
                return
            end
            remember(p,index)
            if index==9 then Web.readMail(p) end
            visit(p,app[1])
        elseif p.page=="post" then
            local item=View.mail(p)[index]
            if item and item[3] then return activate(s,p,"url:"..item[3]) end
        elseif p.page=="photos" then p.selected=index
        elseif p.page=="calendar" then remember(p,1) visit(p,"chat",1)
        elseif p.page=="files" then
            if p.net.data["file"..index] then
                remember(p,7)
                Web.openLink(p,"gander/file"..index)
                visit(p,"web")
            elseif not p.net.data.file1 then remember(p,7) visit(p,"web") end
        elseif p.page == "settings" then
            toggle(p,index)
        elseif p.page == "notes" then p.checks[index] = not p.checks[index]
        elseif p.page == "weather" then p.city = 3-p.city
        elseif p.page == "clock" then
            if index == 1 then p.running = not p.running
            elseif p.running then
                table.insert(p.laps,1,p.elapsed-p.lastLap)
                p.laps[6]=nil
                p.lastLap,p.lapCount=p.elapsed,p.lapCount+1
            else p.elapsed,p.laps,p.lapCount,p.lastLap=0,{},0,0 end
        elseif p.page == "calculator" then calculate(p.calc,View.keys[index])
        elseif p.page == "inbox" then visit(p,"chat",index) end
    end
end

local function controls(s,p,u)
    local action = u.action ~= "" and u.action or nil
    local key = rm.input.wasKeyPressed
    if action then p.focusIcon,p.navFocus=nil,nil end
    if p.controls then
        if pressed("Backspace","East") or pressed("Home","West") then action="controls" end
        if not action then return end
    elseif p.page=="recent" then
        if pressed("Left","DpadLeft") or key("A") then action="previous"
        elseif pressed("Right","DpadRight") or key("D") then action="nextApp"
        elseif pressed("Enter","South") then action="resume"
        elseif pressed("Backspace","East") or pressed("Home","West") then action="home" end
        if not action then return end
    elseif p.page=="finder" then
        action=pressed("Home","West") and "home" or findInput(p,action,key)
        if not action then return end
        local index=action:match("^app(%d+)$")
        p.dirty=true
        u.sound("tap")
        local leave=activate(s,p,index or action)
        if p.page~="finder" then View.transition(p,"finder",p.page) end
        return leave
    end
    if p.page=="web" and not action and Web.keys(p) then p.dirty=true return end
    if not action and pressed("Backspace","East") then
        if p.page == "chat" or p.page == "home" or p.page == "lock" then return true end
        if p.page=="native" and Web.back(p.activeService) then
            p.dirty=true
            return
        end
        action = "home"
    elseif not action and pressed("Home","West") then action = rm.input.isKeyDown("LeftShift") and "switcher" or "home"
    elseif key("L") then action = "lock" end

    local submit = pressed("Enter","South") or key("Space")
    local dx = (pressed("Left","DpadLeft") or key("A")) and -1
        or (pressed("Right","DpadRight") or key("D")) and 1 or 0
    local dy = (pressed("Up","DpadUp") or key("W")) and -1
        or (pressed("Down","DpadDown") or key("S")) and 1 or 0
    if (p.page=="web" or p.page=="native") and (not action or action:sub(1,4)=="web:") then
        if not action and dx==0 and dy==0 and not submit then return end
        local view=p.page=="native" and p.activeService or p
        Web.input(view,action or "",dx,dy,submit)
        p.dirty=true
        if view.external then
            action="url:"..view.external
            view.external=nil
        elseif view.dismiss then
            view.dismiss=nil
            action="home"
        else return end
    end
    if not action then
        if dx~=0 or dy~=0 then p.navFocus=true end
        if p.page == "chat" then
            local _, wheel = rm.input.mouseWheel()
            if dx ~= 0 then action = "thread"..(3-p.channel)
            elseif wheel > 0 or pressed("PageUp","LeftShoulder") then action = "older"
            elseif wheel < 0 or pressed("PageDown","RightShoulder") then action = "newer"
            elseif submit then
                if p.scroll > 0 then action = "latest"
                elseif replies(s,p) then action = "reply"..p.choice
                else action = "close" end
            elseif dy ~= 0 and replies(s,p) then
                p.choice, p.dirty = 3-p.choice, true
            end
        elseif p.page == "lock" then
            if submit then action = "home" end
        elseif p.page == "home" then
            if submit then action = tostring(p.home)
            elseif dx ~= 0 or dy ~= 0 then
                p.home, p.dirty, p.focusIcon = View.moveHome(p.home,dx,dy), true, true
            end
        elseif submit and p.page=="calendar" and p.day and p.day~=17 and p.day~=18 then return
        elseif submit then action = tostring(p.selected)
        elseif dx ~= 0 or dy ~= 0 then
            if p.page=="calendar" then
                local day=p.day or (p.time>=60 and 18 or 17)
                action="day"..move(day,dx+dy*7,31)
            elseif p.page == "weather" then action = "1"
            else
                local step = dx+dy*(p.page == "calculator" and 4 or p.page=="photos" and 3 or 1)
                p.selected, p.dirty = move(p.selected,step,p.page=="post" and #View.mail(p) or View.counts[p.page]), true
            end
        end
    end

    if action and action ~= "" then
        p.dirty = true
        u.sound("tap")
        local from=p.page
        local old
        if from=="lock" and action=="home" then old=View.snapshot(p)
        elseif from~="home" and from~="lock" and from~="recent" and
            ((from=="post" or from=="files" or from=="calendar") and tonumber(action) or action=="home" or action=="switcher" or action=="find" or action=="resumeClock" or
            action:match("^quick") or action:match("^url:") or action:match("^thread")) then
            old=View.snapshot(p,replies(s,p))
            local id=p.home
            p.resume[id]={page=from,selected=p.selected}
            -- Keep a bounded, non-interactive preview. No duplicate live web IDs.
            p.previews[id]=#old<=65536 and old:gsub(' id="[^"]*"',''):gsub(' data%-action="[^"]*"','') or nil
        end
        local leave=activate(s,p,action)
        if from~=p.page then View.transition(p,from,p.page,old,tonumber(action:match("^widget(%d+)$"))) end
        return leave
    end
end

-- The same physical screen stays live on the desk, but its lock screen never consumes player input.
function Pocket.idle(s,u)
    local p = s.pocket or start(s)
    p.flight,p.handle,p.controls,p.flick,p.settle=nil,nil,nil,nil,nil
    if not p.idle or p.dirty then
        u.show(View.render(p,"lock"))
        p.dirty, p.idle, p.banner, p.arrived = false, true, nil, nil
    end
end

-- Track movement on the glass. A press on an edge must never reach a link below it.
local function gesture(p,u)
    if p.controls then return end
    local x,y=u.mouseX,u.mouseY
    if u.click and u.down and y then
        if (y>=798 or p.page=="lock" and u.action=="home") and p.page~="finder" then
            p.handle={y=y,at=p.time,dist=0}
        elseif p.page=="recent" or p.page=="photos" and u.action=="expand" or
            p.page=="weather" and y>125 and y<696 then
            p.flick={x=x,dx=0,action=u.action}
        end
    end
    local h=p.handle
    if h then
        u.action=nil
        if y then h.dist=math.max(0,h.y-y) end
        if u.down then
            if h.dist>6 and not p.reduce and p.page~="home" and p.page~="recent" then
                if not h.drag then h.drag,p.dirty=true,true end
            end
            return
        end
        p.handle=nil
        p.dirty=true
        if h.drag and h.dist>=7 and h.dist<=62 then p.settle={at=p.time,y=h.dist*.75} end
        if p.page~="lock" and p.page~="recent" and p.time-h.at>.43 and h.dist<160 then
            u.action="switcher"
        elseif h.dist<7 or h.dist>62 then
            u.action="home"
            p.release=h.dist
        end
    elseif p.flick then
        local g=p.flick
        u.action=nil
        if x then g.dx=math.max(-290,math.min(290,x-g.x)) end
        if u.down then return end
        p.flick=nil
        if p.page=="recent" then p.slide=g.dx end
        if math.abs(g.dx)<35 then u.action=g.action or "home"
        elseif p.page=="recent" then u.action=g.dx<0 and "nextApp" or "previous"
        elseif p.page=="weather" then u.action="1"
        else u.action=tostring(move(p.selected,g.dx<0 and 1 or -1,6)) end
    end
end

function Pocket.update(s,dt,u,open)
    local p = s.pocket or start(s)
    local minute=math.floor(p.time/60)
    p.time = p.time+dt
    if minute~=math.floor(p.time/60) then p.dirty=true end
    if p.running then
        local before = math.floor(p.elapsed)
        p.elapsed = p.elapsed+dt
        if open and before ~= math.floor(p.elapsed) then p.dirty = true end
    end
    if s.accepted and not p.signed then
        p.signed = true
        local thread = p.threads[1]
        for _, message in ipairs(thread) do message.at = -8 end
        add(p, 1, question, p.time)
        p.flight,p.handle=nil,nil
        remember(p,1)
        visit(p,"chat",1)
    end
    local data=p.net.data
    if data.diFile and not p.seenMemo then
        p.seenMemo=true
        add(p,2,{"GN","Why is Heaven asking me",283,"to accept cookies?"},p.time+.7)
        add(p,2,{"FA","divine.local/staff",226,nil,"divine/staff"},p.time+2.5)
    end
    if data.delivery=="arrived" and not p.atDoor then
        p.atDoor=true
        add(p,1,{"JH","Your dinner's on my map.",286,"Why am I the driver?"},p.time+.4)
        add(p,1,{"JH","parcel.local",165,nil,"parcel"},p.time+2.15)
    elseif data.delivery~="arrived" then p.atDoor=nil end
    deliver(p,u,open)
    if not open then return false end
    if p.flight then
        p.flight.t = p.flight.t+dt
        if p.flight.t >= p.flight.duration then
            p.flight,p.dirty = nil,true
        end
    end
    -- Ignore taps on the moving layers, while Home and keyboard navigation
    -- can still interrupt the animation without losing input.
    if p.flight and u.action~="home" then u.action=nil end
    local view=p.page=="native" and p.activeService or p
    if not p.flight then gesture(p,u) end
    if (p.page=="web" or p.page=="native") and not p.flight and not p.controls and not p.handle and u.action~="controls" then Web.gesture(view,u)
    else view.swipe=nil end
    if controls(s,p,u) then return true end
    p.release,p.slide=nil,nil
    if not p.controls and (p.page=="web" or p.page=="native") then
        view=p.page=="native" and p.activeService or p
        if Web.tick(view,dt,u) then p.dirty=true end
    end
    if p.revision~=p.net.revision then p.revision,p.dirty=p.net.revision,true end
    if p.dirty then deliver(p,u,true) end
    if p.dirty or p.idle then
        u.show(View.render(p,p.page,replies(s,p)))
        p.dirty, p.idle, p.arrived = false, false, nil
    end
    if p.flight then
        p.settle,p.handle=nil,nil
        View.motion(p,u)
    elseif p.handle and p.handle.drag then
        local dist=math.min(310,p.handle.dist*.75)
        local shrink=p.page=="lock" and 0 or dist/1600
        u.place("surface",195*shrink,422*shrink-dist,1-shrink,1-shrink)
    elseif p.settle then
        local remaining=math.max(0,1-(p.time-p.settle.at)/.16)
        local dist=p.settle.y*remaining^3
        local shrink=p.page=="lock" and 0 or dist/1600
        u.place("surface",195*shrink,422*shrink-dist,1-shrink,1-shrink)
        if remaining==0 then p.settle,p.dirty=nil,true end
    end
    if p.page=="recent" and not p.reduce then
        if p.flick then
            u.place("rail",p.flick.dx,0,1,1)
        elseif p.rail then
            local lag=math.max(0,1-(p.time-p.rail.at)/.24)
            u.place("rail",p.rail.x*lag^3,0,1,1)
            if lag==0 then p.rail=nil end
        end
    end
    return false
end

return Pocket
