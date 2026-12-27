-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/AfterHours.lua
--  Description: Marcel's in-world workstation, editor, voice channels, lottery receipt and seaside arcade.
-- =====================================================================================================================

local Shell=require("Worktop")
local Studio=require("Highcastle")
local Desk=require("DeskItems")
local Web=require("NightWeb")
local DebtShow=require("DebtShow")
local Desktop={}
local System=require("Luma")
local View=require("DeskView")
local html=View.html
local rooms={"Taco Bell Advisory Group","Palmer Poo TV"}
local friends={{"MR","Marcel"},{"FA","Fin A"},{"GN","George"},{"JH","Josh H"},{"JP","Josh PB"},{"FB","Finlay"}}

local Tasks=require("TaskManager")
local function newSession(s,power,clock)
    local p={app=1,page=0,mail=2,best=0,room=1,quiet={},voice=1,clock=clock or 0,system=power}
    Web.init(p,s,false)
    -- The authored tabs belong to the opening. A restart starts at Gander Home.
    if power and not power.fresh then p.tabs={p.tabs[1]} end
    Shell.init(p)
    s.pc=p
    return p
end

local function state(s)
    return s.pc or newSession(s)
end

local function speaker(p)
    return 2+math.floor(p.clock/4)%(p.room==1 and 5 or 2)
end

local function chosen(a) return a and "chosen" or "" end
local function people(p,kind)
    local out={}
    for n=1,p.room==1 and 6 or 3 do
        local live=not p.quiet[n] and speaker(p)==n
        out[n]=html(kind,{initials=friends[n][1],name=friends[n][2],n=n,
            status=p.quiet[n] and "Muted" or live and "Speaking" or "",talk=live and "talk" or "",
            focus=chosen(p.voice==n+2)})
    end
    return table.concat(out)
end

-- The mock call reacts to what Marcel is sharing, including the extra player after delivery.
local banter={
    desk={"Can you press play?","Why is it still raining?","That’s my bus gone.","Are we live?","Mate, check your post."},
    play={"What’s that blue thing?","Is that meant to fly?","It lives there now.","Keep it. Looks expensive.","Have you named it?"},
    missing={"Where’s the castle?","Well, that fixed the FPS.","Undo. Undo. Undo.","I liked the other one.","At least it runs."},
    extra={"Hang on. Seven of six?","Who else is in here?","I didn’t send a link.","Kick the extra one.","It’s got admin."},
    private={"Just us three then?","Who made me a mod?"},
}

local function voice(s,p)
    local sky=p.run and p.run.env or p.edit.env
    local lines=s.accepted and banter.extra or (sky==3 or sky==4) and banter.missing or p.run and banter.play
        or p.room==2 and banter.private or banter.desk
    local current=speaker(p)
    return html("voice",{one=chosen(p.voice==1),two=chosen(p.voice==2),
        first=p.room==1 and "Connected" or "Join room",second=p.room==2 and "Connected" or "Join room",
        micAction=p.quiet[1] and "Unmute" or "Mute",mic=p.quiet[1] and "Muted" or "Mic on",room=rooms[p.room],count=p.room==1 and 6 or 3,
        people=people(p,"member"),who=friends[current][2],quote=p.quiet[current] and "Muted" or lines[current-1]})
end

local senders={"Divine Lottery","Worcester Wire","Crumbs Club"}
local titles={"Signature required","News from the Severn","Your reward points"}
local stamps={"23:59","22:04","18:21"}
local badges={"DL","W","CC"}
local previews={"You and five friends have won…","Someone’s filmed a ball of light…","Collect ten to redeem a single crumb."}
local function postbox(s,p)
    local first=s.replied and 1 or 2
    local m=p.mail
    local messages={}
    for i=first,3 do
        local signed=i==1 and s.accepted
        messages[#messages+1]=html("message",{num=i,selected=m==i and "selected" or "",
            sender=senders[i],time=stamps[i],subject=signed and "Receipt filed" or titles[i],
            preview=signed and "Signed by Marcel." or previews[i]})
    end
    local subject,body,cta
    if m==1 then
        if s.accepted then
            subject="Delivery confirmed"
            body={"Signed by Marcel.","A guardian has been assigned.","Please ignore the light in the room.","It is meant to be there."}
        else
            subject="Your wish is ready"
            body={"Dear Marcel,","You and five friends have won admission to Heaven","and one wish each. Sign below to take delivery.","Misconduct voids your prize."}
            cta="Sign for delivery"
        end
    elseif m==2 then
        subject="Strange lights over the city"
        body={"Someone’s filmed a ball of light over the Severn.","We’ve sent our reporter out with a net.","","Get the full story in tonight’s late edition."}
        cta="Read the paper"
    else
        subject="You nearly have a biscuit"
        body={"Marcel, you have "..(p.net.data.shPoints or 0).." of 10 stamps.","Collect ten to redeem a single crumb.","","Terms vary by biscuit."}
        cta="View account"
    end
    local note=s.net.data.from1
    return html("mail",{net=note and "Web inbox · "..note.."   ›" or "Open web inbox   ›",count=4-first,messages=table.concat(messages),subject=subject,num=m,
        sender=senders[m],badge=badges[m],time=stamps[m],line1=body[1],line2=body[2],line3=body[3],line4=body[4],
        cta=cta or "Signed",signed=cta and "" or "signed"})
end

-- Twelve drops. The direction controls move one lane per tap and a gull steals a chip.
local drops={2,4,-4,1,3,-2,2,5,-5,4,2,1}
local function arcade(p)
    if p.cabinet then
        local speed=p.cabinetSpeed and p.cabinetSpeed.." DEG/S" or "ENGINE TEST"
        return html("cabinet",{state=rm.guest.running() and speed or "LOADING"})
    end
    local r=p.round or {i=1,lane=3,score=0,t=0}
    local live=p.round and r.i<=#drops
    local item=drops[r.i] or 1
    local lanes={}
    for i=1,5 do lanes[i]=html("lane",{selected=r.lane==i and "lit" or ""}) end
    return html("arcade",{best=p.best,splash=live and "hidden" or "",match=live and "" or "hidden",
        subtitle=p.round and "SCORE   "..r.score.."    /    9" or "Catch the chips. Dodge the gulls.",
        play=p.round and "Play again" or "Start",round=r.i,score=r.score,lanes=table.concat(lanes),
        dx=101+165*math.abs(item),drop=item>0 and "Chip" or "Gull",
        cx=101+165*r.lane,hx=101+165*(r.hit or 1),
        hit=r.hit and r.t<.65 and (r.good and "+1" or "Gull!") or ""})
end

local function animate(p,dt,u,move,step)
    local r=p.round
    if p.page~=3 or not r or r.i>#drops then return false end
    local lane,t=r.lane,r.t
    if move and u.mouseX and u.mouseY and u.mouseX>=226 and u.mouseX<1051 and u.mouseY>=85 and u.mouseY<612 then
        r.lane=1+math.floor((u.mouseX-226)/165)
    end
    r.lane=math.min(5,math.max(1,r.lane+step))
    r.t=r.t+dt*(.79+.054*r.i)
    if r.t>=1 then
        local item=drops[r.i]
        r.hit=nil
        if math.abs(item)==r.lane then
            r.hit,r.good=r.lane,item>0
            r.score=math.max(0,r.score+(item>0 and 1 or -1))
            u.sound("tap")
        end
        r.i,r.t=r.i+1,r.t-1
        if r.i>#drops then p.best=math.max(p.best,r.score) end
        return true
    end
    return lane~=r.lane or (r.hit and t<.65 and r.t>=.65)
end

-- Move only the sprites on normal animation frames. Refresh the layout when
-- a score, lane or window changes, and reapply offsets after that refresh.
local function sprites(p,u,changed)
    local r=p.round
    if r and r.i<=#drops and not p.windows[3].min and (changed or p.dropTime~=r.t) then
        u.place("drop",0,math.floor(374*r.t),1,1)
        if r.hit then u.place("hit",0,-math.floor(109*r.t),1,1) end
        p.dropTime=r.t
    end
    Studio.place(p,u)
end

local Explorer=require("Explorer")
local Pad=require("Notepad")
local Loot=require("LootClient")
local Rejects=require("Rejects")

local function content(s,p,page)
    if page==4 then return Studio.draw(p,s.accepted)
    elseif page==1 then return postbox(s,p)
    elseif page==2 or p.services[page] then return Web.draw(p.services[page] or p,p.page~=page)
    elseif page==3 then return arcade(p)
    elseif page==6 then return Explorer.draw(p)
    elseif page==10 then return Pad.draw(p)
    elseif page==9 then return Tasks.draw(p)
    elseif page==11 then return Loot.draw(p)
    elseif page==13 then return Rejects.match(p)
    elseif page==12 then return Rejects.draw(p)
    else return voice(s,p) end
end

local function dispatch(s,p,a,dx,dy,enter)
    local step=dx~=0 and dx or dy
    local app=tonumber(a:match("^app([1-5])$"))
    if app then
        Shell.launch(s,p,app)
    elseif p.page==6 or p.page==10 then return
    elseif p.page==11 then
        if a~="" or enter then Loot.command(p,a,a=="" and enter) end
    elseif p.page==12 or p.page==13 then
        if a~="" or enter then Rejects.command(p,a,a=="" and enter) end
    elseif p.page==4 then
        if a~="" then Studio.command(p,a)
        elseif rm.input.wasKeyPressed("Enter") then Studio.command(p,"play")
        elseif not p.run and step~=0 then p.edit.brush=(p.edit.brush-1+step)%6+1 end
    elseif p.page==1 then
        local first=s.replied and 1 or 2
        local choice=tonumber(a:match("^mail([1-3])$"))
        if a=="webmail" then Web.go(p,"gander/mail") Shell.launch(s,p,2)
        elseif choice and choice>=first then p.mail=choice
        elseif step~=0 then p.mail=first+(p.mail-first+step)%(4-first)
        elseif enter or a=="send" then
            if p.mail==1 then
                if s.replied and not s.accepted then s.accepted=true end
            else
                Web.go(p,p.mail==2 and 1 or 3)
                Shell.launch(s,p,2)
            end
        end
    elseif p.page==2 or p.services[p.page] then
        local view=p.services[p.page] or p
        Web.input(view,a,dx,dy,enter)
        if view.external then
            Web.openLink(p,view.external)
            view.external=nil
            Shell.launch(s,p,2)
        end
    elseif p.page==3 then
        if not p.cabinet and (a=="play" or enter) and (not p.round or p.round.i>#drops) then
            p.round={i=1,t=0,score=0,lane=3}
        end
    elseif p.page==5 then
        local room=tonumber(a:match("^room([12])$"))
        local mute=tonumber(a:match("^mute([1-6])$"))
        local count=p.room==1 and 8 or 5
        p.voice=room or (mute and mute+2) or ((p.voice-1+step)%count+1)
        if room or mute or enter then
            if p.voice<=2 then p.room=p.voice
            else p.quiet[p.voice-2]=not p.quiet[p.voice-2] end
        end
    end
end

function Desktop.rebind(s)
    View.load()
    if s.pc then
        s.pc.justOpened,s.pc.idleSpeaker=true,nil
        -- Allow the current site to tune in again after a rejected
        -- broadcast has been repaired by a live script edit.
        if not s.pc.debtShow then s.pc.debtError=nil end
    end
end

function Desktop.open(s)
    local p=state(s)
    p.justOpened,p.idleSpeaker=true,nil
    System.look(p)
    if s.replied and not s.accepted then
        p.app,p.dock,p.mail=1,true,1
    end
end

-- Power changes replace the session. A tripped session never signed in, so its
-- first boot keeps the authored browser tabs.
function Desktop.power(s)
    local p=state(s)
    if p.debtShow then DebtShow.close(p) end
    local first=p.system and p.system.cut
    if System.press(p) and not first then newSession(s,p.system,p.clock) end
end
function Desktop.trip(s)
    local p=state(s)
    if p.debtShow then DebtShow.close(p) end
    newSession(s,System.trip(p),p.clock)
end
function Desktop.busy(s)
    return state(s).system~=nil
end
function Desktop.hardware(s)
    return System.hardware(state(s))
end

-- Read every message the cabinet's guest sent this frame. Returns whether the window changed.
local function cabinet(p)
    local changed=false
    while true do
        local name,value=rm.guest.receive()
        if not name then return changed end
        if name=="speed" and p.cabinet then p.cabinetSpeed,changed=value,true end
    end
end

function Desktop.idle(s,u,elapsed)
    rm.guest.focus(false)
    local p=state(s)
    -- Leave any one-shot arena result queued until the player returns to the monitor.
    local dt=elapsed or 0
    if p.debtShow then
        local changed=DebtShow.receive(p,dt)
        if p.debtShow then changed=DebtShow.sync(p,u,false) or changed end
        if changed then p.idleSpeaker=nil end
    elseif not p.matchDisplay then cabinet(p) end
    p.clock=p.clock+dt
    local busy=p.system
    if busy and System.drive(p,u,false) then return end
    local changed=Desk.tick(p) or busy
    changed=Tasks.tick(p) or changed
    changed=System.tick(p) or changed
    changed=Web.advance(p) or changed
    local current=speaker(p)
    if not changed and p.revision==p.net.revision and current==p.idleSpeaker and s.replied==p.wasReplied and s.accepted==p.wasAccepted then return end
    p.revision=p.net.revision
    p.idleSpeaker,p.wasReplied,p.wasAccepted=current,s.replied,s.accepted
    p.dropMenu=nil
    p.motion,p.menu,p.drag,p.press,p.moving=nil,nil,nil,nil,nil
    Shell.draw(s,p,u,content)
    sprites(p,u,true)
end

-- Own the whole monitor from the first blank frame until the client returns.
-- High Street waits for playArena, so its clock stays at zero behind the cards.
local function match(s,p,u,dt)
    local m,l=p.matchDisplay,p.lr
    local function leave(finish)
        rm.guest.focus(false)
        if m.started then
            if not finish and m.ready and rm.guest.running() then
                l.suspended=rm.guest.send("playArena",false)
            else
                rm.guest.stop()
            end
        elseif finish and l.suspended then
            rm.guest.stop()
        end
        Shell.returnFromMatch(s,p,finish)
        Shell.draw(s,p,u,content)
        return false
    end
    if m.live then
        while true do
            local name,won,id,seconds,k,d,a,cs,blue,red,drakes,enemyDrakes=rm.guest.receive()
            if not name then break end
            if name=="arenaResult" then
                Rejects.result(p,won,id,seconds,k,d,a,cs,blue,red,drakes,enemyDrakes)
            end
        end
        if l.completed and (rm.input.wasKeyPressed("Enter") or rm.input.wasGamepadPressed("South")) then
            return leave(true)
        end
    end
    if rm.input.wasKeyPressed("Backspace") or rm.input.wasGamepadPressed("East") then return leave(true) end
    if rm.input.wasKeyPressed("Home") then return leave(l.completed==true) end
    if m.live then
        if not rm.guest.running() then return leave(false) end
        rm.guest.focus(true)
        return false
    end
    m.age=m.age+dt
    if m.age<1.65 then
        local badge=m.age>=.65 and "" or "hidden"
        if m.badge~=badge then
            u.show(html("blank",{badge=badge}))
            m.badge=badge
        end
        return false
    end
    if not m.started then
        if l.suspended and rm.guest.running() and not p.cabinet then
            m.ready=true
        else
            if not rm.guest.start("HighStreet") then return leave(false) end
            p.cabinet,p.cabinetSpeed=nil,nil
        end
        l.suspended=nil
        m.started=true
    elseif not rm.guest.running() then
        return leave(false)
    else
        -- Guest starts are serviced between updates. Only trust running on a later frame.
        m.ready=true
    end
    if u.click and u.action then
        local card=u.action:match("^13:(card:%d+)$")
        if card then Rejects.command(p,card,false) end
    end
    -- Keep the monitor input label over the first 1.25 seconds of the cards.
    m.cardsAt=m.cardsAt or m.age
    local badge=m.age-m.cardsAt<1.25
    if Rejects.tick(p,dt) or m.badge~=badge then
        local osd=badge and '<div class="luInput">DisplayPort 1</div>' or ""
        u.show(Rejects.match(p)..osd)
        m.badge=badge
    end
    if l.ready and m.ready then
        m.complete=m.complete or m.age
        if m.age-m.complete>=1.5 and not u.down then
            local picks={}
            for i=1,5 do
                picks[i]=l.locks[i==3 and "me" or i]
                picks[i+5]=l.locks["e"..i]
            end
            if not rm.guest.send("playArena",true,table.concat(picks,",")) then return leave(false) end
            u.show('<img style="position:absolute;left:0;top:0;width:1280px;height:720px;" src="guest.view"/>')
            m.live=true
        end
    end
    return false
end

function Desktop.update(s,dt,u)
    rm.guest.focus(false)
    local p=s.pc
    local prior=speaker(p)
    p.clock=p.clock+dt
    local showChanged=p.debtShow and DebtShow.receive(p,dt)
    if p.matchDisplay then return match(s,p,u,dt) end
    local wasBusy=p.system
    if wasBusy then
        if rm.input.wasKeyPressed("Backspace") or rm.input.wasGamepadPressed("East") then return true end
        if System.drive(p,u,true) then return false end
        local ctrl=rm.input.isKeyDown("LeftCtrl") or rm.input.isKeyDown("RightCtrl")
        if u.click or rm.input.wasKeyPressed("Enter") or (not ctrl and rm.input.wasKeyPressed("Space")) or rm.input.wasGamepadPressed("South") then
            u.action,u.click=nil,false
            p.justOpened=true
        end
    end
    local leave,dirty=Shell.update(s,p,u,dt,dispatch,animate)
    if p.page==2 then dirty=DebtShow.tune(p) or dirty end
    if p.debtShow then dirty=DebtShow.sync(p,u,not leave) or dirty end
    dirty=dirty or showChanged
    if p.matchDisplay then return match(s,p,u,0) end
    if p.system then
        -- Only power actions start a clean session. Keep the current session
        -- behind a lock, including its unsaved work and window stack.
        if p.system.mode~="lock" then p=newSession(s,p.system,p.clock) end
        System.drive(p,u,false)
        return false
    end
    dirty=dirty or wasBusy
    if leave then return true end
    if (p.page==2 or p.services[p.page]) and not p.menu and not p.drag then
        dirty=Web.tick(p.services[p.page] or p,dt,u) or dirty
    end
    if p.page==4 and not p.dock and not p.menu and not p.drag then
        local x,y=Shell.client(p,4,u)
        dirty=Studio.step(p,dt,u,x,y) or dirty
    else p.edit.drawing=nil end
    local playing=p.cabinet and p.page==3 and not p.dock and not p.menu and not p.drag
    if playing then rm.guest.focus(true) end
    if not p.debtShow then dirty=cabinet(p) or dirty end
    dirty=Loot.tick(p,dt) or dirty
    dirty=Rejects.tick(p,dt) or dirty
    if playing and rm.input.wasKeyPressed("R") then rm.guest.send("reset") end
    local changed=View.load() or dirty or prior~=speaker(p) or p.revision~=p.net.revision
    p.revision=p.net.revision
    if changed then Shell.draw(s,p,u,content) end
    Loot.progress(p,u)
    if not changed then Rejects.motion(p,u,false) end
    sprites(p,u,changed)
end

return Desktop
