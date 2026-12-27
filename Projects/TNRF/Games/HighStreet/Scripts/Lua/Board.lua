-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Board.lua
--  Description: Bind the draft, team scoreboard, siege bars and animated rival rigs.
-- =====================================================================================================================

local refs=require("MatchRefs")
local heroes=require("Champions")
local Match=require("Match")
local Spells=require("BotSpells")
local Shop=require("Shop")
local Motion=require("BinlidMotion")
local LifeBar=require("LifeBar")
local Board={}
local ids={"binlid","forklift","hedge","badger","kettle","pylon","warden","dart","lollipop","seer"}
local roles={"TOP","JUNGLE","MID","BOTTOM","SUPPORT"}
local function set(node,component,key,value)
    if node[key]~=value then
        node.obj:setProperty(component,key,value)
        node[key]=value
    end
end
local function rect(n,k,v) set(n,"UiRect",k,math.floor(v+.5)) end
local function move(n,x,y) rect(n,"x",x) rect(n,"y",y) end
local function text(n,str) set(n,"UiText","text",tostring(str)) end
local function show(n,v)
    if n.active~=v then n.obj.active=v n.active=v end
end
local function color(n,v) set(n,"UiPanel","color",v) end
local function picture(n,id) set(n,"UiImage","texture",id) end
local function timer(t)
    t=math.ceil(math.max(0,t))
    return string.format("%02d:%02d",t//60,t%60)
end
function Board.start(s)
    if not rm.scene.findByGuid(refs.Board) then return end
    -- A running match from before the new font and seals were imported keeps
    -- using the resident font and tower crest until the next scene load.
    local h={fullArt=true,serifLoaded=true}
    s.board=h
    for k,id in pairs(refs) do
        if type(id)=="string" then
            local obj=assert(rm.scene.findByGuid(id),"Missing match object "..k)
            local n={obj=obj,active=obj.active}
            if k:sub(1,3)=="Bot" then n.t=obj:getTransform() end
            h[k]=n
        end
    end
    for i=1,#ids do
        local k="Plate"..i
        if h[k] and h[k.."Trail"] then
            local life={trail=h[k.."Trail"],glow=h[k.."Flash"],ticks={}}
            while h[k.."Tick"..(#life.ticks+1)] do life.ticks[#life.ticks+1]=h[k.."Tick"..(#life.ticks+1)] end
            h[k].life=life
        end
    end
    h.blue,h.red,h.gold,h.lock,h.ink=Vec3(.04,.68,.72),Vec3(.92,.075,.055),Vec3(.95,.60,.12),Vec3(.21,.26,.3),Vec3(.008,.025,.05)
    h.selected=Vec3(.014,.15,.17)
    for i,id in ipairs(ids) do
        text(h["Pick"..i.."Title"],heroes[id].name)
        text(h["Pick"..i.."Role"],roles[(i+1)//2])
    end
    s.pickOpen=not s.embedded
    show(h.Picker,s.pickOpen)
    if s.pickOpen then s.hud.Canvas.object.active=false end
    Shop.start(s)
end
function Board.enter(s,id,draft)
    Match.start(s,id,draft)
    local h=s.board
    show(h.Picker,false)
    s.hud.Canvas.object.active=true
    for i=1,3 do
        s.hud["Unit"..i].object.active=false
        s.hud["Blip"..i].object.active=false
    end
    for _,k in ipairs({"Face","Marker"}) do
        s.hud[k].object:setProperty("UiImage","texture",refs.portraits[s.champion])
    end
    for i,u in ipairs(s.teams) do
        local k="Row"..i
        local id=u.heroId or s.champion
        picture(h[k.."Face"],refs.portraits[id])
        text(h[k.."Hero"],heroes[id].name)
        text(h[k.."Name"],u.summoner)
    end
    color(h.Row3,h.selected)
end

function Board.pick(s,p)
    local h=s.board
    local y=math.max(s.canvasFloor or 720,math.ceil(944/s.aspect))
    set(h.Board,"UiCanvas","referenceHeight",y)
    local x=p and p.x*y*s.aspect*.5+436 or -1
    local v=p and -p.y*y*.5+124 or -1
    local over
    if x>=0 and x<875 and v>=0 and v<268 and x%175<170 and v%134<127 then
        over=math.floor(x/175)+math.floor(v/134)*5+1
    end
    for i=1,10 do color(h["Pick"..i],over==i and h.selected or h.ink) end
    local hero=over and heroes[ids[over]]
    text(h.Choice,hero and (hero.Q[1].."    /    "..hero.W[1].."    /    "..hero.E[1].."    /    "..hero.R[1])
        or "Select a portrait to start   /   Enter for Sir Binlid")
    local confirm=rm.input.wasKeyPressed("Enter")
    if (over and p.down and not h.down) or confirm then
        Board.enter(s,ids[confirm and 1 or over])
        s.pressed=true
    end
    h.down=p and p.down or false
end

local function box(n,x,y,w,height)
    move(n,x,y)
    rect(n,"width",w)
    rect(n,"height",height)
end
local function panel(n,alpha) set(n,"UiPanel","opacity",alpha) end
local function font(n,size) set(n,"UiText","size",size) end
local function plate(s,h)
    h.paper={obj=s.hud.Roster.object}
    for _,k in ipairs({"RosterName","Column56","Column202","Column235","Column344","Row0","Row1","Row2","Row3"}) do
        s.hud[k].object.active=false
    end
    box(h.paper,-464,-325,928,530)
    box(h.Tab,-464,-285,928,530)
    panel(h.Tab,0)
    show(h.Slate,false)
    show(h.Track,false)
    box(h.Banner,419,19,90,38)
    font(h.Banner,24)
    for j=0,1 do
        local x=16+454*j
        show(h["Edge"..j],false)
        box(h["Side"..j],j==0 and 57 or 551,24,320,35)
        font(h["Side"..j],20)
        box(h["CHAMPION"..j],x+5,65,145,22)
        box(h["K / D / A"..j],x+174,65,81,22)
        box(h["CS"..j],x+255,65,39,22)
        box(h["BUILD"..j],x+296,65,144,22)
        text(h["BUILD"..j],"I T E M S")
    end
    for i=1,10 do
        local k="Row"..i
        local row=h[k]
        box(row,16+454*((i-1)//5),90+(i-1)%5*66,442,63)
        panel(row,0)
        show(h[k.."Edge"],false)
        box(h[k.."Face"],8,9,45,45)
        box(h[k.."Hero"],62,7,111,26)
        font(h[k.."Hero"],16)
        box(h[k.."Name"],78,31,94,23)
        box(h[k.."Stats"],174,7,81,48)
        box(h[k.."Farm"],255,7,39,48)
        for n=0,5 do
            show(h[k.."Slot"..n],false)
            box(h[k.."Item"..n],299+n*24,21,20,20)
        end
    end
    for i=0,2 do box(h["Timer"..i],66+i*300,431,238,46) end
    box(h.Hint,424,-30,80,30)
    text(h.Hint,"DRAKES")
    font(h.Hint,14)
    h.drakeA={obj=s.hud.Column56.object}
    h.drakeB={obj=s.hud.Column202.object}
    for i,n in ipairs({h.drakeA,h.drakeB}) do
        show(n,true)
        box(n,i==1 and 393 or 509,10,26,32)
        font(n,22)
        set(n,"UiText","color",i==1 and h.blue or h.red)
    end
    h.dim=Vec3(.2,.23,.28)
    h.full=Vec3(1,1,1)
end
local function scores(s,h)
    local a,b=s.kills,0
    for _,u in ipairs(s.bots) do
        if u.team==2 then b=b+u.kills else a=a+u.kills end
    end
    s.teamKills[1],s.teamKills[2]=a,b
    if not h.drakeA then plate(s,h) end
    show(h.Tab,s.hud.score)
    show(h.paper,s.hud.score)
    if not s.hud.score then return end
    h.tabStart=h.tabStart or s.time
    local offset=14*math.max(0,1-(s.time-h.tabStart)/.16)^3
    move(h.Tab,-464,-285-offset)
    move(h.paper,-464,-325-offset)
    text(h.Banner,timer(math.floor(s.time)))
    local blue,red=0,0
    for _,t in ipairs(s.structures) do
        if t.role=="Tower" and t.hp<=0 then
            if t.team==1 then red=red+1 else blue=blue+1 end
        end
    end
    text(h.Side0,"BOROUGH     "..blue.." towers            "..a.." kills")
    text(h.Side1,b.." kills            "..red.." towers     RIVALS")
    for i,u in ipairs(s.teams) do
        local k="Row"..i
        local slots=u.items or s.shop.slots
        text(h[k.."Stats"],u.kills.." / "..u.deaths.." / "..u.assists)
        text(h[k.."Farm"],u.cs)
        local tag=u.summoner
        if #tag>14 then tag=tag:sub(1,12).."..." end
        text(h[k.."Hero"],heroes[u.heroId or s.champion].name.."  "..u.level)
        text(h[k.."Name"],u.hp>0 and tag or ("Revive in "..math.ceil(u.respawn).."s"))
        set(h[k.."Face"],"UiImage","tint",u.hp>0 and h.full or h.dim)
        for j=1,6 do
            local icon=h[k.."Item"..(j-1)]
            show(icon,slots[j]~=nil)
            if slots[j] then picture(icon,Shop.items[slots[j]].icon) end
        end
    end
    for i=7,9 do
        local u=s.jungle.units[i]
        if u then text(h["Timer"..(i-7)],u.name.."    "..(u.hp>0 and "LIVE" or u.spawnAt and timer(u.spawnAt-s.time) or "GONE")) end
    end
    text(h.drakeA,s.drakes or 0)
    text(h.drakeB,s.enemyDrakes or 0)
end

local titles={"You have slain an enemy!","Double Kill!","Triple Kill!","Quadra Kill!","Pentakill!"}
local icons={Tower="319f4102aba0593da5f0ce152953e55e",Inhibitor="d1cdef3ea6f15761b07f152e8130b61d",
    Core="116229886bf35d6fafc0ea31056cd59c",dragon="4e8a3a9e985358259672a1ece2e10788",
    baron="2210fe05f3315172bf3e09e6f25de0fa",herald="9f137651cc34519b9d3ca3230bd46fcc",
    Wave="440bde98b0e350d29e84e14b568a66d4"}
local letterLayers={4,5,6,10}
local function clamp(x) return math.max(0,math.min(1,x)) end

-- Reuse the draft rail for announcements once the match begins.
local function prepare(h)
    h.goldType=Vec3(1,.75,.4)
    h.pearl=Vec3(1,.97,.83)
    h.crimson=Vec3(1,.19,.1)
    h.mist=Vec3(.24,.74,1)
    h.shadow=Vec3(.002,.004,.008)
    h.enamel=Vec3(.02,.54,.74)
    show(h.Heading,false)
    show(h.Choice,false)
    panel(h.Picker,0)
    for i=1,10 do
        local k="Pick"..i
        panel(h[k],0)
        show(h[k.."Face"],i<=3)
        show(h[k.."Title"],i==10 or (i>=4 and i<=7))
        show(h[k.."Role"],false)
    end
    if h.serifLoaded then
        for _,i in ipairs(letterLayers) do
            set(h["Pick"..i.."Title"],"UiText","font","2330c2fe50375c8e9fff36fcc98b5941")
        end
    end
    picture(h.Pick3Face,"5aade80d8e0356ccbb23b2d3a3b36614")
    font(h.Pick7Title,16)
    set(h.Pick7Title,"UiText","color",h.mist)
    box(h.Pick7Title,0,0,294,25)
end

local function pictureFor(h,key)
    if refs.portraits[key] then return refs.portraits[key] end
    if h.fullArt and icons[key] then return icons[key] end
    if key=="Tower" then return icons.Tower end
    return "775e74c681e25e0aa0faed8693897f68"
end

local function portrait(h,i,id,x,y,r,opacity,tint)
    local k="Pick"..i
    box(h[k],x-r,y-r,2*r,2*r)
    local face=h[k.."Face"]
    box(face,0,0,2*r,2*r)
    picture(face,pictureFor(h,id))
    set(face,"UiImage","tint",refs.portraits[id] and h.full or tint)
    set(face,"UiImage","opacity",opacity)
end

local function fanfare(s,h)
    if not h.goldType then prepare(h) end
    -- A running match from before the preload only has the draft typeface.
    if not h.serifLoaded and not h.draftFallback then
        for _,i in ipairs(letterLayers) do
            set(h["Pick"..i.."Title"],"UiText","font","c5f0b10b2db45b09b2f45624c4441d09")
        end
        h.draftFallback=true
    end
    local event=Match.announcement(s)
    local banner=event~=nil
    local stop=s.interrupted and s.time-s.interrupted<.48
    local channel=s.recall~=nil or stop
    if s.hud.score or s.shop.open or not (banner or channel) then
        show(h.Picker,false)
        return false
    end
    show(h.Picker,true)
    box(h.Picker,-s.hud.w/2,-s.hud.h/2,s.hud.w,s.hud.h)
    for i=1,10 do
        local on=banner
        if i>=7 and i<=9 then on=channel end
        show(h["Pick"..i],on)
    end
    if banner then
        local t=s.time-event.at
        local fade=clamp((event.untilTime-s.time)/.36)
        local alpha=clamp(t/.11)*fade
        local enter=1-(1-clamp(t/.28))^4
        local n=event.count or 1
        local scale=1+.04*(n-1)+.036*math.sin(math.pi*clamp(t/.32))
        local x,y=s.hud.w*.5,86-12*(1-enter)-9*(1-fade)^2
        local d=182*scale
        local blue=event.team==1
        portrait(h,1,event.killer,x-d,y,23*scale,alpha,blue and h.mist or h.crimson)
        portrait(h,2,event.victim,x+d,y,23*scale,alpha,blue and h.crimson or h.mist)
        box(h.Pick3,x-240*scale,y-44*scale,480*scale,100*scale)
        box(h.Pick3Face,0,0,480*scale,100*scale)
        set(h.Pick3Face,"UiImage","opacity",alpha)
        local msg=event.title or (event.fallen and "You have been slain!" or event.personal and titles[n]
            or blue and "An enemy has been slain!" or "An ally has been slain!")
        local size=math.floor((#msg>25 and 27 or #msg>23 and 30 or n>1 and 34 or 31)*scale+.5)
        if not h.serifLoaded then size=math.min(size,math.floor(500*scale/#msg)) end
        -- Narrow dark keyline keeps the gold readable over snow, water and the base.
        for _,i in ipairs(letterLayers) do
            local k="Pick"..i
            local node=h[k.."Title"]
            box(h[k],x-172,y-23,344,48)
            box(node,i==4 and -1 or i==5 and 1 or 0,i==6 and -1 or 0,344,48)
            font(node,size)
            text(node,msg)
            set(node,"UiText","color",i~=10 and h.shadow or t<.22 and h.pearl or h.goldType)
            set(node,"UiText","opacity",clamp((t-.035)/.1)*fade)
        end
        local streak=clamp((t-.06)/.48)
        local width=1+63*math.sin(streak*math.pi)
        box(h.Ink,x+(streak-.5)*216*scale-width/2,y+27*scale,width,2)
        color(h.Ink,h.mist)
        panel(h.Ink,.95*math.sin(streak*math.pi)*fade)
    end
    show(h.Ink,banner)
    if channel then
        local left=s.recall and math.max(0,s.recall-s.time) or 0
        local x,y=s.hud.w*.5-147,s.hud.h-188
        box(h.Pick7,x,y,294,37)
        color(h.Pick7,h.shadow)
        panel(h.Pick7,.88)
        text(h.Pick7Title,s.recall and string.format("RECALL     %.1f",left) or "INTERRUPTED")
        box(h.Pick8,x+5,y+26,284,6)
        color(h.Pick8,h.lock)
        panel(h.Pick8,.72)
        local width=s.recall and 284*clamp(left/8) or 284
        box(h.Pick9,x+5,y+26,math.max(1,width),6)
        color(h.Pick9,s.recall and h.enamel or h.crimson)
        panel(h.Pick9,1)
    end
    return banner
end

local function animate(s,h,u,dt)
    local k="Bot"..u.botIndex
    local root=h[k]
    local y=s:height(u.x)
    local x,v=s:project(u.x,y+1.5,u.z)
    local alive=u.hp>0
    if u.motion then
        if alive then
            u.motion.wasHidden=u.hidden
            if u.motion.dead then
                u.motion.dead=nil
                u.motion.recover=s.time
            end
        elseif not u.motion.dead then
            u.motion.dead=s.time
        end
    end
    show(h[k.."Footing"],false)
    local falling=u.motion and not u.motion.wasHidden and not alive and s.time-u.motion.dead<2
    local on=(alive or falling or false) and not u.hidden and x~=nil and x>-.12 and x<1.12 and v>-.22 and v<1.22
    show(root,on)
    if not on then return end
    local rot=Quat.fromEuler
    u.stride=(u.stride or 0)+(u.moving and dt*9 or 0)
    local step=u.moving and math.sin(u.stride) or 0
    local casting=u.cast
    local t=casting and casting.phase or u.attack or 0
    local drive=t<.45 and (t/.45)^3 or ((1-t)/.55)^2
    local coil=math.sin(math.pi*math.min(t/.45,1))
    local turn=(u.yaw-(u.heading or u.yaw)+math.pi)%(2*math.pi)-math.pi
    u.heading=u.yaw-turn*math.exp(-16*dt)
    local wind=casting and math.sin(t*math.pi) or 0
    local leap=casting and casting.key=="R" and .75*wind or 0
    local dash=casting and casting.key=="E" and wind or 0
    local brace=casting and casting.key=="W" and wind or 0
    if u.motion then
        root.t.position=Vec3(u.x,y+.04+(u.airLift or 0),u.z)
        root.t.rotation=rot(0,180+math.deg(u.heading),0)
        return Motion.update(s,u,dt)
    end
    root.t.position=Vec3(u.x,y+.06*step^2+leap+(u.airLift or 0),u.z)
    root.t.rotation=rot(0,180+math.deg(u.heading),0)
    h[k.."Torso"].t.rotation=rot(14*drive-60*u.flash+dash*29,18*drive-22*coil+leap*45,step*4)
    h[k.."ArmR"].t.rotation=rot(step*26+56*coil-32*drive+wind*40,0,-10*coil-18*wind)
    h[k.."ArmL"].t.rotation=rot(-step*26+brace*75+leap*50,0,brace*22)
    h[k.."Cape"].t.rotation=rot(6+step*4+dash*48+leap*17,0,0)
    local grip=rot(83*drive,0,0)
    local weapon=h[k.."Weapon"].t
    weapon.rotation=grip
    weapon.position=s.rig.hand-grip*s.rig.hand
    h[k.."LegL"].t.rotation=rot(step*31,0,0)
    h[k.."LegR"].t.rotation=rot(-step*31,0,0)
    h[k.."Head"].t.rotation=rot(0,0,0)
    if casting and s.castPose then s:castPose(u,h,k) end
end
local function plateY(s,h,i,left,top,width)
    local low,high=22,s.hud.h-17
    top=math.floor(math.max(low,math.min(high,top))+.5)
    local up,down=top,top
    for pass=1,i do
        local oldUp,oldDown=up,down
        for n=0,i-1 do
            local other=n==0 and s.hud.Unit0 or h["Plate"..n]
            if other.active and other.x<left+width+44 and left<other.x+(other.width or 100)+40 then
                if math.abs(other.y-up)<40 then up=other.y-40 end
                if math.abs(other.y-down)<40 then down=other.y+40 end
            end
        end
        if up==oldUp and down==oldDown then break end
    end
    if up>=low and (down>high or top-up<=down-top) then return up end
    return math.min(high,down)
end

local function bar(s,h,u,i)
    local k="Plate"..i
    local dot=h[k.."Dot"]
    if u.hidden then
        show(h[k],false)
        local remembered=u.bot and u.hp>0 and u.spottedAt and s.time-u.spottedAt<4
        show(dot,remembered or false)
        if remembered then
            move(dot,89+(u.lastX+u.lastZ)*172/212,89+(u.lastZ-u.lastX)*172/212)
            color(dot,h.lock)
        end
        return
    end
    local tint=u.neutral and h.gold or u.team==1 and h.blue or h.red
    show(dot,not u.bot and u.hp>0)
    if u.hp>0 then
        move(dot,89+(u.x+u.z)*172/212,89+(u.z-u.x)*172/212)
        color(dot,tint)
    end
    local x,y=s:project(u.x,s:height(u.x)+(u.height or 3.4)+(u.airLift or 0),u.z)
    local on=u.hp>0 and x~=nil and x>=0 and x<=1 and y>0 and y<=1
    show(h[k],on)
    if on then
        local width=u.epic and 164 or 96
        local left=math.max(20,math.min(s.hud.w-width-24,x*s.hud.w-width*.5-2))
        move(h[k],left,plateY(s,h,i,left,y*s.hud.h-21,width))
        rect(h[k],"width",width+4)
        local life=h[k].life
        if life then
            local shown,peak,flash=LifeBar.step(life,u.hp,u.maxHp,width,s.time)
            rect(h[k.."HP"],"width",math.max(1,shown))
            rect(life.trail,"width",math.max(1,peak))
            show(life.glow,flash>0)
            if flash>0 then
                rect(life.glow,"width",math.max(1,shown))
                set(life.glow,"UiPanel","opacity",flash)
            end
            for n,tick in ipairs(life.ticks) do
                local x,major=LifeBar.tick(n,u.maxHp,width)
                show(tick,x~=nil)
                if x then
                    rect(tick,"x",2+x)
                    rect(tick,"height",major and 7 or 4)
                end
            end
        else
            rect(h[k.."HP"],"width",math.max(1,width*u.hp/u.maxHp))
        end
        color(h[k.."HP"],tint)
        if u.bot then
            local mana=Spells.manaFraction(s,u)
            show(h[k.."Mana"],mana>0)
            rect(h[k.."Mana"],"width",math.max(1,width*mana))
            text(h[k.."Level"],u.level)
        else
            rect(h[k.."Name"],"x",width/2-90)
        end
        text(h[k.."Name"],(u.controlLabel or u.name or heroes[u.heroId].name)..(u.epic and "  "..math.ceil(u.hp) or ""))
    end
end
local layers={"Aura","Left","Right","Seal","Type","Flash","Dust","Dust","Flash"}
local function endLayer(h,index,x,y,w,height,opacity)
    local k="Pick"..index
    local visible=opacity>.001 and w>=1 and height>=1
    show(h[k],visible)
    if not visible then return end
    box(h[k],x-w/2,y-height/2,w,height)
    box(h[k.."Face"],0,0,w,height)
    set(h[k.."Face"],"UiImage","opacity",clamp(opacity))
end

local function ease(t)
    return 1-(1-clamp(t))^3
end

function Board.finish(s,dt)
    local h=s.board
    local t=(h.endTime or 0)+dt
    local won=s.result=="VICTORY"
    if not h.endTime then
        if not h.goldType then prepare(h) end
        s.shop.open=false
        Shop.update(s)
        show(h.Overlay,false)
        for key in pairs(require("HudRefs")) do
            if key~="Roster" and key~="Canvas" and key~="Column56" and key~="Column202" then
                s.hud[key].object.active=false
            end
        end
        s.hud.score=false
        scores(s,h)
        show(h.Picker,true)
        show(h.Ink,true)
        color(h.Ink,h.ink)
        show(h.Event,false)
        show(h.Result,false)
        show(h.Pick10,false)
        for i,layer in ipairs(layers) do
            local k="Pick"..i
            show(h[k.."Title"],false)
            show(h[k.."Face"],true)
            panel(h[k],0)
            picture(h[k.."Face"],refs.ending[(won and "FinalWin" or "FinalLoss")..layer])
            set(h[k.."Face"],"UiImage","tint",h.full)
        end
    end
    h.endTime=t
    local x,y=s.hud.w/2,s.hud.h/2
    box(h.Picker,-x,-y,2*x,2*y)
    box(h.Ink,0,0,2*x,2*y)
    panel(h.Ink,.23*ease(t/.8)+.48*ease((t-1.14)/.62))
    local scale=math.min(x/655,y/347)
    local pulse=math.sin(t*2.3)
    local burst=ease((t-1.04)/.62)
    local open=ease((t-1.34)/.65)
    local land=clamp((t-1.7)/.32)
    local settle=math.sin(clamp((t-2.02)/.3)*math.pi)
    local direction=won and 1 or -1
    y=y+scale*direction*(56*(1-open)-4*settle+2*pulse)
    local aura=scale*(burst+.035*pulse)
    endLayer(h,1,x,y,1490*aura,810*aura,burst*(.85+.12*pulse))
    for i=2,3 do
        local side=i==2 and -1 or 1
        local w=(124+212*open)*scale
        endLayer(h,i,x+side*(258+133*open)*scale,y+direction*(74-81*open-8*settle)*scale,w,340*scale,open)
    end
    local seal=ease((t-1.2)/.62)
    local size=scale*(1+.32*(1-seal)-.022*settle)
    endLayer(h,4,x,y,800*size,360*size,seal)
    local typeSize=scale*(1+.52*(1-land)^2-.038*settle)
    endLayer(h,5,x,y,680*typeSize,146*typeSize,land*1.7)
    endLayer(h,6,x,y,2160*scale,1520*scale,4*burst*(1-burst))
    for i=7,8 do
        local age=(t-1.89-(i-7)*1.6)/3.2
        local cycle=math.max(0,age)%1
        local drift=scale*(.77+.5*ease(cycle))
        endLayer(h,i,x,y+direction*(.35-cycle)*158*scale,1080*drift,520*drift,math.sin(math.pi*cycle)^2)
    end
    local flare=clamp((t-1.91)/.85)
    endLayer(h,9,x,y+69*scale,(600+750*flare)*scale,244*scale,math.sin(math.pi*flare)^2)
    if s.embedded and not h.reported and t>=2.02 then
        h.reported=rm.host.send("arenaResult",won,s.champion,math.floor(s.time),
            s.kills,s.deaths,s.assists,s.cs,s.teamKills[1],s.teamKills[2],s.drakes or 0,s.enemyDrakes or 0)
    end
end

function Board.update(s,dt)
    local h=s.board
    for _,n in ipairs({h.Board,h.Overlay}) do set(n,"UiCanvas","referenceHeight",s.hud.h) end
    if not s.hud.score then h.tabStart=nil end
    scores(s,h)
    for i,u in ipairs(s.bots) do
        animate(s,h,u,dt)
        bar(s,h,u,i)
    end
    for i,u in ipairs(s.jungle.units) do bar(s,h,u,9+i) end
    for i,t in ipairs(s.structures) do
        local n=h["Def"..i]
        local x,y=s:project(t.x,s:height(t.x)+(t.role=="Inhibitor" and 3 or 6),t.z)
        local on=t.hp>0 and x~=nil and x>=0 and x<=1 and y>0 and y<=1
        show(n,on)
        if on then
            move(n,x*s.hud.w-43,y*s.hud.h-12)
            local life=h["Life"..i]
            rect(life,"width",math.max(1,82*t.hp/t.maxHp))
            color(life,t.locked and h.lock or t.team==1 and h.blue or h.red)
        end
    end
    local celebrating=fanfare(s,h)
    text(h.Event,celebrating and "" or (s.wardNoticeUntil or 0)>s.time and s.wardNotice or s.newsEnd and s.newsEnd>s.time and s.news or "")
    text(h.Result,"")
    Shop.update(s)
end
return Board
