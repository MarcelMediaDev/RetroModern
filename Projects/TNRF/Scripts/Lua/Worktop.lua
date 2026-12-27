-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Worktop.lua
--  Description: Window stack, pointer capture and taskbar on the physical desk monitor.
-- =====================================================================================================================

local View=require("DeskView")
local Web=require("NightWeb")
local DebtShow=require("DebtShow")
local Disk=require("DeskDrive")
local Desk=require("DeskItems")
local Explorer=require("Explorer")
local Pad=require("Notepad")
local Tasks=require("TaskManager")
local Studio=require("Highcastle")
local Shell={}
local System=require("Luma")
local Loot=require("LootClient")
local Rejects=require("Rejects")
local names={"Postbox","Gander","Arcade","Studio","Banter","File Explorer","Y","SlopTube","Task Manager","Notepad",
    "Loot Client","League of Rejects","Rejects - Game"}
local titles={"Inbox - marcel@tnrf.local - Postbox","Gander","Chip Run","Highcastle - RetroModern",
    "Banter","File Explorer","Y","SlopTube","Task Manager","Notepad","Loot Client","League of Rejects","Rejects - Game"}
local function caption(p,i)
    if i==10 then return Pad.title(p) end
    if i==11 then return Loot.title(p) end
    if i==12 then return Rejects.title(p) end
    if i==3 and p.cabinet then return "Spin - engine test" end
    if i==6 then return p.fs.nodes[p.fs.dir].name.." - File Explorer" end
    return titles[i]
end
local html=View.html
local icons={"post","web","arcade","studio","voice","files","y","slop","pc-jobs","notes","loot","rejects","match"}
-- Apps that draw their own splash instead of the generic launch screen.
local function ownSplash(i) return i==6 or i==9 or i==10 or i==11 or i==12 or i==13 end
local startApps={1,2,7,8,3,4,5,6,11}
local maxTasks=10
local taskArt={[2]="desk-gander.png",[4]="desk-studio.png",[5]="desk-banter.png"}
local walls={"wall","sky","gate","station","town","rain","os-dawn"}
local width,height,bar=1280,672,42
local function clamp(x,limit) return math.max(0,math.min(x,limit)) end
-- Match desktop.css including margins. Start and Task View flank Search.
local pitch,searchWidth=44,248
local function taskLeft(count)
    return (width-searchWidth-(count+2)*pitch)//2
end
-- Pinned apps in pin order, then running unpinned apps, up to the limit.
local function visible(p)
    local list,seen={},{}
    for _,i in ipairs(p.pins) do list[#list+1],seen[i]=i,true end
    for i=1,#names do
        if not seen[i] and p.windows[i].open then list[#list+1]=i end
    end
    for n=#list,1,-1 do
        if #list<=maxTasks then break end
        if not p.windows[list[n]] or not p.windows[list[n]].open then table.remove(list,n) end
    end
    for n=#list,1,-1 do
        if #list<=maxTasks then break end
        local id=list[n]
        if id~=12 and id~=13 and id~=p.page then table.remove(list,n) end
    end
    return list
end
local function indexOf(list,i)
    for n,id in ipairs(list) do if id==i then return n end end
end
-- Centre the last frame on the running indicator. Apps over the limit shrink into the middle of the bar.
local function taskX(p,i)
    local list=visible(p)
    local n=indexOf(list,i)
    if not n then return width//2 end
    return taskLeft(#list)+searchWidth+(n+1)*pitch+20
end
local function taskAt(p,x)
    for _,i in ipairs(visible(p)) do
        if math.abs(x-taskX(p,i))<pitch/2 then return i end
    end
end

local menus={
    files={6,0,{"New folder","drive:folder","Ctrl+Shift+N"},{"New text document","drive:note","Ctrl+N"},
        {"Search","drive:search","Ctrl+F"},{"Close","close6"}},
    file={10,0,{"New","pad:newpad","Ctrl+N"},{"Open folder","pad:show","Ctrl+O"},{"Save","pad:save","Ctrl+S"},
        {"Save as...","pad:saveas","Ctrl+Shift+S"},{"Exit","close10"}},
    edit={10,72,{"Undo","pad:undo","Ctrl+Z"},{"Select all","pad:alltext","Ctrl+A"}}
}
local function dropdown(p,i)
    local m=menus[p.dropMenu]
    if not m or m[1]~=i then return "" end
    local entries={}
    for j=3,#m do
        local item=m[j]
        entries[#entries+1]=html("choice",{action=item[2],name=item[1],key=item[3] or ""})
    end
    return '<div class="nativeMenu" style="left:'..m[2]..'px;">'..table.concat(entries)..'</div>'
end

local function popup(s,p)
    local fileMenu=Explorer.popup(p)
    if fileMenu then return fileMenu end
    local system=System.popup(p,walls)
    if system then return system end
    if not p.menu then return "" end
    if p.menu=="taskbar" then
        local i,rows=p.barTask,{}
        if i then
            rows[1]=html("choice",{action=(indexOf(p.pins,i) and "unpin" or "pin")..i,
                name=indexOf(p.pins,i) and "Unpin from taskbar" or "Pin to taskbar",key=""})
            if p.windows[i] and p.windows[i].open then rows[2]=html("choice",{action="close"..i,name="Close window",key=""}) end
        end
        rows[#rows+1]=html("choice",{action="processes",name="Task Manager",key="Ctrl + T"})
        rows[#rows+1]=html("choice",{action="all",name=p.restore and "Restore windows" or "Show desktop",key="Ctrl + M"})
        return html("context",{x=p.barX,y=height-19-42*#rows,rows=table.concat(rows)})
    end
    if p.menu=="weather" then
        local high=p.forecast
        return html("forecast",{city=high and "Heaven" or "Worcester",temp=high and 24 or 8,
            sky=high and "Above the clouds" or "Light rain",other=high and "Worcester" or "Heaven",
            late=high and 24 or 7,low=high and 24 or 6,
            advice=high and "Excellent visibility. Management sees everything." or "An isolated shower. Currently the size of the Midlands."})
    end
    if p.menu=="tray" then
        local function picked(id) return p.wall==id and "picked" or "" end
        return html("tray",{date=p.clock>=60 and "Friday, 18 December" or "Thursday, 17 December",alerts=math.max(0,(p.net.data.mailSeq or 0)-(p.net.data.readMail or 0)),
            mail=s.accepted and "Delivery confirmed" or s.replied and "Signature required" or "2 messages",
            room=p.room==1 and "Taco Bell Advisory Group" or "Palmer Poo TV",
            mic=p.quiet[1] and "Muted" or "Voice connected",toggle=p.quiet[1] and "Unmute mic" or "Mute mic",
            quiet=p.silent and "Alerts off" or "Alerts on",apps=#p.order..(#p.order==1 and " app" or " apps"),
            a=picked(7),b=picked(2),c=picked(3),d=picked(5),e=picked(6)})
    end
    local entries={}
    local query=p.query or ""
    p.searchResult=nil
    for _,i in ipairs(startApps) do
        if names[i]:lower():find(query,1,true) then
            if not p.searchResult then p.searchResult="launch"..i end
            entries[#entries+1]=html("entry",{icon=icons[i],id=i,name=names[i],
                state=(query=="" and p.app==i or query~="" and #entries==0) and "selected" or ""})
        end
    end
    for i=9,10 do
        if query~="" and names[i]:lower():find(query,1,true) then
            p.searchResult=p.searchResult or "launch"..i
            entries[#entries+1]=html("entry",{icon=icons[i],id=i,name=names[i],state="selected"})
        end
    end
    local recent=Desk.recent(p,query)
    return html("menu",{pending=p.updated and "" or "•",entries=table.concat(entries),title=query=="" and "Recent" or p.searchResult and "Desktop matches" or "No matching files",
        query=p.find and (query.."|") or "Search apps and files",recent=recent,
        show=p.restore and "Restore windows" or "Show desktop"})
end

local function find(p,key)
    if key("Backspace") then
        if p.query=="" then p.find=false else p.query=p.query:sub(1,-2) end
    elseif key("Space") then p.query=(p.query.." "):sub(1,26)
    else
        for k in ("abcdefghijklmnopqrstuvwxyz0123456789"):gmatch(".") do
            if key(tonumber(k) and "Num"..k or k) then
                p.query=(p.query..k):sub(1,26)
                return true
            end
        end
        return false
    end
    return true
end

function Shell.init(p)
    rm.guest.stop()
    p.dropMenu=nil
    p.pins,p.pinHint={},nil
    p.windows={}
    p.recentPages,p.pageQueue,p.visited={},{},{}
    for i,x in ipairs({205,125,260,218,92,150,149,75,166,228,153,140,90}) do
        local k=({.79,.84,.74,.748,.77,.81,.83,.91,.78,.77,.76,.84,.86})[i]
        p.windows[i]={x=x,y=({59,19,108,67,78,61,67,26,61,94,56,30,25})[i],scale=k}
    end
    p.windows[12].x,p.windows[12].y=102,52
    p.windows[13].max=true
    -- Studio is visible in the opening camera shot only. Power-on signs
    -- into an empty desktop, with shortcuts immediately usable.
    p.order=p.system and {} or {4}
    p.windows[4].open=not p.system
    p.page,p.dock=p.system and 0 or 4,true
    View.load()
    p.services={[7]=Web.app(p,"chatter",7),[8]=Web.app(p,"sloptube",8)}
    p.wall=5
    p.windows[4].warm=not p.system
    Tasks.init(p,names,icons)
    Desk.init(p)
    local pins=p.net.data.pcPins
    if type(pins)~="string" then pins="1,6" end
    for token in pins:gmatch("%d+") do
        local id=tonumber(token)
        if (names[id] or Disk.pinnedNode(p,id)) and not indexOf(p.pins,id) then
            p.pins[#p.pins+1]=id
            if #p.pins==maxTasks then break end
        end
    end
    System.init(p)
end

local function bounds(w)
    if w.max then return 0,0,1,height/674 end
    return w.x,w.y,w.scale,w.scale
end

function Shell.client(p,i,u)
    if not u.mouseX then return end
    local x,y,sx,sy=bounds(p.windows[i])
    return (u.mouseX-x)/sx-1,(u.mouseY-y)/sy-bar-1
end

local function preview(p,n)
    local count=#p.order
    local cols=count<=4 and 2 or 3
    local step=count<=4 and 536 or count<=6 and 409 or 348
    local scale=(step-30)/1280
    local h=math.floor(scale*674)
    local rows=math.ceil(count/cols)
    local row=math.floor((n-1)/cols)
    local col=(n-1)%cols
    local x=640+(col-math.min(cols,count-row*cols)*.5)*step+15
    local y=348+(row-rows*.5)*(h+42)+34
    return x,y,scale,h
end

local function position(u,p,i)
    local x,y,sx,sy=bounds(p.windows[i])
    if p.menu=="overview" then
        for n,id in ipairs(p.order) do
            if id==i then
                local tx,ty,scale=preview(p,n)
                local k=(p.simple or not p.viewStart) and 1 or 1-(1-math.min(1,(p.clock-p.viewStart)/.22))^3
                x,y=x+(tx-x)*k,y+(ty-y)*k
                sx,sy=sx+(scale-sx)*k,sy+(scale-sy)*k
                break
            end
        end
    end
    local t=p.motion
    if t and t.id==i then
        local phase=t.time/t.duration
        local a=t.ease=="in" and phase*phase or t.ease=="out" and 1-(1-phase)^3 or phase*phase*(3-2*phase)
        x,y=t.x+(t.toX-t.x)*a,t.y+(t.toY-t.y)*a
        sx,sy=t.sx+(t.toW-t.sx)*a,t.sy+(t.toH-t.sy)*a
    end
    if p.signIn and not p.simple then
        local lag=math.max(0,1-(p.clock-p.signIn)/.38)^3
        x,y=x+sx*50*lag,y+sy*65*lag
        sx,sy=sx*(1-.08*lag),sy*(1-.08*lag)
    end
    u.place("win"..i,x,y,sx,sy)
end

-- Keep shell motion independent of the DOM refreshes from chat and the process list.
local function layers(p,u)
    if p.signIn then
        local lag=p.simple and 0 or math.max(0,1-(p.clock-p.signIn)/.38)^3
        u.place("luBar",0,(720-height)*lag,1,1)
        for _,i in ipairs(p.order) do position(u,p,i) end
        if lag==0 then p.signIn=nil end
    end
    if p.lift then
        local lag=p.simple and 0 or math.max(0,1-(p.clock-p.lift)/.2)^3
        local scale=1-.025*lag
        local side=p.layer=="tray" or p.layer=="offer"
        u.place("luLayer",side and 100*lag or 0,side and 0 or 47*lag,scale,scale)
        if lag==0 then p.lift=nil end
    end
end

function Shell.draw(s,p,u,render)
    local layer=p.menu or (p.offer and "offer")
    if p.layer~=layer then
        p.layer=layer
        p.lift=layer and layer~="overview" and layer~="context" and p.clock or nil
    end
    local stack,tasks={},{}
    local overview=p.menu=="overview"
    local covers={}
    local glass=overview and '<div class="luBlur" data-action="closepanel"></div>' or ""
    local clock,date=System.clock(p)
    local snap=""
    if p.drag and p.drag.snap then
        local edge=p.drag.snap
        local box=edge=="top" and "top:6px;left:6px;width:1264px;height:"..(height-16).."px;" or
            "top:165px;left:"..(edge=="left" and 5 or 645).."px;width:626px;height:325px;"
        snap='<div class="luSnap" style="'..box..'"></div>'
    end
    for n,i in ipairs(p.order) do
        local w=p.windows[i]
        if overview then
            local x,y,k,h=preview(p,n)
            covers[n]=html("overview",{x=x-3,y=y-34,w=math.floor(k*1280),h=h+30,id=i,icon=icons[i],name=names[i]})
        end
        if overview or not w.min or (p.motion and p.motion.id==i) then
            stack[#stack+1]=html("window",{icon=icons[i],id=i,title=caption(p,i),dropdown=dropdown(p,i),
                style="app"..i..((i==6 or i==9 or i==10) and " native" or "")..(w.max and " full" or "")..(i==11 and Loot.style(p) or i==12 and Rejects.style(p) or ""),
                nav=p.services[i] and p.services[i].tabs[1].idx>1 and "returnBtn" or "hidden",state=p.motion and p.motion.closing and p.motion.id==i and "front exiting" or p.page==i and "front" or "",
                restore=w.max and "restore" or "",grip=w.max and "hidden" or "",content=render(s,p,i),
                splash=w.ready and not ownSplash(i) and html("splash",{id=i,name=names[i],icon=icons[i]}) or ""})
            if i==2 and p.debtShow then stack[#stack+1]=DebtShow.picture(p,bounds(w)) end
        end
    end
    for _,i in ipairs(visible(p)) do
        local node=Disk.pinnedNode(p,i)
        local name=node and node.name or names[i]
        local w=p.windows[i] or {}
        local state=not w.open and "closed" or w.min and "minimised" or p.page==i and "active" or "open"
        tasks[#tasks+1]=html("task",{detail=w.ready and "Starting..." or i==9 and w.open and #p.order.." apps" or
            w.min and "Minimised" or w.open and "Running" or "Open",icon=node and node.icon or taskArt[i] or "luma-"..icons[i]..".png",
            name=name,action=node and "open"..node.id or "task"..i,state=state..(p.dock and p.app==i and " selected" or ""),
            alert=i==1 and ((s.replied and not s.accepted) or p.net.data.mailSeq~=p.net.data.readMail) and "" or "hidden"})
    end
    if p.pinHint then snap=snap..'<div class="pinHint">'..p.pinHint..'</div>' end
    u.show(html("desktop",{glass=glass,theme=p.plum and "mulberry" or "",motion=p.simple and "luStill" or "",snap=snap,clock=clock,date=date,wall=walls[p.wall]..(p.wall==7 and ".jpg" or ".png"),shortcuts=p.bare and "" or Desk.shortcuts(p),muted=p.quiet[1] and "muted" or "",windows=table.concat(stack),
        taskLeft=taskLeft(#tasks),tasks=table.concat(tasks),menu=overview and table.concat(covers) or popup(s,p)}))
    for _,i in ipairs(p.order) do position(u,p,i) end
    Rejects.motion(p,u,true)
    if p.moving and p.moving.moved and u.down then Desk.move(p,u) end
    if p.fs.drag and p.fs.drag.active and u.mouseX then u.place("dragFile",u.mouseX+8,u.mouseY+8,1,1) end
    layers(p,u)
end

local function remove(p,i)
    for n,id in ipairs(p.order) do
        if id==i then
            table.remove(p.order,n)
            return
        end
    end
end

local function top(p)
    for n=#p.order,1,-1 do
        local i=p.order[n]
        if not p.windows[i].min then return i end
    end
    return 0
end

local function focus(p,i)
    if p.page~=i and (i==2 or p.services[i]) then
        local view=p.services[i] or p
        view.top=true
    end
    remove(p,i)
    p.order[#p.order+1]=i
    p.windows[i].open,p.windows[i].min=true,false
    p.page,p.app,p.dock,p.menu,p.restore=i,i,false,nil,nil
end

local function tween(p,i,duration,x,y,sx,sy,tx,ty,tw,th)
    if p.simple then p.motion=nil return end
    p.motion={id=i,time=0,duration=duration,x=x,y=y,sx=sx,sy=sy,toX=tx,toY=ty,toW=tw,toH=th}
end

function Shell.launch(s,p,i)
    if i==13 and (not p.lr or p.lr.stage~="loading") then i=12 end
    -- League of Rejects only starts through the Loot Client's Play button.
    if i==12 and not p.windows[12].open and p.lootHandoff~="launch" then i=11 end
    local w=p.windows[i]
    if i==10 and not p.pad then Pad.open(p) end
    if i==9 and p.page~=9 then
        p.tasks.pick=p.page~=0 and p.page or nil
        p.tasks.graph=false
    end
    -- These clients time their own startup. A second shell timer would change
    -- the taskbar markup mid-splash and restart the entire desktop document.
    if i==11 or i==12 then w.warm=true end
    if not w.warm and not w.ready then
        w.ready=p.clock+(i==4 and .82 or i==2 and .56 or ownSplash(i) and .17 or .49)
    end
    if not w.open or w.min then
        if i==1 and (not w.open or (s.replied and not s.accepted)) then p.mail=s.replied and 1 or 2 end
        local x,y,sx,sy=bounds(w)
        if w.min then
            tween(p,i,.205,taskX(p,i)-64,height-2,.10,.075,x,y,sx,sy)
        else
            tween(p,i,.165,x+32*sx,y+27*sy,.95*sx,.95*sy,x,y,sx,sy)
        end
        if p.motion then p.motion.ease="out" end
    end
    focus(p,i)
end

local function reveal(p)
    p.page,p.dock=top(p),true
    local view=p.services[p.page] or (p.page==2 and p)
    if view then view.top=true end
end

local function minimise(p,i,closing)
    if closing and p.lr and p.lr.stage=="loading" then
        if i==12 then closing=false
        elseif i==13 then
            p.lr.disconnected=true
            p.matchHandoff="restore"
        end
    end
    local w=p.windows[i]
    if closing then
        remove(p,i)
        w.open,w.ready=false,nil
        if i==3 then
            p.round=nil
            if p.cabinet then p.cabinet=nil rm.guest.stop() end
        elseif i==4 then p.run=nil
        elseif i==11 then Loot.close(p)
        elseif i==12 then Rejects.close(p) end
        if p.services[i] then p.services[i]=Web.app(p,p.services[i].service,i) end
    else
        local x,y,sx,sy=bounds(w)
        tween(p,i,.175,x,y,sx,sy,taskX(p,i)-64,height-2,.10,.075)
        if p.motion then p.motion.ease="in" end
        w.min=true
    end
    reveal(p)
    p.app=i
end

function Shell.returnFromMatch(s,p,finish)
    p.matchDisplay=nil
    if finish then Rejects.command(p,"return",false) end
    minimise(p,13,true)
    p.matchHandoff=nil
    Shell.launch(s,p,12)
    p.justOpened=true
end

-- Closing yields a few frames of the live client. Do not keep a duplicate
-- document or let a new press target a disappearing control.
local function close(p,i)
    if p.simple then minimise(p,i,true) return end
    local x,y,sx,sy=bounds(p.windows[i])
    tween(p,i,.115,x,y,sx,sy,x+32*sx,y+25*sy,sx*.95,sy*.95)
    p.motion.ease,p.motion.closing="in",true
end

local function maximise(p,i)
    local w=p.windows[i]
    local x,y,sx,sy=bounds(w)
    w.max=not w.max
    tween(p,i,.18,x,y,sx,sy,bounds(w))
end

local function desktop(p)
    if p.restore then
        for _,i in ipairs(p.restore) do p.windows[i].min=false end
        p.restore=nil
    else
        local ids={}
        for _,i in ipairs(p.order) do
            if not p.windows[i].min then
                ids[#ids+1]=i
                p.windows[i].min=true
            end
        end
        if #ids>0 then p.restore=ids end
    end
    reveal(p)
end

local function grab(p,i,u)
    local w=p.windows[i]
    if not u.mouseX then return end
    if p.press and p.press.id==i and p.clock-p.press.time<.33
        and math.abs(u.mouseX-p.press.x)+math.abs(u.mouseY-p.press.y)<9 then
        p.press=nil
        maximise(p,i)
        return
    end
    p.press={id=i,x=u.mouseX,y=u.mouseY,time=p.clock}
    local x,y=bounds(w)
    p.drag={id=i,x=u.mouseX-x,y=u.mouseY-y}
end

local function move(p,u)
    local d=p.drag
    if not u.down then
        p.drag=nil
        if d.moved and d.snap then
            local w=p.windows[d.id]
            if d.snap=="top" then maximise(p,d.id)
            else
                local x,y,sx,sy=bounds(w)
                w.normal,w.scale=w.scale,.5
                w.x,w.y=d.snap=="left" and 0 or 640,160
                tween(p,d.id,.18,x,y,sx,sy,bounds(w))
            end
            return true
        end
        return false
    end
    if not u.mouseX then return false end
    local w=p.windows[d.id]
    if d.resize then
        -- Maintain the app's aspect and a readable minimum size.
        local limit=math.min((width-w.x)/width,(height-w.y)/674)
        local dx,dy=u.mouseX-d.x,u.mouseY-d.y
        local change=(dx*width+dy*674)/(width*width+674*674)
        w.normal=nil
        w.scale=math.min(limit,math.max(.54,d.scale+change))
        position(u,p,d.id)
        return false
    end
    local restored=false
    if not d.moved then
        if math.abs(u.mouseX-p.press.x)+math.abs(u.mouseY-p.press.y)<3 then return false end
        d.moved,p.press=true,nil
        if w.max then
            d.x,d.y=d.x*w.scale,d.y*w.scale
            w.max,restored=false,true
        end
        if w.normal then
            d.x,d.y=d.x*w.normal/w.scale,d.y*w.normal/w.scale
            w.scale,w.normal=w.normal,nil
            restored=true
        end
    end
    local before=d.snap
    d.snap=u.mouseY<=9 and "top" or u.mouseX<=13 and "left" or u.mouseX>=1267 and "right" or nil
    if d.snap~=before then restored=true end
    w.x=math.floor(clamp(u.mouseX-d.x,width*(1-w.scale)))
    w.y=math.floor(clamp(u.mouseY-d.y,height-674*w.scale))
    position(u,p,d.id)
    return restored
end

-- Route the press to the owning window before looking at the action. A blank
-- area of a rear window raises it without sending the click to the front one.
function Shell.update(s,p,u,dt,dispatch,animate)
    local key,pad=rm.input.wasKeyPressed,rm.input.wasGamepadPressed
    local moved=p.mx~=u.mouseX or p.my~=u.mouseY
    p.mx,p.my=u.mouseX,u.mouseY
    layers(p,u)
    local dirty=Web.advance(p)
    dirty=System.tick(p) or dirty
    dirty=Desk.tick(p) or p.justOpened or dirty
    dirty=Tasks.tick(p) or dirty
    if p.menu=="overview" and p.viewStart then
        for _,i in ipairs(p.order) do position(u,p,i) end
        if p.clock-p.viewStart>=.22 then p.viewStart=nil end
    end
    -- Capture drops before Explorer or the desktop can move the source.
    local drag=p.moving or p.fs.drag
    local hint
    if drag and (drag.moved or drag.active) and u.mouseX and u.mouseY>=height then
        local id=drag.i or drag.id
        local node=p.fs.nodes[id]
        local pin=tonumber(node.kind:match("^launch(%d+)$")) or (id==1 and 6 or Disk.pinBase+id)
        local duplicate=indexOf(p.pins,pin)
        hint=duplicate and "Already pinned" or #p.pins>=maxTasks and "Taskbar full" or "Pin to taskbar"
        if not u.down then
            if not duplicate and #p.pins<maxTasks then
                p.pins[#p.pins+1]=pin
                Disk.savePins(p)
                u.sound("tap")
            end
            if p.moving then u.place("item"..id,0,0,1,1) end
            p.moving,p.lastPick,p.pick,p.fs.drag,p.fs.click,p.pinHint=nil,nil,nil,nil,nil,nil
            return false,true
        end
    end
    if hint~=p.pinHint then p.pinHint,dirty=hint,true end
    if p.fs.drag then dirty=Explorer.drag(p,u,Shell.client(p,6,u)) or dirty end
    if p.moving then
        local to
        if p.moving.moved and not u.down and u.mouseX then
            for _,i in ipairs(p.order) do
                local x,y=Shell.client(p,i,u)
                if not p.windows[i].min and x>=0 and x<1280 and y>=-42 and y<632 then
                    to=i==6 and Explorer.dropTarget(p,x,y) or false
                end
            end
        end
        dirty=Desk.move(p,u,to,height) or dirty
    end
    if p.menu=="start" and p.find and not u.action and not rm.input.isKeyDown("LeftCtrl") and find(p,key) then
        return false,true
    end
    local dx,dy=0,0
    if p.motion then
        local t=p.motion
        t.time=math.min(t.duration,t.time+dt)
        position(u,p,t.id)
        if t.closing then
            local interrupt=u.click or u.action or rm.input.wasMousePressed("Right") or key("Enter") or
                key("Backspace") or key("Home") or pad("South") or pad("East") or
                rm.input.isKeyDown("LeftCtrl") or rm.input.isKeyDown("RightCtrl")
            if t.time<t.duration and not interrupt then return false,dirty end
            minimise(p,t.id,true)
            p.motion=nil
            dirty=true
            if u.action=="close"..t.id then return false,true end
        elseif t.time>=t.duration then
            dirty=dirty or p.windows[t.id].min
            p.motion=nil
        end
    end
    if p.matchHandoff and not p.motion then
        local nextStep=p.matchHandoff
        p.matchHandoff=nil
        if nextStep=="minimise" then
            if not p.windows[12].min then minimise(p,12,false) end
            p.matchHandoff="launch"
        elseif nextStep=="launch" then
            p.lr.disconnected=nil
            -- The match takes the monitor directly, outside the window compositor.
            p.windows[13].ready=nil
            focus(p,13)
            p.matchDisplay={age=0}
            p.press,p.drag,p.moving,p.motion=nil,nil,nil,nil
            return false,true
        else
            if nextStep=="finish" then minimise(p,13,true) end
            Shell.launch(s,p,12)
        end
        dirty=true
    end
    -- The Loot Client tucks itself into the taskbar, then League of Rejects opens.
    if p.lootHandoff=="minimise" then
        p.lootHandoff="launch"
        local w=p.windows[11]
        if w.open and not w.min then minimise(p,11,false) end
        dirty=true
    elseif p.lootHandoff=="launch" and not p.motion then
        Shell.launch(s,p,12)
        p.lootHandoff=nil
        dirty=true
    end
    if p.page==4 and not p.dock and not p.menu and not u.action then
        local ctrl=rm.input.isKeyDown("LeftCtrl") or rm.input.isKeyDown("RightCtrl")
        local op=ctrl and (key("S") and "save" or key("Z") and "undo" or key("Y") and "redo" or
            key("N") and "new" or key("O") and "open")
        if op then dispatch(s,p,op,0,0,false) return false,true end
    end
    if p.page==2 and not p.dock and not p.menu then
        local x,_,scale=bounds(p.windows[2])
        if Web.drag(p,u,x,scale) then return false,true end
        local show=p.debtShow
        if show and not show.muted then
            if key("Home") or pad("East") then show.leave=true return false,true end
            if u.action=="cwVideo" or (key("Backspace") and DebtShow.inside(show,u)) then return false,dirty end
        end
        if not u.action and Web.keys(p) then p.windows[2].ready=nil p.windows[2].warm=true return false,true end
    end
    if p.justOpened then
        p.justOpened=false
    elseif p.drag and not u.click and not key("Backspace") and not pad("East") then
        dirty=move(p,u) or dirty
    else
        p.drag=nil
        local menuId=u.action and u.action:match("^menu:(%a+)$")
        if menuId and menus[menuId] then
            focus(p,menus[menuId][1])
            p.dropMenu=p.dropMenu~=menuId and menuId or nil
            return false,true
        end
        if p.dropMenu and (key("Escape") or pad("East")) then p.dropMenu=nil return false,true end
        local direct=not u.action and Explorer.keys(p)
        if p.dropMenu and (direct or u.action or u.click or rm.input.wasMousePressed("Right")) then
            p.dropMenu=nil
            dirty=true
        end
        if direct=="refresh" or direct=="consume" then return false,direct=="refresh" or dirty end
        local a=direct or u.action or ""
        if p.menu=="start" and p.find and (key("Enter") or pad("South")) then a=p.searchResult or "panel" end
        if p.menu~="prompt" and u.mouseX and rm.input.wasMousePressed("Right") then
            if u.mouseY>=height then
                p.barX,p.menu=math.floor(math.min(982,u.mouseX)),"taskbar"
                p.barTask=taskAt(p,u.mouseX)
                return false,true
            end
            local over
            for _,i in ipairs(p.order) do
                local w=p.windows[i]
                local x,y,sx,sy=bounds(w)
                if not w.min and u.mouseX>=x and u.mouseX<x+1280*sx and u.mouseY>=y and u.mouseY<y+674*sy then over=i end
            end
            if not over or over==6 then
                if over then focus(p,6) end
                p.pick=not over and not p.bare and Desk.at(p,u.mouseX,u.mouseY) or nil
                Explorer.context(p,u,not over,p.pick,Shell.client(p,6,u))
                return false,true
            end
        end
        local app,cmd=a:match("^(%a+):(.+)$")
        if app=="drive" or app=="pad" then
            local f=p.fs
            local context=p.menu=="context" and f.ctx or nil
            if direct and p.dock and not p.menu then context={id=p.pick,dir=104,desk=true} end
            if context then p.dock=context.desk
            elseif p.menu~="prompt" then
                local target=app=="pad" and 10 or 6
                focus(p,target)
                p.windows[target].ready=nil
            end
            p.menu=nil
            a=Explorer.command(p,cmd,u,context,Shell.client(p,10,u))
            if not a then return false,true end
        end
        if rm.input.isKeyDown("LeftCtrl") or rm.input.isKeyDown("RightCtrl") then
            if key("P") and (rm.input.isKeyDown("LeftShift") or rm.input.isKeyDown("RightShift")) then a="power"
            elseif key("Space") then a="start"
            elseif key("I") then a="system"
            elseif key("Q") then a="overview"
            elseif key("L") and p.page~=2 then a="lock"
            elseif key("T") and p.page~=2 then a="processes"
            elseif key("U") then a="patches"
            elseif key("M") then a="all"
            elseif key("Tab") and #p.order>1 then a="launch"..p.order[#p.order-1] end
        end
        if p.menu=="power" and a=="" then
            local step=(key("Down") or pad("DpadDown")) and 1 or (key("Up") or pad("DpadUp")) and -1 or 0
            if step~=0 then
                p.powerItem=(p.powerItem-1+step)%(p.updated and 3 or 4)+1
                return false,true
            end
            if key("Enter") or pad("South") then a=({"lock","off","boot","update"})[p.powerItem] end
        end
        if p.page==9 and not p.dock and not p.menu and a=="" then
            if key("Down") or pad("DpadDown") then a="tm:down"
            elseif key("Up") or pad("DpadUp") then a="tm:up"
            elseif key("Enter") or pad("South") then a="tm:switch"
            elseif key("Delete") then a="tm:end"
            elseif key("Tab") then a=p.tasks.graph and "tm:list" or "tm:graph" end
        end
        local back=key("Backspace") or pad("East")
        local enter=key("Enter") or key("E") or key("Space") or pad("South")
        local home=key("Home") or pad("West")
        if key("Left") or key("A") or pad("DpadLeft") then dx=-1
        elseif key("Right") or key("D") or pad("DpadRight") then dx=1 end
        if key("Up") or key("W") or pad("DpadUp") then dy=-1
        elseif key("Down") or key("S") or pad("DpadDown") then dy=1 end
        if a~="" or back or home or enter or dx~=0 or dy~=0 then
            dirty=true
            if a:match("^drag%d") or a:match("^size%d") then p.motion=nil end
            if a~="" or back or home or enter and not (p.page==4 and p.run) then u.sound("tap") end
            local menu=p.menu
            p.menu=nil
            local item=tonumber(a:match("^item(%d+)$"))
            local file=tonumber(a:match("^open(%d+)$"))
            if item then
                if p.pick==item and p.lastPick and p.clock-p.lastPick<.46 then
                    file=item
                    p.lastPick=nil
                else
                    p.pick,p.lastPick=item,p.clock
                    p.moving={i=item,x=u.mouseX,y=u.mouseY}
                    p.dock=true
                end
            elseif enter and not menu and p.dock then
                local node=Disk.pinnedNode(p,p.app)
                file=p.pick or (node and node.id)
            end
            if not item and a~="context" then p.pick=nil end
            if file then
                a=Explorer.open(p,file) or "handled"
                p.pick=nil
            end
            if a=="library" then a=Explorer.open(p,104) end
            if a=="processes" then a="launch9"
            elseif a=="folder1" or a=="folder2" or a=="folder3" then
                a=Explorer.open(p,100+tonumber(a:sub(-1)))
            elseif a:sub(1,3)=="tm:" then
                focus(p,9)
                a=Tasks.command(p,a:sub(4))
            end
            if a~="find" and a~="panel" then p.find,p.query=nil,"" end
            local op,id=a:match("^(%a+)(%d+)$")
            local owner,localAction=a:match("^(%d+):(.*)$")
            id=tonumber(id)
            if System.command(p,a,menu) then return false,true
            elseif a=="exit" then return true,true
            elseif a=="overview" then
                if menu~="overview" and #p.order>0 then p.menu,p.viewStart="overview",p.clock end
            elseif op=="restore" then
                for n,i in ipairs(p.order) do
                    if i==id then
                        local x,y,k=preview(p,n)
                        Shell.launch(s,p,i)
                        tween(p,i,.21,x,y,k,k,bounds(p.windows[i]))
                        break
                    end
                end
            elseif a=="find" then p.menu,p.find,p.query="start",true,""
            elseif a=="handled" or item and not file then p.menu=nil
            elseif a=="sortdesk" or a=="resetdesk" then Desk.arrange(p,a=="sortdesk")
            elseif back then
                if not menu then
                    if p.dock or p.page==0 then return true,true end
                    if not Web.back(p.services[p.page]) then minimise(p,p.page,false) end
                end
            elseif a=="inbox" then
                Web.openLink(p,"gander/mail")
                Shell.launch(s,p,2)
            elseif a=="forecast" then p.forecast=not p.forecast p.menu="weather"
            elseif a=="start" or a=="tray" or a=="weather" then
                if a~=menu then p.menu=a end
            elseif home then
                p.dock=not p.dock or p.page==0
            elseif a=="panel" then p.menu=menu
            elseif a=="all" then desktop(p)
            elseif a=="desk" then p.dock=true
            elseif a=="mic" then p.quiet[1]=not p.quiet[1] p.menu=menu=="tray" and "tray" or nil
            elseif op=="task" then
                if p.page==id then minimise(p,id,false) else Shell.launch(s,p,id) end
            elseif op=="unpin" and indexOf(p.pins,id) then
                table.remove(p.pins,indexOf(p.pins,id))
                if p.app==id then p.app=p.pins[1] or 1 end
                Disk.savePins(p)
            elseif op=="pin" and names[id] and not indexOf(p.pins,id) and #p.pins<maxTasks then
                p.pins[#p.pins+1]=id
                Disk.savePins(p)
            elseif op=="launch" then
                if id==3 and p.cabinet then p.cabinet=nil rm.guest.stop() end
                Shell.launch(s,p,id)
            elseif a=="cabinet" then
                if p.debtShow then DebtShow.close(p) end
                p.round=nil
                if p.lr then p.lr.suspended=nil end
                p.cabinet=rm.guest.start("Spin")
                p.cabinetSpeed=nil
                Shell.launch(s,p,3)
            elseif op=="kill" and p.windows[id].open then
                minimise(p,id,true)
                p.windows[id].warm=nil
                if id==2 then
                    Web.init(p,s,false)
                    p.tabs={p.tabs[1]}
                    p.typing,p.overview,p.external=nil,nil,nil
                elseif id==4 then Studio.init(p)
                elseif id==10 then p.pad,p.drafts=nil,nil end
                p.tasks.pick=nil
                if id~=9 then focus(p,9) end
            elseif id then
                focus(p,id)
                if op=="size" then
                    p.press=nil
                    p.drag={resize=true,id=id,x=u.mouseX,y=u.mouseY,scale=p.windows[id].scale}
                elseif op=="drag" then grab(p,id,u)
                elseif op=="close" then close(p,id)
                elseif op=="min" then minimise(p,id,false)
                elseif op=="max" then maximise(p,id) end
            elseif owner then
                focus(p,tonumber(owner))
                dispatch(s,p,localAction,0,0,false)
            elseif menu or p.dock or p.page==0 then
                if enter and names[p.app] then Shell.launch(s,p,p.app)
                else
                    p.menu=menu
                    local list=menu=="start" and startApps or visible(p)
                    if #list>0 then
                        p.app=list[((indexOf(list,p.app) or 1)-1+dx+dy*(menu=="start" and 4 or 1))%#list+1]
                    end
                end
                dx,dy=0,0
            else
                local w=p.windows[p.page]
                if w.ready then w.ready,w.warm=nil,true end
                dispatch(s,p,"",dx,dy,enter)
            end
        end
    end
    if p.page==3 and not p.drag and not p.motion and not p.menu and not p.dock then
        local x,y,sx,sy=bounds(p.windows[3])
        local mx,my=u.mouseX,u.mouseY
        if mx then u.mouseX,u.mouseY=(mx-x)/sx,(my-y)/sy-bar end
        dirty=animate(p,dt,u,moved or u.click,dx~=0 and dx or dy) or dirty
        u.mouseX,u.mouseY=mx,my
    end
    return false,dirty
end

return Shell
