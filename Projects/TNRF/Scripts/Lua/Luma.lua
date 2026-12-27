-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/Luma.lua
--  Description: Drive the desk PC startup, updates and local system settings in game time.
-- =====================================================================================================================

local View=require("DeskView")
local Book=require("WebBook")
local System={}
local function html(name,t) return View.html(name,t) end

local function enter(p,mode)
    p.system={mode=mode,start=p.clock}
    p.menu,p.drag,p.moving,p.press,p.find,p.motion,p.pick=nil,nil,nil,nil,nil,nil,nil
    p.dropMenu=nil
    p.edit.drawing=nil
    p.fs.drag,p.fs.search=nil,nil
    p.justOpened=false
end
function System.init(p)
    p.updated=p.net.data.lumaUpdate==true
    p.silent=p.net.data.pcSilent==true
    p.simple=p.net.data.pcReduce==true
    p.bare=p.net.data.pcHide==true
    p.plum=p.net.data.pcPlum==true
    local bg=tonumber(p.net.data.pcBackground)
    if bg and bg>=1 and bg<=7 and bg%1==0 then p.wall=bg end
end
-- Seconds after power off. A tripped supply skips the shutdown screen. The monitor
-- reports the lost signal before falling back to standby.
local closing,lost,notice,tripped=2.4,1,4,5.5
local function offState(s,now)
    local down=s.cut and 0 or closing
    local t=now-s.start
    if t<down then return true,"closing" end
    t=t-down
    if t<lost then return false,"lit" end
    if t<lost+(s.cut and tripped or notice) or s.peek and now-s.peek<notice then return false,"card" end
    return false,"standby"
end
-- A cold start leaves the panel asleep until the graphics card sends a picture.
local wake,badge=1.6,2.6
local glow={blank=.12,post=.3,boot=.45,lock=.9,lit=.08,card=.16,standby=0,closing=.45}

-- Tower lit, monitor in standby, screen light from 0 to 1.
function System.hardware(p)
    local s=p.system
    if not s then return true,false,1 end
    if s.mode=="off" then
        local tower,panel=offState(s,p.clock)
        return tower,panel=="standby",glow[panel]
    end
    if s.cold and s.mode=="boot" and p.clock-s.start<wake then return true,true,0 end
    return true,false,glow[s.panel] or .45
end
-- Touching a sleeping monitor shows its input status.
function System.look(p)
    local s=p.system
    if s and s.mode=="off" and select(2,offState(s,p.clock))=="standby" then s.peek=p.clock end
end
-- The tower button starts a cold boot or a clean shutdown. Returns true for a new power state.
function System.press(p)
    local s=p.system
    if s and s.mode=="off" then
        if offState(s,p.clock) then return false end
        enter(p,"boot")
        p.system.cold=true
        return true
    end
    enter(p,"off")
    return true
end
function System.trip(p)
    enter(p,"off")
    p.system.cut,p.system.fresh=true,true
    return p.system
end
local function time(p)
    local mins=(1439+math.floor(p.clock/60))%1440
    return string.format("%02d:%02d",math.floor(mins/60),mins%60)
end
function System.clock(p)
    return time(p),p.clock>=60 and "18/12/2026" or "17/12/2026"
end
function System.tick(p)
    local minute=math.floor(p.clock/60)
    local dirty=minute~=p.minute
    p.minute=minute
    if p.remind and p.clock>=p.remind then
        if p.menu or p.run then p.remind=p.clock+5
        else p.remind=nil p.offer=p.clock+8 dirty=true end
    end
    if p.offer and p.clock>=p.offer then p.offer=nil dirty=true end
    return dirty
end
local function finished(p,u)
    p.system,p.justOpened=nil,false
    p.signIn=p.clock
    if not p.silent then u.sound("ping") end
    p.remind=not p.updated and p.clock+9 or nil
end
local function screen(p,u,id,fields)
    if p.system.frame==id then return end
    p.system.frame,p.system.panel=id,fields.template
    u.show(html(fields.template,fields))
end
-- The spinner moves via compositor placements. Only the few update sentences rebuild the document.
local function ease(x)
    x=math.min(1,math.max(0,x))
    return x*x*(3-2*x)
end
local function busy(p,u,t,phase,headline,body,delay)
    local spinning=t>=(delay or 0)
    screen(p,u,phase..headline..(spinning and "spin" or "still"),{template="boot",phase=phase,
        headline=headline,body=body,spinner=spinning and "" or "hidden"})
    if spinning then
        for i=1,6 do
            local a=t*4.6-i*.43
            u.place("bead"..i,math.cos(a)*22,math.sin(a)*22,1,1)
        end
    end
end

-- A click lifts the cover. A short, cancelled drag slides it back.
local function lock(p,u,active,ok)
    local s=p.system
    if s.login and ok then
        enter(p,"welcome")
        return
    end
    if not s.login and not s.slide then
        if active and u.click then s.grab=u.mouseY or 0 end
        if s.grab and u.mouseY then s.lift=math.max(0,math.min(710,s.grab-u.mouseY)) end
        if s.grab and not u.down or ok and not u.click then
            local distance=s.lift or 0
            local open=not s.grab or distance<7 or distance>93
            s.slide={at=p.clock,y=distance,to=open and 728 or 0}
            s.grab=nil
        end
    end
    if s.slide then
        local f=ease((p.clock-s.slide.at)/.55)
        s.lift=s.slide.y+(s.slide.to-s.slide.y)*f
        if f==1 then s.login=s.slide.to>0 s.slide=nil end
    end
    local id=time(p)
    local changed=s.frame~=id
    screen(p,u,id,{template="lock",clock=id,date=p.clock>=60 and "Friday, 18 December" or "Thursday, 17 December"})
    local y=s.lift or 0
    if changed or s.lastY~=y then
        u.place("luCurtain",0,-y,1,1)
        s.lastY=y
    end
end
local stages={
    {1.5,"Restarting","Saving your place in the queue."},
    {3.1,"Working on updates    12%","Please keep your computer on."},
    {4.8,"Working on updates    68%","Moving the Start button three pixels to the left."},
    {6.3,"Working on updates    99%","Just a moment."},
    {8.1,"Working on updates    99%","One of the longer moments."},
    {10.1,"Undoing changes    4%","Apparently you liked it where it was."},
    {11.7,"Update complete","Your computer will restart several times. Once, ideally."}}
function System.drive(p,u,active)
    local state=p.system
    if state.fresh then
        -- Flat settles up to a second of background work on the focus frame.
        -- Start firmware timing only after that elapsed time has been applied.
        state.start,state.fresh=p.clock,nil
    end
    local t=p.clock-state.start
    local key,pad=rm.input.wasKeyPressed,rm.input.wasGamepadPressed
    local confirm=active and (u.click or key("Enter") or key("Space") or pad("South"))
    local mode=state.mode
    if mode=="update" then
        for i,stage in ipairs(stages) do
            if t<stage[1] and not (active and key("Enter") and t>1) then
                busy(p,u,t,"updating",stage[2],stage[3])
                return true
            end
        end
        p.net.data.lumaUpdate,p.updated=true,true
        Book.commit(p.net)
        enter(p,"boot")
        mode,t,confirm="boot",0,false
    elseif mode=="off" then
        if confirm then System.look(p) end
        local _,panel=offState(state,p.clock)
        if panel=="closing" then busy(p,u,t,"closing","Shutting down","",.15)
        else
            screen(p,u,panel,{template="off",lit=panel=="standby" and "" or "lit",
                card=panel=="card" and "" or "hidden"})
        end
        return true
    elseif mode=="lock" then
        lock(p,u,active,confirm)
        return true
    end
    if state.cold and mode=="boot" then
        if t<wake and not confirm then
            screen(p,u,"standby",{template="off",lit="",card="hidden"})
            return true
        end
        t=t-wake
    end
    local input=state.cold and t<badge and "" or "hidden"
    if mode=="welcome" then
        if t>=2.1 then finished(p,u) return false end
        busy(p,u,t,"welcome","Welcome","Signing in",.13)
    elseif t>=11 or confirm then
        enter(p,"lock")
        lock(p,u,false,false)
    -- Simulate display handoffs. Each source either has a signal or it doesn't.
    elseif t<.28 or (t>=3.55 and t<4) or t>=10.08 then
        screen(p,u,"blank"..input,{template="blank",badge=input})
    elseif t<4 then
        local info=t>=1.35 and "" or "hidden"
        screen(p,u,"post"..info..input,{template="post",info=info,badge=input})
    else
        busy(p,u,t,"starting","","",6.10)
    end
    return true
end

local function savePrefs(p)
    local d=p.net.data
    d.pcSilent,d.pcReduce,d.pcHide,d.pcPlum,d.pcBackground=p.silent,p.simple,p.bare,p.plum,p.wall
    Book.commit(p.net)
end
function System.command(p,a,menu)
    if a=="update" or a=="off" or a=="lock" or a=="boot" then
        p.offer,p.remind=nil,nil
        enter(p,a)
    elseif a=="quiet" then
        p.silent=not p.silent p.menu="tray" savePrefs(p)
    elseif a=="later" then p.offer,p.remind=nil,p.clock+120
    elseif a=="system" or a=="personal" or a=="power" or a=="patches" then
        p.offer=nil
        p.menu=a~=menu and a or nil
        if a=="power" then p.powerItem=1 end
    elseif a=="reduce" or a=="hideicons" or a=="plum" or a=="alerts" then
        if a=="reduce" then p.simple=not p.simple
        elseif a=="hideicons" then p.bare=not p.bare
        elseif a=="alerts" then p.silent=not p.silent
        else p.plum=not p.plum end
        p.menu="personal"
        savePrefs(p)
    elseif a:match("^wall[1-7]$") then
        p.wall=tonumber(a:sub(-1))
        p.menu=menu
        savePrefs(p)
    elseif a=="closepanel" then p.menu=nil
    else return false end
    return true
end
local function line(a,label,sub,value)
    return '<div class="luRow" data-action="'..a..'">'..label..'<div class="luMinor">'..sub..'</div><div class="luValue">'..value..'</div></div>'
end
local function toggle(v) return v and "On" or "Off" end
function System.popup(p,walls)
    local m=p.menu
    if not m and p.offer then return html("patchnotice",{}) end
    if m=="power" then
        local function chosen(i) return p.powerItem==i and "marked" or "" end
        return html("power",{pending=p.updated and "hidden" or "",lock=chosen(1),off=chosen(2),boot=chosen(3),update=chosen(4)})
    end
    local captions={system="System",personal="Personalisation",patches="Luma Update"}
    if not captions[m] then return end
    local body={}
    if m=="system" then
        body[1]=line("personal","Personalisation","Background, accent colour and motion","›")
        body[2]=line("processes","Task Manager",#p.order..(#p.order==1 and " app open" or " apps open"),"›")
        body[3]=line("patches","Luma Update",p.updated and "You’re up to date" or "Security and emotional stability rollup",p.updated and "Installed" or "Restart pending")
        body[4]=line("power","Power","Lock, shut down or restart","›")
    elseif m=="personal" then
        local pics={}
        for i,wall in ipairs(walls) do
            pics[i]='<img class="'..(p.wall==i and "picked" or "")..'" data-action="wall'..i..'" src="art/'..wall..(i==7 and '.jpg' or '.png')..'"/>'
        end
        body[1]='<div class="row wallselect luWalls">'..table.concat(pics)..'</div>'
        body[2]=line("plum","Accent colour","Start, taskbar and active window",p.plum and "Mulberry" or "Midnight")
        body[3]=line("hideicons","Desktop icons","Hide the evidence",toggle(not p.bare))
        body[4]=line("reduce","Window animations","Open, minimise, maximise and restore",toggle(not p.simple))
        body[5]=line("alerts","System sound","Play the sign-in chime",toggle(not p.silent))
    elseif m=="patches" then
        body[1]=html("rollup",{head=p.updated and "You’re up to date" or "Restart required",
            action=p.updated and "boot" or "update",button=p.updated and "Restart" or "Update and restart",
            status=p.updated and "Successfully installed" or "Pending restart",pending=p.updated and "hidden" or ""})
    end
    return html("control",{title=captions[m],body=table.concat(body),system=m=="system" and "here" or "",
        personal=m=="personal" and "here" or "",patches=m=="patches" and "here" or ""})
end
return System
