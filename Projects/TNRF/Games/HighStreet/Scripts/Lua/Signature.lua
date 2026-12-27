-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Signature.lua
--  Description: Reward each champion's characteristic spell sequence for both teams.
-- =====================================================================================================================

local Signature={}
local min,max,sqrt=math.min,math.max,math.sqrt
local hints={
    binlid="Scrap adds up to 36 shield to W.",
    forklift="Run 10m to power the next Q or E.",
    hedge="Trapping a hero earns 8 gold.",
    badger="Bite a hero after E to heal 32.",
    kettle="At full boil R refunds 45 mana.",
    pylon="Q then E or R grants 42 shield.",
    warden="Two different hits root the culprit.",
    dart="180 cuts E by 3s and Q by 1s.",
    lollipop="After Q or R, W clears team slows.",
    seer="Q draws a card. Spend it on E or R."
}
local scrap={"SCRAP 1","SCRAP 2","SCRAP 3"}
local heat={"WARM","STEAMING","BOILING"}
local score={"60","120","180!"}
local cards={"HEART","DIAMOND","SPADE"}

-- Store only live counters on each pilot. Death, a changed draft or a fresh
-- match cannot transfer a prepared combo to the next character.
local function state(s,u)
    local id=u==s and s.champion or u.heroId
    local p=u.signature
    if not p or p.id~=id then
        p={id=id,x=u.x,z=u.z,meter=0,untilAt=0,nextAt=0,draw=0}
        u.signature=p
    end
    return p
end
local function effect(s,u,v,style,r,d)
    if s.spellFX then s:spellFX(u,style,u.x,u.z,v.x,v.z,r,d) end
end
local function mana(s,u,n)
    if u==s then s.mana=min(s.maxMana,s.mana+n)
    elseif u.book then u.book.mana=min(u.maxMana or 420,u.book.mana+n) end
end
local function reduce(s,u,key,n)
    if u==s then
        local spell=s.abilities[key]
        spell.cd=max(0,spell.cd-n)
    elseif u.book then u.book[key]=max(s.time,u.book[key]-n) end
end
local function clear(p)
    p.meter,p.mark,p.last,p.label,p.untilAt=0,nil,nil,nil,0
end
local function active(p,now,label,period)
    p.label,p.untilAt=label,now+period
end

function Signature.update(s,dt)
    for _,u in ipairs(s.teams) do
        if u.hp<=0 then
            u.signature,u.signatureLabel=nil,nil
        else
            local p=state(s,u)
            if p.untilAt>0 and p.untilAt<=s.time then clear(p) end
            if p.id=="forklift" then
                local d=sqrt((u.x-p.x)^2+(u.z-p.z)^2)
                p.x,p.z=u.x,u.z
                -- Ignore teleport, blink and recall, but allow short corners.
                if d>0 and d<=12*dt and (u.stunned or 0)<=s.time then
                    p.meter=min(10,p.meter+d)
                    if p.meter==10 and not p.label then
                        effect(s,u,u,"shield",1.5,.34)
                        p.label="MOMENTUM"
                    end
                    p.untilAt=s.time+2
                end
            end
            u.signatureLabel=p.label
        end
    end
    s.signatureHint=hints[s.champion]
end

-- Cast hooks run after shields, spell costs and cooldowns are committed.
function Signature.cast(s,u,key)
    local p=state(s,u)
    if p.untilAt<=s.time then return end
    if p.id=="binlid" and key=="W" then
        local n=p.meter*12
        if u==s then u.shield=u.shield+n
        elseif u.book then u.book.shield=u.book.shield+n end
        effect(s,u,u,"burst",2.6,.28)
    elseif p.id=="kettle" and p.meter==3 and key=="R" then
        mana(s,u,45)
        effect(s,u,u,"burst",3.1,.37)
    elseif p.id=="lollipop" and key=="W" then
        for _,v in ipairs(s.teams) do
            if v.hp>0 and v.team==u.team and (v.hindered or 0)>s.time
                and (u.x-v.x)^2+(u.z-v.z)^2<=36 then
                v.hindered,v.slowFactor=nil,nil
                effect(s,u,v,"bolt",.51,.2)
            end
        end
    else return end
    clear(p)
end

-- The caller owns damage, attribution and deaths. A bonus changes that one
-- impact, never recursively emitting another attack or duplicating a payout.
function Signature.hit(s,u,v,n,key)
    if u.hp<=0 or v.hp<=0 or v.structure or (not v.neutral and v.team==u.team) then return n end
    local p=state(s,u)
    local id,now=p.id,s.time
    if p.untilAt>0 and p.untilAt<=now then clear(p) end
    local hero=v==s or v.bot
    if id=="binlid" and (hero or v.neutral or v.slot and n>=v.hp) and now>=p.nextAt then
        p.meter,p.nextAt=min(3,p.meter+1),now+.3
        active(p,now,scrap[p.meter],15)
        effect(s,u,v,"bolt",.36,.18)
    elseif id=="forklift" and p.meter==10 and (key=="Q" or key=="E") then
        clear(p)
        effect(s,u,v,"slash",2.1,.23)
        return n+24
    elseif id=="hedge" and hero and (key=="W" or key=="R") and now>=p.nextAt then
        u.gold=u.gold+8
        p.nextAt=now+10
        active(p,now,"+8 GOLD",1.25)
        effect(s,u,v,"burst",1.87,.24)
    elseif id=="badger" and hero then
        if key=="E" then
            p.mark=v
            active(p,now,"AMBUSH",3)
        elseif key=="Q" and p.mark==v then
            clear(p)
            u.hp=min(u.maxHp,u.hp+32)
            effect(s,u,v,"slash",2.5,.3)
        end
    elseif id=="kettle" and key~="R" and now>=p.nextAt then
        p.meter,p.nextAt=min(3,p.meter+1),now+.35
        active(p,now,heat[p.meter],5)
        if p.meter==3 then effect(s,u,u,"shield",1.4,.36) end
    elseif id=="pylon" and hero then
        if key=="Q" then
            p.mark=v
            active(p,now,"CHARGED",3)
        elseif p.mark==v and (key=="E" or key=="R") then
            clear(p)
            if u==s then
                s.shield,s.shieldTime=max(s.shield,42),max(s.shieldTime,2)
            elseif u.book then
                local b=u.book
                b.shield,b.expires=max(b.expires>now and b.shield or 0,42),max(b.expires,now+2)
            end
            effect(s,u,v,"beam",.57,.18)
            effect(s,u,u,"shield",2,.29)
        end
    elseif id=="warden" and hero and now>=p.nextAt then
        local spell=key or "E"
        if p.mark==v and spell~=p.last then
            clear(p)
            p.nextAt=now+5
            s:spellCC(u,v,"root",1.25)
            effect(s,u,v,"burst",2.25,.32)
        else
            p.mark,p.last=v,spell
            active(p,now,"TICKET",4)
        end
    elseif id=="dart" and hero and now>=p.nextAt and (key=="R" or key=="Q" and n>=180) then
        p.meter=p.meter+1
        active(p,now,score[p.meter],8)
        if p.meter==3 then
            p.untilAt,p.nextAt=now+1.35,now+4
            reduce(s,u,"Q",1)
            reduce(s,u,"E",3)
            effect(s,u,v,"burst",3.4,.37)
        end
    elseif id=="lollipop" and hero and (key=="Q" or key=="R") then
        active(p,now,"CROSS NOW",4)
    elseif id=="seer" then
        if key=="Q" and now>=p.nextAt then
            p.draw,p.nextAt=p.draw%3+1,now+.35
            active(p,now,cards[p.draw],9)
        elseif p.label and (key=="R" or key=="E") then
            clear(p)
            if p.draw==1 then
                u.hp=min(u.maxHp,u.hp+36)
                effect(s,u,u,"shield",1.5,.24)
            elseif p.draw==2 then
                mana(s,u,35)
                effect(s,u,u,"burst",1.4,.23)
            else
                effect(s,u,v,"slash",2.5,.22)
                return n+24
            end
        end
    end
    return n
end
return Signature
