-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Broadcast.lua
--  Description: Run the show-credit table, editing window, chip animations, strip and receipts.
-- =====================================================================================================================

local Bets = require("Bets")
local Reels = require("Reels")
local Payday = require("Payday")
local PinkSlip = require("PinkSlip")
local Vault = require("Vault")
local BlastOff = require("BlastOff")
local Audio = require("ShowAudio")
local rocketIds = require("BlastRefs")
local booth = require("PaydayRefs")
local art = require("TableRefs")
local BonusOverlay = require("BonusOverlay")
local Audience = require("Audience")
local M = {duration=12, resultTime=4.3}
local floor, sin, cos, pi, max, min = math.floor, math.sin, math.cos, math.pi, math.max, math.min
local fmt = Bets.format
-- Keep full cents on the ledger. A single chip and its value key remain
-- ungrouped so that both still have identical lettering at the table.
local function credits(units)
    local digits,tail=fmt(math.abs(units)):match("^(%d+)(.*)$")
    local grouped=digits:reverse():gsub("(%d%d%d)","%1,"):reverse():gsub("^,","")
    return (units<0 and "-" or "")..grouped..tail
end
local function amountSize(label)
    return #label<=7 and 27 or #label<=9 and 22 or #label<=11 and 18 or 15
end
local function odds(i)
    if i==5 then return "2-50" end
    if i==6 then return "2-"..PinkSlip.maximum end
    if i==7 then return "2-"..Vault.maximum end
    if i==8 then return "5-"..BlastOff.maximum end
    return tostring(Bets.pays[i])
end
local cardX = {309,473,309,473,653,817,653,817}
local cardY = {451,451,540,540,451,451,540,540}
local groupX = {468,812}
local function clamp(x) return max(0,min(1,x)) end
local function ease(x) x=clamp(x) return x*x*(3-2*x) end
local function chipX(id) return 481+53*(id-1) end
local function prop(n,kind,k,v)
    if n[k] ~= v then
        n.obj:setProperty(kind,k,v)
        n[k]=v
    end
end
local function rect(n,k,v) prop(n,"UiRect",k,floor(v+.5)) end
local function move(n,x,y)
    rect(n,"x",x)
    rect(n,"y",y)
end
local function box(n,x,y,w,h)
    move(n,x-w*.5,y-h*.5)
    rect(n,"width",w)
    rect(n,"height",h)
end
local function show(n,on)
    on=not not on
    if n.active~=on then n.obj.active=on n.active=on end
end
local function picture(n,name) prop(n,"UiImage","texture",assert(art.pictures[name])) end
local function alpha(n,a) prop(n,"UiImage","opacity",floor(255*clamp(a)+.5)/255) end
local function text(n,v) prop(n,"UiText","text",v) end
local function size(n,v) prop(n,"UiText","size",floor(v+.5)) end
local function play(h,key) rm.audio.play(h[key].obj) end
local chipSounds={"chip1","chip2","chip3"}
local mixBuses={"Effects","Music","Voice"}

-- ShowSession owns Master while the stream is in the background. The
-- table speaker keeps its own mix, including any already silent channels.
local function mute(s)
    local saved=s.volume
    -- A live reload from the effects-only speaker can carry a single gain.
    if type(saved)~="table" then saved={Effects=saved} end
    for _,bus in ipairs(mixBuses) do
        if saved[bus]==nil then saved[bus]=rm.audio.getBusVolume(bus) end
        rm.audio.setBusVolume(bus,0)
    end
    s.volume=saved
end

local function unmute(s)
    for _,bus in ipairs(mixBuses) do rm.audio.setBusVolume(bus,s.volume[bus]) end
    s.volume=nil
end

local function signed(v) return (v>=0 and "+" or "")..fmt(v) end
local function story(s,msg)
    local feed=s.feed
    if #feed>=8 then table.remove(feed,8) end
    table.insert(feed,1,msg)
end
local function hint(h,clock,msg)
    h.notice,h.untilTime=msg,clock+1.25
end

function M.new(s)
    s.book=Bets.new()
    s.left=M.duration
    s.feed={"Place a chip or watch the wheel.","Welcome to Crazy Wheel."}
end

function M.bind(s)
    local h={time=-1,hover="",height=720,fly={},chips={},cards={},chipSound=0}
    if s.volume then mute(s) end
    for key,id in pairs(art.nodes) do
        h[key]={obj=assert(rm.scene.findByGuid(id),"Missing table part "..key)}
    end
    for key,id in pairs(booth) do
        if key~="Token" and key~="Plunger" then h[key]={obj=assert(rm.scene.findByGuid(id),"Missing Payday "..key)} end
    end
    -- The scene uses a number-one placeholder until the first broadcast frame.
    for i=1,21 do show(h["History"..i],false) end
    h.cue=function(key) play(h,key) end
    h.rockets={}
    for i=1,3 do
        local function node(key)
            return {obj=assert(rm.scene.findByGuid(rocketIds[key..(i-1)]))}
        end
        h.rockets[i]={ticket=node("Choice"),glow=node("Halo"),label=node("Label")}
    end
    for i=1,8 do show(h["Coin"..i],false) end
    for i=1,16 do show(h["Spark"..i],false) end
    text(h.Heading1,"CHANCE")
    h.red,h.white=Vec3(1,.37,.29),Vec3(1,1,1)
    for i=1,8 do
        local k=tostring(i)
        text(h["Name"..k],Bets.names[i])
        text(h["Odds"..k],string.format("%.1f%%",100*Reels.chance(i>4,Bets.counts[i])))
        text(h["Pays"..k],odds(i).."x")
        h.cards[i]={card=h["Card"..k],image=h["Ticket"..k],shine=h["Glow"..k],
                    slip=h["Wager"..k],back=h["Backing"..k],stack=h["Stack"..k],label=h["Stake"..k],lift=0}
    end
    for i=1,7 do h.chips[i]={image=h["Chip"..i],lift=0} end
    text(h.Policy,"Weighted wheel. Bonus chance per spin is 20%.\nReel matches multiply profit by 2x to 25x.\nPayday pays the coin. Pink Slip pays the tray.\nPick a Vault safe or a Blast Off colour.\nThe show picks for you if time runs out.\nRight-click removes. Backspace clears. H hides.\nLocal show credits only. No cash value.")
    -- Keep the reference scene and all its GUIDs compatible, including
    -- rebinds while a round is already in progress.
    for _,node in ipairs({h.Win,h.Frame,h.Winner,h.ResultTitle,h.Prize,h.CueIcon,h.Record,
                         h.FeedButton,h.Chat,h.TableLabel,h.HotTag,h.HotText}) do
        show(node,false)
    end
    -- The old receipt's centred labels give each line a dark offset below its face.
    for _,node in ipairs({h.ReturnLabel,h.NetLabel}) do
        text(node,"YOU WON!")
        size(node,24)
    end
    prop(h.ReturnLabel,"UiText","color",Vec3(.025,.009,.024))
    prop(h.ReturnValue,"UiText","color",Vec3(.23,.055,.005))
    prop(h.NetLabel,"UiText","color",h.white)
    prop(h.NetValue,"UiText","color",Vec3(1,.76,.21))
    for _,card in ipairs(h.cards) do
        show(card.slip,false)
        show(card.back,false)
    end
    h.tools={h.ChatIcon,h.Audio,h.Clean,h.Rules,h.Info}
    picture(h.Rules,"tag")
    move(h.Open,0,0)
    show(h.Rack,false)
    box(h.Provider,953,35,103,24)
    alpha(h.Provider,.65)
    move(h.Log,976,63)
    box(h.Hint,640,332,258,36)
    box(h.TipText,640,331,252,36)
    size(h.TipText,17)
    prop(h.LockText,"UiText","color",h.white)
    prop(h.HotValue,"UiText","color",h.white)
    BonusOverlay.bind(h,{show=show,box=box,text=text,size=size,alpha=alpha,picture=picture})
    Audience.bind(h,{show=show,box=box,move=move,text=text,size=size,alpha=alpha,picture=picture,
                     prop=prop,ease=ease,credits=credits})
    s.refs.hud=h
end

local controls={"feed","audio","clean","history","rules"}
local function controlX(i) return 1052+48*(i-1) end
local function contains(x,y,cx,cy,r)
    return (x-cx)^2+(y-cy)^2<=r*r
end

-- Pointer coordinates are inside the camera image. The table stays on the
-- bottom edge, with an independent masthead at the top of taller windows.
local function hit(s,h,p)
    if not p then return "" end
    local height=min(2160,max(720,math.ceil(1280/p.aspect)))
    h.height=height
    local x,y=640+p.x*p.aspect*height*.5,(1-p.y)*height*.5
    local top=y
    y=y+720-height
    if s.hidden then return "restore" end
    if h.guide then
        if (x>792 and y<148) or x<425 or x>855 or y<88 or y>622 then return "rules" end
        return ""
    end
    if Audience.hitChat(h,x,top) then return "chat" end
    for i,key in ipairs(controls) do
        if contains(x,top,controlX(i),35,22) then return key end
    end
    if (h.log or h.history) and x>=976 and x<=1262 and top>=63 and top<=367 then return "panel" end
    local pick=BonusOverlay.hit(s,h,x,y)
    if pick then return "rocket",pick end
    if s.book.locked or s.left>M.duration-.36 then return "" end
    if y>640 and y<698 then
        if x>304 and x<431 then return "undo" end
        if x>849 and x<983 then return "double" end
        for i=1,7 do
            if contains(x,y,chipX(i),669,26) then return "chip",i end
        end
    end
    for i=1,2 do
        if contains(x,y,groupX[i],535,31) then return "ticket",8+i end
    end
    for i=1,8 do
        local u,v=x-cardX[i],y-cardY[i]
        if u>=0 and u<154 and v>=-3 and v<79 then return "ticket",i end
    end
    return ""
end

local function edit(s,h,kind,id,remove)
    local b=s.book
    local before=b.stakes
    local success
    if kind=="chip" then
        Bets.select(b,id)
        h.selection=s.clock
        play(h,"BetPick")
        return
    elseif kind=="ticket" then
        success=(remove and Bets.remove or Bets.add)(b,id)
    elseif kind=="undo" then
        success=(remove and Bets.clear or Bets.undo)(b)
    elseif kind=="double" then
        if b.total>0 then
            success=Bets.double(b)
        elseif b.balance<10 then
            if Bets.refill(b) then hint(h,s.clock,"1,000 show credits refilled") end
            return
        elseif b.last then
            success=Bets.repeatLast(b)
        else
            hint(h,s.clock,"Choose a ticket first")
            return
        end
    else return end
    if not success then
        hint(h,s.clock,(remove or kind=="undo") and "No chips to remove" or "Not enough credits")
        return
    end
    local n=0
    for i=1,8 do
        if b.stakes[i]~=before[i] then
            n=n+1
            h.fly[i]=s.clock+.026*(n-1)
        end
    end
    if kind=="undo" and remove then
        Audio.fx(s,"clear",.48)
    elseif kind=="undo" or remove then
        play(h,"BetUndo")
    elseif n>1 or kind=="double" then
        play(h,"BetGroup")
    else
        -- Rotate only on successful placements, independent of show draws.
        h.chipSound=h.chipSound%#chipSounds+1
        Audio.fx(s,chipSounds[h.chipSound],.60)
    end
end

function M.input(s,dt)
    local h,b=s.refs.hud,s.book
    local kind=s.bonus and s.bonus.kind
    local duration=kind=="vault" and Vault.duration or kind=="pink" and PinkSlip.duration
                or kind=="blast" and BlastOff.duration
    local finished=duration and s.bonus.elapsed>=duration or not duration and s.rest>=M.resultTime
    if b.receipt and finished then
        assert(Bets.open(b))
        b.openedAt=s.clock
        s.bonus=nil
        s.left=M.duration
        h.fly={}
        if dt<M.duration then Audio.fx(s,"open",.42) end
        story(s,"Round "..b.round.."   /   Bets open")
    end
    local p=rm.input.pointer and rm.input.pointer()
    local left=rm.input.wasMousePressed("Left") or (p and p.down and not h.down)
    h.pressed=left
    h.down=p and p.down or false
    local right=rm.input.wasMousePressed("Right")
    local kind,id=hit(s,h,p)
    h.blocked=h.guide or s.hidden or kind~="" or rm.input.wasKeyPressed("H")
    h.hover,h.id=kind,id
    local closed=false
    if rm.input.wasKeyPressed("H") or left and (kind=="clean" or kind=="restore") then
        s.hidden=not s.hidden
        h.guide,h.log,h.history=false,false,false
    elseif left and kind=="chat" then
        h.foldChat=not h.foldChat
    elseif left and kind=="rocket" then
        if BlastOff.choose(s.bonus,id) then Audio.fx(s,"pointer"..id,.92) end
    elseif left and kind=="rules" then
        h.guide,h.log,h.history=not h.guide,false,false
        play(h,"BetPick")
    elseif left and kind=="feed" then
        h.log,h.history=not h.log,false
        play(h,"BetPick")
    elseif left and kind=="history" then
        h.log,h.history=false,not h.history
        play(h,"BetPick")
    elseif left and kind=="audio" then
        if s.volume then unmute(s) else mute(s) end
    end
    if b.locked then return false end
    local last=math.ceil(s.left)
    s.left=max(0,s.left-dt)
    if not h.guide and not s.hidden and s.left>0 then
        if rm.input.wasKeyPressed("Backspace") then
            edit(s,h,"undo",nil,true)
        elseif left or right then
            edit(s,h,kind,id,right)
        end
    end
    if s.left<=0 then
        assert(Bets.lock(b))
        play(h,"BetLock")
        story(s,"Bets closed   /   "..fmt(b.total).." credits")
        h.notice=nil
        closed=true
    elseif math.ceil(s.left)~=last and s.left<=3 then play(h,"BetTime") end
    return closed
end

function M.pay(s)
    local b=s.book
    assert(Bets.settle(b,s.spin.sector,s.pair.factor,s.bonus))
    local r=b.receipt
    story(s,Bets.names[r.id].."   /   "..(r.factor*r.base).."x profit")
    if r.stake>0 then story(s,"Returned "..fmt(r.returned).."   /   "..signed(r.net)) end
end

-- Keep the actual ticket and its stake together through the stop. Let the
-- other row clear before crossing its path. Cabinets have no grid in shot.
local ticketHold=3.3
local function ticketStart(r) return r.id>4 and .32 or .14 end
local function resultPose(s,r,i,x,y)
    local t=s.rest
    if i~=r.id then
        return x,y+160*ease(t/.26),120,61
    end
    local cabinet=r.id>4
    local rise=ease((t-ticketStart(r))/.38)
    local exit=ease((t-ticketHold+.32)/.32)
    local w=120+80*rise+10*sin(pi*rise)
    local height=w*79/154
    local cx=cabinet and 640 or x+60+(640-x-60)*rise
    local start=cabinet and 800 or y+30.5
    local cy=start+(636-start)*rise-12*sin(pi*rise)+170*exit
    return cx-w*.5,cy-height*.5,w,height
end

local function winLine(face,depth,y,offset,opacity)
    local a=floor(255*opacity+.5)/255
    box(depth,337,y+offset,640,64)
    box(face,337,y,640,64)
    prop(depth,"UiText","opacity",a)
    prop(face,"UiText","opacity",a)
end

local function revealProfit(s,h,r)
    -- A paid ticket can still leave the whole slip down.
    local t=r and s.rest-ticketStart(r)-.36
    local visible=r and r.net>0 and t>=0 and s.rest<ticketHold-.25
    show(h.Win,visible)
    if not visible then return end
    if h.announced~=r then
        h.announced=r
        local amount="\u{a3}"..credits(r.net)
        local px=#amount<=12 and 52 or #amount<=18 and 42 or 32
        text(h.NetValue,amount)
        text(h.ReturnValue,amount)
        size(h.NetValue,px)
        size(h.ReturnValue,px)
    end
    local card=h.cards[r.id]
    move(h.Win,card.x+card.w*.5-337,card.y-96)
    local fade=ease((ticketHold-.25-s.rest)/.25)
    local title=ease(t/.18)
    local value=ease((t-.09)/.26)
    winLine(h.NetLabel,h.ReturnLabel,15+9*(1-title),2,title*fade)
    winLine(h.NetValue,h.ReturnValue,56+13*(1-value)-5*sin(pi*value),3,value*fade)
end

local function betting(s,h,b,age,fold,dt)
    local left=s.left
    local n=math.ceil(left)
    local arc=min(60,max(1,math.ceil(left*60/M.duration)))
    local t=left/M.duration*2*pi
    show(h.Clock,not b.locked)
    show(h.Count,not b.locked)
    show(h.Arc,not b.locked)
    show(h.Tip,not b.locked)
    if not b.locked then
        text(h.Count,tostring(n))
        -- Scale the artwork instead of allocating new font atlases.
        local pulse=(n<=3 and 5 or 2)*(1-clamp((n-left)*4))
        local radius=(68+pulse)*.5
        box(h.Clock,640,406,2*radius,2*radius)
        box(h.Arc,640,406,2*radius,2*radius)
        box(h.Count,640,405,90,68)
        size(h.Count,38)
        prop(h.Count,"UiText","color",n<=3 and h.red or h.white)
        picture(h.Arc,"arc"..arc)
        box(h.Tip,640+(radius-2.5)*sin(t),406-(radius-2.5)*cos(t),21,21)
    end
    local r=b.receipt
    local boost=b.locked and not r and s.pair.feature and Bets.id(s.pair.feature)
    local hover=h.hover=="ticket" and h.id or 0
    local follow=1-math.exp(-19*dt)
    for i,c in ipairs(h.cards) do
        local over=hover==i or hover==(i<=4 and 9 or 10)
        c.lift=c.lift+follow*((over and 1 or 0)-c.lift)
        local appear=ease((age-((i-1)%2)*.035-floor((i-1)/4)*.07)/.25)
        local lift=c.lift*5*(1-fold)
        local x=cardX[i]+(391+126*((i-1)%2)+252*floor((i-1)/4)-cardX[i])*fold
        local y=cardY[i]+(577+67*(floor((i-1)/2)%2)-cardY[i])*fold+(1-appear)*230-lift
        local w,d=154-34*fold,79-18*fold
        local winner=r and r.id==i
        if r then x,y,w,d=resultPose(s,r,i,x,y) end
        c.x,c.y,c.w,c.d=x,y,w,d
        c.visible=not r or winner or (r.id<=4 and s.rest<.26)
        show(c.card,c.visible)
        move(c.card,x,y)
        box(c.image,w*.5,d*.5,w+lift,d+lift*.5)
        local shadow=h["Shadow"..i]
        box(shadow,w*.5,d*.5+5,w+26,d+26)
        alpha(shadow,winner and 1 or 1-.74*fold)
        alpha(c.image,(winner or boost==i) and 1 or 1-fold*(b.stakes[i]>0 and .25 or .64))
        local light=max(c.lift,b.stakes[i]>0 and .56 or 0)*(1-fold)
        if winner then light=.85+.15*cos(6*s.rest) end
        if boost==i then light=.76+.24*cos(5*s.clock) end
        show(c.shine,light>.02)
        if light>.02 then
            box(c.shine,w*.5,d*.5,w+26,d+26)
            alpha(c.shine,light)
        end
    end
    for i,x in ipairs(groupX) do
        local y=535+230*(1-ease((age-.1)/.27))
        local w=hover==8+i and 69 or 62
        local group=h["Group"..i]
        show(group,not b.locked)
        box(group,x,y,w,w)
    end
    show(h.Rail,fold<1)
    if fold>=1 then return end
    move(h.Rail,0,90*max(fold,1-ease((age-.22)/.16)))
    local selected=b.chip
    local halo=69+2*sin(s.clock*4)
    box(h.Halo,chipX(selected),665,halo,halo)
    for i,c in ipairs(h.chips) do
        local over=h.hover=="chip" and h.id==i
        c.lift=c.lift+follow*((over and 1 or 0)-c.lift)
        local pop=i==selected and h.selection and 1-clamp((s.clock-h.selection)*4) or 0
        local w=46+c.lift*3+(i==selected and 5 or 0)+pop*7
        box(c.image,chipX(i),669-c.lift*3-(i==selected and 4 or 0),w,w)
        alpha(c.image,b.balance<Bets.chips[i] and .55 or 1)
    end
    local again=b.total==0 and (b.balance<10 or b.last)
    picture(h.Double,again and "repeat" or "double")
    text(h.DoubleLabel,again and (b.balance<10 and "REFILL" or "REPEAT") or "DOUBLE")
    alpha(h.Double,(again or b.total>0) and 1 or .66)
    alpha(h.Undo,#b.undo>0 and 1 or .66)
    local undo=h.hover=="undo" and 48 or 44
    local twice=h.hover=="double" and 48 or 44
    box(h.Undo,402,669,undo,undo)
    box(h.Double,878,669,twice,twice)
end

local function slip(s,h,b,tableVisible)
    for i,c in ipairs(h.cards) do
        local amount=b.stakes[i]
        local visible=tableVisible and c.visible and amount>0
        show(c.stack,visible)
        show(c.label,visible)
        if visible then
            local chip=b.chip
            for z=7,1,-1 do
                if amount>=Bets.chips[z] then chip=z break end
            end
            local x,y=c.x+c.w-20,c.y+20
            local a=h.fly[i] and clamp((s.clock-h.fly[i])/.22) or 1
            if a<1 then
                local f=ease(a)
                x=x*f+chipX(b.chip)*(1-f)
                y=y*f+666*(1-f)-67*sin(pi*f)
            end
            local label=fmt(amount)
            local w=(#label>4 and 43 or 37)+sin(a*pi)*10
            picture(c.stack,"stack"..chip)
            box(c.stack,x,y,w,w)
            box(c.label,x,y-1,w,w)
            size(c.label,#label<=2 and 17 or #label<=4 and 13 or 10)
            text(c.label,label)
        end
    end
end

-- Debt365 supplies its own session strip. Standalone shows shuffle
-- once on first display and keep the same strip through a script reload.
local function openingHistory()
    local stops={5,6,7,8}
    for i=5,21 do
        local n=math.random(43)
        stops[i]=n<=19 and 1 or n<=32 and 2 or n<=39 and 3 or 4
    end
    for i=#stops,2,-1 do
        local j=math.random(i)
        stops[i],stops[j]=stops[j],stops[i]
    end
    return table.concat(stops)
end

local function resultId(book,i)
    local history=book.history
    if history[i] then return history[i].id end
    book.earlier=book.earlier or openingHistory()
    return book.earlier:byte(i-#history)-48
end

local function toolbar(s,h,dt)
    picture(h.Audio,s.volume and "quiet" or "sound")
    local follow=1-math.exp(-19*dt)
    for i,node in ipairs(h.tools) do
        local key=controls[i]
        local over=h.hover==key or key=="feed" and h.log or key=="history" and h.history or key=="rules" and h.guide
        local lift=node.lift or 0
        lift=lift+follow*((over and 1 or 0)-lift)
        node.lift=lift
        local w=40+4*lift
        -- Chat belongs to the top anchor, the others to the table.
        box(node,controlX(i),35+(i==1 and 0 or 720-h.height),w,w)
        alpha(node,.85+.15*lift)
    end
    show(h.Guide,h.guide)
    Audience.draw(s,h)
    if h.log or h.history then
        text(h.FeedTitle,h.log and "TABLE FEED" or "RECENT RESULTS")
        for i=1,8 do
            local message=s.feed[i]
            if h.history then
                local r=s.book.history[i]
                message=Bets.names[resultId(s.book,i)]
                if r and r.base then message=message.."    "..(r.base*(r.factor or 1)).."x" end
            end
            text(h["Line"..i],message or "")
        end
    end
end

-- Match the inset inside the printed gold rim on the 450 x 231 ticket.
local function ticketFooter(h,id,value,originY)
    local c=h.cards[id]
    local x,y=c.x+c.w*.5,c.y+c.d*196/231-originY
    local w,d=c.w*(id>4 and 224 or 198)/450,c.d*49/231
    picture(h.Hot,"boostPlate")
    box(h.Hot,x,y,w,d)
    box(h.HotValue,x,y,w,d+4)
    prop(h.HotValue,"UiText","color",h.audience.gold)
    text(h.HotValue,value.."x")
    size(h.HotValue,c.w<155 and 14 or 20)
end

local function reel(s,h,b,bonus,result)
    local pair=s.pair
    local closed=b.locked and pair.running and pair.elapsed>.30 and pair.elapsed<1.55
    local boost=b.locked and not b.receipt and not bonus and pair.feature
    -- The two spare labels also carry audience amounts during settlement.
    show(h.Feature,closed or boost or b.receipt)
    if b.receipt then move(h.Feature,0,720-h.height) end
    show(h.Logo,not bonus)
    show(h.HotIcon,false)
    local r=b.receipt
    local replace=result and (r.id>4 or r.factor>1)
    show(h.Hot,closed or boost or replace)
    show(h.HotValue,closed or boost or replace)
    if replace then
        ticketFooter(h,r.id,r.base*r.factor,720-h.height)
    elseif closed then
        local y=529+14*(1-ease((pair.elapsed-.30)/.20)+ease((pair.elapsed-1.35)/.20))
        move(h.Feature,559,y)
        picture(h.Hot,"lockPlate")
        box(h.Hot,81,17,162,34)
        box(h.HotValue,81,16,162,34)
        prop(h.HotValue,"UiText","color",h.white)
        text(h.HotValue,"Bets closed")
        size(h.HotValue,18)
    elseif boost then
        -- The reel replaces the printed footer of its matching ticket.
        -- Leave the stake chip and the number or bonus artwork in place.
        move(h.Feature,0,0)
        ticketFooter(h,Bets.id(boost),pair.value,0)
    end
end

local function recent(s,h,b,clear)
    local r=b.receipt
    if h.round~=b.round or h.done~=r or h.clear~=clear then
        h.round,h.done,h.clear=b.round,r,clear
        local y=611
        for i=1,21 do
            local node=h["History"..i]
            show(node,not clear)
            if not clear then
                picture(node,"mark"..resultId(b,i))
                box(node,1015+(i-1)%7*38,y+floor((i-1)/7)*38,32,32)
            end
        end
        h.newestY=y
    end
    if r and not clear and h.History1.active then
        local w=32+6*sin(pi*clamp(s.rest/.32))
        box(h.History1,1015,h.newestY,w,w)
    end
end

function M.draw(s)
    local h,b=s.refs.hud,s.book
    local tick=floor(s.clock*90)
    local changed=h.balance~=b.balance or h.locked~=b.locked or h.chip~=b.chip or h.hidden~=s.hidden
    if tick==h.time and not changed and h.done==b.receipt then return end
    local dt=(tick-h.time)/90
    h.time=tick
    h.hidden=s.hidden
    show(h.Canvas,not s.hidden)
    if s.hidden then return end
    prop(h.Canvas,"UiCanvas","referenceHeight",h.height)
    local r=b.receipt
    local age=M.duration-s.left
    local bonus=s.bonus and s.bonus.elapsed>=Payday.cut
    local blast=bonus and s.bonus.kind=="blast"
    local fold=b.locked and ease(s.pair.elapsed/.30) or 0
    local result=r and s.rest<ticketHold
    local tableVisible=result or (not bonus and not r)
    if changed then
        h.balance,h.locked,h.chip=b.balance,b.locked,b.chip
        local balance,total=credits(b.balance),credits(b.total)
        text(h.Balance,balance)
        text(h.Total,total)
        size(h.Balance,amountSize(balance))
        size(h.Total,amountSize(total))
    end
    show(h.Open,tableVisible)
    alpha(h.Shade,bonus and .08 or .52-fold*.38)
    if tableVisible then betting(s,h,b,age,fold,dt) end
    slip(s,h,b,tableVisible)
    reel(s,h,b,bonus,result)
    revealProfit(s,h,r)
    toolbar(s,h,dt)
    BonusOverlay.draw(s,h,s.bonus)
    recent(s,h,b,bonus and not (blast and s.bonus.elapsed>=BlastOff.duration-1.05))
    local msg=not bonus and not h.guide and h.notice and s.clock<h.untilTime and h.notice
    show(h.Hint,msg)
    show(h.TipText,msg)
    if msg then text(h.TipText,msg) end
end

function M.stop(s)
    for _,key in ipairs({"Shuffle","Red","Blue","Launch","Land","Shine"}) do
        rm.audio.stop(s.refs.hud[key].obj)
    end
    for _,key in ipairs({"Pick","Land","Undo","Time","Group","Lock","Pay"}) do
        rm.audio.stop(s.refs.hud["Bet"..key].obj)
    end
    if s.volume then unmute(s) end
end

return M
