-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Hud.lua
--  Description: Match controls, projected health plates, minimap, cooldowns and training scorecard.
-- =====================================================================================================================

local Hud={}
local kitLift=10
local tactical=require("TacticalRefs")
local botSpells=require("BotSpells")
local ids=require("HudRefs")
local roster=require("Champions")
local kits=require("ShopRefs").kits
local Combat=require("Combat")
local Gear=require("Gear")
local LifeBar=require("LifeBar")
local spells={"Q","W","E","R","D","F"}
local names={"Sir Binlid","Fly Tipper","Council Spy","Traffic Warden"}
local floor,min,max=math.floor,math.min,math.max
local function round(n) return floor(n+.5) end
local function clamp(n,a,b) return min(max(n,a),b) end
local function prop(node,component,key,value)
    if node[key]~=value then
        node.object:setProperty(component,key,value)
        node[key]=value
    end
end
local function text(n,msg) prop(n,"UiText","text",tostring(msg)) end
local function rect(n,k,v) prop(n,"UiRect",k,round(v)) end
local function move(n,x,y)
    rect(n,"x",x)
    rect(n,"y",y)
end
local function visible(n,on)
    if n.active~=on then n.object.active=on n.active=on end
end
local function button(i)
    if i<=4 then return 190+(i-1)*46,17,40 end
    return 378+(i-5)*38,22,31
end
local function upgrade(s,i)
    local need=Combat.unlock(s,spells[i])
    return s.points>0 and need~=nil and s.level>=need
end

function Hud.start(s)
    local h={down=false,lastSecond=-1}
    s.hud=h
    for key,id in pairs(ids) do
        h[key]={object=assert(rm.scene.findByGuid(id),"Missing HUD object "..key)}
    end
    for key,id in pairs(tactical) do
        if type(id)=="string" and key:sub(1,3)~="Pre" then
            h[key]={object=assert(rm.scene.findByGuid(id),"Missing tactical object "..key)}
        end
    end
    h.trail={}
    for i=1,96 do h.trail[i]=h["Trail"..i] end
    if h.Unit0Trail then
        local life={trail=h.Unit0Trail,glow=h.Unit0Flash,ticks={}}
        while h["Unit0Tick"..(#life.ticks+1)] do life.ticks[#life.ticks+1]=h["Unit0Tick"..(#life.ticks+1)] end
        h.Unit0.life=life
    end
    h.colours={hit=Vec3(1,.78,.3),crit=Vec3(1,.35,.05),heal=Vec3(.4,1,.24),hurt=Vec3(1,.16,.08)}
    h.teal,h.red=Vec3(.025,.69,.91),Vec3(.94,.078,.053)
    h.ink,h.ready,h.target=Vec3(.002,.005,.013),Vec3(1,.63,.09),Vec3(1,.98,.81)
    h.bars,h.fronts,h.chips,h.floats={},{},{},{}
    h.nextStrike,h.nextReward=1,1
    for i=1,42 do
        local k="Crew"..i
        h.bars[i]={base=h[k],inset=h[k.."Inset"],hp=h[k.."Health"],chip=h[k.."Chipped"],shine=h[k.."Shine"]}
    end
    for i=1,18 do h.fronts[i]=h["Front"..i] end
    for i=1,126 do h.chips[i]={} end
    for i=1,12 do
        h.floats[i]={node=h["Strike"..i]}
        h.floats[i+12]={node=h["Bounty"..i],xp=h["Training"..i]}
    end
    text(h.Rate,string.format("%.2f",1/s.attackPeriod))
    text(h.Reach,s.attackRange)
    for i=0,#s.enemies do text(h["Row"..i.."Name"],names[i+1]) end
end

-- Canvas pixels, matching UiCanvas.FitScreen. Reserve space for the map
-- beside the kit even in narrower editor panes.
function Hud.input(s,p)
    local h=s.hud
    local height=max(s.canvasFloor or 720,math.ceil(944/s.aspect))
    local width=height*s.aspect
    prop(h.Canvas,"UiCanvas","referenceHeight",height)
    h.w,h.h,h.tip,h.cursor=width,height,nil,false
    h.score=rm.input.isKeyDown("Tab")
    local left=p and p.down or false
    local clicked=left and not h.down
    h.down=left
    if s.shop and s.shop.open then return false end
    if not p then return false end
    local x,y=(p.x+1)*width*.5,(1-p.y)*height*.5
    h.x,h.y=x,y
    if h.score and math.abs(x-width*.5)<238 and y>height*.5-140 and y<height*.5+94 then return true end
    if x>=width-188 and y>=height-188 then
        local u=clamp(x-width+96,-86,86)*106/86
        local v=clamp(y-height+96,-86,86)*106/86
        if rm.input.wasKeyPressed("G") then h.pingX,h.pingZ,h.pingTime=(u-v)/2,(u+v)/2,s.time end
        if left then s.cx,s.cz,s.locked=(u-v)/2,(u+v)/2,false end
        if rm.input.wasMousePressed("Right") and s.hp>0 then s:order((u-v)/2,(u+v)/2) end
        return true
    end
    if x>=width-339 and y<=37 then return true end
    local u,v=x-width*.5+275,y-height+110+kitLift
    if u>=0 and u<=550 and v>=-10 and v<110 then
        for i,key in ipairs(spells) do
            local bx,by,w=button(i)
            if u>=bx-2 and u<=bx+w+2 then
                if v<by-2 and upgrade(s,i) then
                    h.tip=key
                    if clicked then s:levelUp(key) end
                    return true
                elseif v>=by-2 and v<by+w+3 then
                    h.tip=key
                    if clicked then s:cast(key) end
                    return true
                end
            end
        end
        if u>=147 and u<185 and v>18 and v<64 then h.tip="Passive"
        elseif u<60 and v>20 then h.tip="Stats"
        elseif u>=60 and u<145 and v>10 then
            h.tip="Camera"
            if clicked then s.cx,s.cz=s.x,s.z end
        elseif u>=457 and v>23 then h.tip="Bag" end
        if v>=0 then return true end
    end
    if rm.input.wasKeyPressed("G") then
        h.pingX,h.pingZ=s:pointAt(p)
        h.pingTime=s.time
    end
    h.cursor=true
    return false
end

local function tooltip(s)
    local h=s.hud
    local key=h.tip
    visible(h.Tip,key~=nil)
    if not key then return end
    local a=s.abilities[key]
    if a then
        text(h.Title,a.name.."    ["..key.."]")
        local desc=a.desc
        if #desc>40 then
            local split=desc:sub(1,40):match("^.*() ")
            if split then desc=desc:sub(1,split-1).."\n"..desc:sub(split+1) end
        end
        text(h.Detail,desc)
        local need=Combat.unlock(s,key)
        if a.rank==0 then
            text(h.Cost,s.level<need and "Unlocks at level "..need or s.points>0 and "Learn with Ctrl + "..key or "Requires a skill point")
        else
            text(h.Cost,string.format("Rank %d    %d%% damage    %d mana    %.1f s cooldown",
                a.rank,round(100*Combat.rankScale(s,key)),a.cost,a.duration))
        end
    elseif key=="Passive" then
        local passive=roster[s.champion or "binlid"].passive
        text(h.Title,(passive and passive[1] or "Scrap Metal").."    "..(s.signatureLabel or "[Passive]"))
        text(h.Detail,passive and passive[2] or "Every third basic attack deals 50 extra damage.")
        text(h.Cost,s.signatureHint or "Charges    "..s.stacks.." / 3")
    elseif key=="Stats" then
        text(h.Title,"Combat stats")
        text(h.Detail,string.format("Attack damage   %d      Attacks per sec   %.2f\nArmour   %d      Magic resist   %d      Reach   %.1f m",
            s.attackDamage,1/s.attackPeriod,round(Combat.resist(s,false)),round(Combat.resist(s,true)),s.attackRange))
        text(h.Cost,"A    Attack move          S    Stop")
    elseif key=="Bag" then
        text(h.Title,"Inventory")
        text(h.Detail,"P    Open the Guild Exchange")
        text(h.Cost,"Shop at the fountain or while dead")
    else
        text(h.Title,(s.championName or "Sir Binlid").."     Level "..s.level)
        text(h.Detail,"Click to centre the camera. Hold Space to follow, Y locks.\n[   ]   adjust pan speed.")
        text(h.Cost,(s.level==18 and "Max level" or s.xp.." / "..Combat.xpNeeded(s).." XP").."       Camera "..(s.locked and "locked" or "free"))
    end
end

local function progress(h,key,amount,limit,now)
    local width=298*clamp(amount/limit,0,1)
    local trail=h[key.."Trail"]
    if not trail.peak or width>=trail.peak or amount<=0 then
        trail.peak,trail.hold=width,now
    elseif width<(trail.prior or width) then
        trail.hold=now+.14
    elseif now>trail.hold then
        trail.peak=max(width,trail.peak-(now-max(trail.hold,trail.last))*238)
    end
    trail.prior,trail.last=width,now
    rect(trail,"width",trail.peak)
    rect(h[key],"width",width)
    text(h[key.."Label"],math.ceil(amount).." / "..limit)
end
local function kit(s)
    local h=s.hud
    prop(h.Kit,"UiImage","texture",kits[s.champion or "binlid"])
    progress(h,"Hp",s.hp,s.maxHp,s.time)
    progress(h,"Mana",s.mana,s.maxMana,s.time)
    local casting=s.pose=="cast" and s.action~=nil and s.hp>0 and s.levelPulse<=0
    visible(h.CastRail,casting)
    if casting then
        local edge=round(220*clamp(s.phase,0,1))
        rect(h.CastFill,"width",edge)
        rect(h.CastGlint,"x",1+edge)
        text(h.CastName,s.abilities[s.spell].name or s.spell)
    end
    local guard=298*s.shield/s.maxHp
    rect(h.Shield,"width",guard)
    rect(h.Shield,"x",150+min(298-guard,298*s.hp/s.maxHp))
    rect(h.Experience,"width",s.level==18 and 68 or 68*s.xp/Combat.xpNeeded(s))
    text(h.Level,s.level)
    text(h.Gold,s.gold)
    if h.paid then
        local t=(s.time-h.paid)/.26
        prop(h.Gold,"UiText","size",16+round(3*math.sin(min(1,t)*math.pi)))
        if t>=1 then h.paid=nil end
    end
    text(h.Damage,s.attackDamage)
    text(h.PlayerName,s.controlLabel or s.signatureLabel or s.championName or "Sir Binlid")
    text(h.Rate,string.format("%.2f",1/s.attackPeriod))
    text(h.Reach,s.attackRange)
    visible(h.Stack1,s.stacks>=1)
    visible(h.Stack2,s.stacks>=2)
    for i,key in ipairs(spells) do
        local a=s.abilities[key]
        local mask=h[key.."Shade"]
        local cd=a.cd>0
        visible(mask,a.rank==0 or cd or a.cost>s.mana or s.hp<=0)
        local _,y,w=button(i)
        rect(mask,"height",cd and w*min(1,a.cd/a.duration) or w)
        local flash,line=h[key.."Flare"],h[key.."Sweep"]
        local ready=not cd and a.rank>0 and a.cost<=s.mana and s.hp>0
        if mask.cooling and ready then flash.at=s.time end
        mask.cooling=cd
        local t=flash.at and (s.time-flash.at)/.34 or 1
        local pulse=ready and t<1
        visible(flash,pulse)
        visible(line,pulse or s.buffered~=nil and s.buffered.key==key)
        if pulse then
            prop(flash,"UiPanel","opacity",.39*(1-t)^2)
            rect(line,"y",y+(w-2)*(1-t)^2)
            prop(line,"UiPanel","opacity",1-t*t)
        elseif line.active then
            rect(line,"y",y+w-2)
            prop(line,"UiPanel","opacity",1)
        end
        text(h[key.."Cooldown"],cd and (a.cd<1 and string.format("%.1f",a.cd) or math.ceil(a.cd)) or "")
        if i<=4 then
            visible(h[key.."Up"],upgrade(s,i))
            for j=1,(i==4 and 3 or 5) do visible(h[key.."Rank"..j],j<=a.rank) end
        end
    end
    if s.respawn>0 then text(h.Notice,"Returning in  "..math.ceil(s.respawn))
    elseif s.levelPulse>0 then text(h.Notice,"LEVEL UP    "..s.level)
    else text(h.Notice,"") end
end

local function mapPoint(x,z)
    return 92+(x+z)*172/212,92+(z-x)*172/212
end
local function pulse(node,x,y,size,alpha)
    rect(node,"width",size)
    rect(node,"height",size)
    move(node,x-size*.5,y-size*.5)
    prop(node,"UiImage","opacity",alpha)
end
local function ping(s)
    local h=s.hud
    local age=h.pingTime and s.time-h.pingTime or 3
    visible(h.MapPing,age<2)
    if age>=2 then visible(h.Ping,false) return end
    local size=26+12*math.exp(-1.4*age)*(1+math.cos(age*13))
    local fade=clamp((2-age)*3,0,1)
    local x,y=mapPoint(h.pingX,h.pingZ)
    pulse(h.MapPing,clamp(x,12,172),clamp(y,12,172),size*.62,fade)
    local u,v=s:project(h.pingX,s:height(h.pingX),h.pingZ)
    visible(h.Ping,u~=nil)
    if u then pulse(h.Ping,u*h.w,v*h.h-size*.5,size,fade) end
end
-- Sample the untravelled polyline in map pixels. Carry spacing through corners.
local function trail(s,h)
    local count=0
    if s.hp>0 and s.route and s.route[s.next] then
        local x,z,total=s.x,s.z,0
        for i=s.next,#s.route do
            local p=s.route[i]
            total=total+math.sqrt((p[1]-x)^2+(p[2]-z)^2)
            x,z=p[1],p[2]
        end
        local step=math.max(2.45,total/#h.trail)
        local offset=0
        x,z=s.x,s.z
        for i=s.next,#s.route do
            local p=s.route[i]
            local dx,dz=p[1]-x,p[2]-z
            local length=math.sqrt(dx*dx+dz*dz)
            while offset<length and count<#h.trail do
                count=count+1
                local a,b=mapPoint(x+dx*offset/length,z+dz*offset/length)
                visible(h.trail[count],true)
                move(h.trail[count],a-1,b-1)
                offset=offset+step
            end
            offset=offset-length
            x,z=p[1],p[2]
        end
        local a,b=mapPoint(x,z)
        move(h.Goal,a-5,b-5)
    end
    visible(h.Goal,count>0)
    for i=count+1,h.trailCount or 0 do visible(h.trail[i],false) end
    h.trailCount=count
end

local function tacticalMap(s,h)
    for i,t in ipairs(s.structures) do
        local icon=h["Site"..i]
        visible(icon,t.hp>0)
        local a,b=mapPoint(t.x,t.z)
        local half=t.role=="Core" and 7 or 5
        move(icon,a-half,b-half)
    end
    for i,u in ipairs(s.bots) do
        local id=(u.team==1 and tactical.blue or tactical.red)[u.heroId]
        local icon=h["Scout"..i]
        local alive=u.hp>0
        local seen=alive and not u.hidden
        visible(icon,seen)
        if seen then
            prop(icon,"UiImage","texture",id)
            local a,b=mapPoint(u.x,u.z)
            move(icon,a-9,b-9)
        end
        if i<=4 then
            local face=h["Ally"..i]
            prop(face,"UiImage","texture",id)
            prop(face,"UiImage","opacity",alive and 1 or .38)
            text(h["Rank"..i],u.level)
            text(h["Dead"..i],alive and "" or math.ceil(u.respawn or 0))
            local life,power=h["Life"..i],h["Power"..i]
            local mana=botSpells.manaFraction(s,u)
            visible(life,alive)
            visible(power,alive and mana>0)
            rect(life,"width",clamp(32*u.hp/u.maxHp,1,32))
            rect(power,"width",clamp(32*mana,1,32))
        end
    end
    local x,y=mapPoint(s.x,s.z)
    prop(h.SelfFace,"UiImage","texture",tactical.blue[s.champion])
    visible(h.SelfFace,s.hp>0)
    move(h.SelfFace,x-11,y-11)
end

local function map(s)
    local h=s.hud
    local u,v=mapPoint(s.x,s.z)
    visible(h.Marker,not s.bots)
    if s.bots then tacticalMap(s,h) else move(h.Marker,u-10,v-10) end
    trail(s,h)
    for i,e in ipairs(s.enemies) do
        local dot=h["Blip"..i]
        visible(dot,e.hp>0)
        local dx,dy=mapPoint(e.x,e.z)
        move(dot,dx-6,dy-6)
    end
    local x,y=mapPoint(s.cx,s.cz)
    local hh=s.zoom*.5
    local hw=hh*s.aspect*.83
    local l,r,t,b=max(x-hw,6),min(x+hw,178),max(y-hh,6),min(y+hh,178)
    move(h.Side0,l,t) move(h.Side1,l,b)
    move(h.Side2,l,t) move(h.Side3,r,t)
    rect(h.Side0,"width",r-l) rect(h.Side1,"width",r-l)
    rect(h.Side2,"height",b-t) rect(h.Side3,"height",b-t)
end

local function units(s)
    local h=s.hud
    text(h.OverLevel,s.level)
    rect(h.OverMana,"width",96*s.mana/s.maxMana)
    for i=0,#s.enemies do
        local unit=i==0 and s or s.enemies[i]
        local u,v=s:project(unit.x,s:height(unit.x)+(i==0 and 3.4 or 2.8),unit.z)
        local k="Unit"..i
        local show=unit.hp>0 and u~=nil and u>=0 and u<=1 and v>0 and v<1
        visible(h[k],show)
        if show then
            local x,y=u*h.w-50,v*h.h-21
            -- Stack nearby opponents above the knight when their plates overlap.
            local hero=h.Unit0
            if i>0 and hero.active and math.abs(hero.x-x)<119 and math.abs(hero.y-y)<40 then
                y=hero.y-41
                if y<20 then y=hero.y+41 end
            end
            move(h[k],x,y)
            local life=h[k].life
            if life then
                local shown,peak,flash=LifeBar.step(life,unit.hp,unit.maxHp,96,s.time)
                rect(h[k.."Hp"],"width",shown)
                rect(life.trail,"width",peak)
                visible(life.glow,flash>0)
                if flash>0 then
                    rect(life.glow,"width",shown)
                    prop(life.glow,"UiPanel","opacity",flash)
                end
                for n,tick in ipairs(life.ticks) do
                    local at,major=LifeBar.tick(n,unit.maxHp,96)
                    visible(tick,at~=nil)
                    if at then
                        rect(tick,"x",2+at)
                        rect(tick,"height",major and 7 or 4)
                    end
                end
            else
                rect(h[k.."Hp"],"width",96*unit.hp/unit.maxHp)
            end
            if i>0 then text(h[k.."Label"],(s.hover==unit or s.focus==unit) and names[i+1] or "") end
        end
    end
    -- Preserve a number's arc until it expires, even when its neighbours
    -- disappear first. Simultaneous minion hits fan away from the player.
    local lanes=0
    for i=1,8 do
        local n,d=h["Hit"..i],s.damage[i]
        local u,v
        if d then u,v=s:project(d.x,s:height(d.x)+3.1,d.z) end
        visible(n,u~=nil)
        if u then
            text(n,(d.kind=="heal" and "+" or "")..round(d.amount))
            prop(n,"UiText","color",h.colours[d.kind])
            prop(n,"UiText","opacity",clamp((1-d.time)*4,0,1))
            -- Keep each number on its side even when earlier hits expire.
            local incoming=d.kind=="hurt" or d.kind=="heal"
            local shift,rise=78+d.time*21,26+d.time*61
            if incoming then
                if not d.arc then
                    d.arc=0
                    while lanes & (1<<d.arc)~=0 do d.arc=d.arc+1 end
                end
                lanes=lanes | (1<<d.arc)
                shift=-(94+(d.arc%3)*(43+9*d.time)+d.time*16)
                rise=26+math.floor(d.arc/3)*32+d.time*72+(d.arc%3)*10
                if u*h.w+shift<24 then shift=-shift end
            end
            prop(n,"UiText","size",d.kind=="hurt" and 21 or 26)
            move(n,clamp(u*h.w-45+shift,0,h.w-90),v*h.h-rise)
        end
    end
    local aim=h.cursor and (s.cursor=="cast" or s.cursor=="attackmove")
    local attack=h.cursor and s.cursor=="attack"
    visible(h.Aim,aim)
    visible(h.Attack,attack)
    if aim then move(h.Aim,h.x+6,h.y+8) end
    if attack then move(h.Attack,h.x+5,h.y+4) end
end

-- Track the slow part of the bar on the unit slot, so a camera pan or
-- an unrelated unit despawning cannot transfer a white chip to another worker.
local function plate(s,u,b,x,y)
    local h=s.hud
    b.unit=u
    local chip=h.chips[u.slot]
    local fraction=u.hp/u.maxHp
    if chip.wave~=u.wave or not chip.hp or fraction>chip.hp then
        chip.wave,chip.edge,chip.untilTime=u.wave,fraction,s.time
    elseif fraction<chip.hp then
        chip.edge=max(chip.hp,chip.edge)
        chip.untilTime=s.time+.085
    end
    chip.hp=fraction
    if s.time>chip.untilTime then
        chip.edge=max(fraction,chip.edge-(s.time-chip.untilTime)*1.6)
        chip.untilTime=s.time
    end
    local width=u.role=="Siege" and 52 or 38
    local left=x-width*.5-2
    local top=y-11
    -- A bar must remain clickable when the knight is standing in the wave.
    -- Recheck earlier neighbours after moving up past another plate.
    local hero=h.Unit0
    repeat
        local before=top
        if hero.active and left<hero.x+105 and left+width+4>hero.x-5 and
            top<hero.y+23 and top>hero.y-30 then top=hero.y-31 end
        for i=1,h.barCount-1 do
            local other=h.bars[i].base
            if math.abs(top-other.y)<10 and left<other.x+other.width and left+width+4>other.x then
                top=other.y-11
            end
        end
    until before==top
    local selected=s.hover==u or s.focus==u
    local damage=s.attackDamage+(s.stacks==2 and 50 or 0)
    if s.bowStacks==3 and Gear.has(s,32) then damage=damage+42 end
    local ready=u.team==2 and u.hp<=damage
    if ready and (chip.readyWave~=u.wave or not chip.ready) then
        chip.readyWave,chip.flash=u.wave,s.time
    end
    chip.ready=ready
    local flash=ready and chip.flash and s.time-chip.flash<.10
    local pixels=max(1,round(width*fraction))
    move(b.base,left,top)
    visible(b.base,true)
    rect(b.base,"width",width+4)
    rect(b.inset,"width",width+2)
    rect(b.chip,"width",max(pixels,width*chip.edge))
    rect(b.hp,"width",pixels)
    -- Reuse the highlight as a damage notch. Bar slots can change sides on a pan.
    local notch=u.team==2 and not ready
    rect(b.shine,"x",notch and 1+min(pixels,round(width*damage/u.maxHp)) or 2)
    rect(b.shine,"width",notch and 1 or pixels)
    rect(b.shine,"height",notch and 5 or 1)
    prop(b.shine,"UiPanel","opacity",notch and .92 or .38)
    prop(b.base,"UiPanel","color",(flash or selected) and h.target or ready and h.ready or h.ink)
    prop(b.hp,"UiPanel","color",u.team==1 and h.teal or flash and h.target or ready and h.ready or h.red)
end

local function crews(s)
    local h=s.hud
    h.barCount=0
    for _,dot in ipairs(h.fronts) do dot.draw=false end
    for _,u in ipairs(s.drill.units) do
        if u.hp>0 and not u.hidden then
            local dot=h.fronts[(u.slot-1)//7+1]
            if not dot.draw then
                dot.draw=true
                local x,y=mapPoint(u.x,u.z)
                move(dot,x-2,y-2)
                prop(dot,"UiPanel","color",u.team==1 and h.teal or h.red)
            end
            local x,y=s:project(u.x,s:height(u.x)+(u.role=="Siege" and 2.7 or 2.05),u.z)
            if x and x>=0 and x<=1 and y>=0 and y<=1 and h.barCount<#h.bars then
                h.barCount=h.barCount+1
                plate(s,u,h.bars[h.barCount],x*h.w,y*h.h)
            end
        end
    end
    for _,dot in ipairs(h.fronts) do visible(dot,dot.draw) end
    for i=h.barCount+1,#h.bars do visible(h.bars[i].base,false) end
end

-- The pointer refers to the last presented frame. Test the displayed
-- plates in reverse draw order, including their overlap adjustments.
function Hud.plateAt(s)
    local h=s.hud
    for i=h.barCount or 0,1,-1 do
        local b=h.bars[i]
        local x,y=h.x-b.base.x,h.y-b.base.y
        if x>=0 and x<b.base.width and y>=0 and y<9 and b.unit.hp>0 and b.unit.team==2 and not b.unit.hidden then
            return b.unit
        end
    end
end

-- Separate rings keep an area attack from evicting the bounties it earned.
function Hud.damage(s,x,z,amount,kind)
    local h=s.hud
    if not h.strikeTint then
        h.strikeTint={spell=Vec3(.28,.82,1),burn=Vec3(1,.97,.87),crit=Vec3(1,.36,.055),hit=Vec3(1,.82,.48)}
    end
    local f=h.floats[h.nextStrike]
    f.heavy=kind=="crit"
    prop(f.node,"UiText","color",h.strikeTint[kind] or h.strikeTint.hit)
    h.nextStrike=h.nextStrike%12+1
    f.x,f.z,f.start=x,z,s.time
    -- Split closely spaced strikes to either side of the contact point.
    f.side=1
    for i=1,12 do
        local other=h.floats[i]
        if other~=f and other.start and s.time-other.start<.28 and
            (other.x-x)^2+(other.z-z)^2<6.25 and other.side==1 then
            f.side=-1
            break
        end
    end
    text(f.node,round(amount))
end

function Hud.reward(s,x,z,gold,xp)
    if gold<=0 and xp<=0 then return end
    local h=s.hud
    if gold>0 then h.paid=s.time end
    -- A single sweep should pay out once visually, even when it clears a pack.
    for i=13,24 do
        local prev=h.floats[i]
        if prev.start and s.time-prev.start<.10 and (prev.x-x)^2+(prev.z-z)^2<36 then
            if prev.gold==0 and gold>0 then prev.x,prev.z=x,z end
            prev.gold,prev.experience=prev.gold+gold,prev.experience+xp
            text(prev.node,"+"..prev.gold.."g")
            text(prev.xp,"+"..prev.experience.." XP")
            return
        end
    end
    local f=h.floats[12+h.nextReward]
    h.nextReward=h.nextReward%12+1
    f.x,f.z,f.start,f.gold,f.experience=x,z,s.time,gold,xp
    text(f.node,"+"..gold.."g")
    text(f.xp,"+"..xp.." XP")
end

local function receipts(s)
    local h=s.hud
    for _,f in ipairs(h.floats) do
        if f.start then
            local elapsed=s.time-f.start
            local age=elapsed/(f.xp and (f.gold>0 and 1.03 or .76) or .59)
            local u,v=s:project(f.x,s:height(f.x)+2.3,f.z)
            local show=age<1 and u~=nil and u>0 and u<1 and v>0 and v<1
            visible(f.node,show and (not f.xp or f.gold>0))
            if f.xp then visible(f.xp,show and f.experience>0) end
            if age>=1 then f.start=nil end
            if show then
                local alpha=min(1,(1-age)*3.5)
                local pop=math.sin(min(1,elapsed/.17)*math.pi)
                local x,y=u*h.w,v*h.h
                if f.xp then
                    -- Gold arrives first. Let the smaller XP line catch up as it settles.
                    local lift=1-(1-min(1,elapsed/.24))^3
                    x=x-52
                    y=y-74-25*lift-19*age
                    move(f.xp,x,y+(f.gold>0 and 31 or 19))
                    prop(f.xp,"UiText","opacity",alpha*clamp((elapsed-(f.gold>0 and .09 or 0))/.09,0,1))
                else
                    x=x-48+(f.side or 1)*(18+29*age)
                    y=y-32-68*age+62*age*age
                end
                prop(f.node,"UiText","size",(f.xp and 25 or f.heavy and 25 or 20)+round(pop*(f.heavy and 10 or f.xp and 6 or 4)))
                prop(f.node,"UiText","opacity",alpha)
                move(f.node,x,y)
            end
        end
    end
end

local function score(s)
    local h=s.hud
    local sec=floor(s.time)
    if sec~=h.lastSecond then
        h.lastSecond=sec
        text(h.Time,string.format("%02d:%02d",sec//60,sec%60))
    end
    text(h.Farm,s.cs or 0)
    text(h.Kills,s.teamKills and s.teamKills[1] or s.kills)
    text(h.Deaths,s.teamKills and s.teamKills[2] or s.deaths)
    local ratio=s.kills.." / "..s.deaths.." / "..(s.assists or 0)
    text(h.Kda,ratio)
    if s.board then return end
    visible(h.Roster,h.score)
    if h.score then
        text(h.RosterFarm,s.cs or 0)
        for i=0,#s.enemies do
            local unit=i==0 and s or s.enemies[i]
            local k="Row"..i
            text(h[k.."Vitals"],math.ceil(unit.hp).." / "..unit.maxHp)
            text(h[k.."Kda"],i==0 and ratio or unit.hp>0 and "Active" or "Return "..math.ceil(unit.respawn).."s")
        end
    end
end

function Hud.update(s,dt)
    local h=s.hud
    h.kitLift=kitLift
    rect(h.Kit,"y",-110-kitLift)
    rect(h.Tip,"y",-236-kitLift)
    kit(s)
    map(s)
    ping(s)
    units(s)
    crews(s)
    receipts(s)
    score(s)
    tooltip(s)
end
return Hud


