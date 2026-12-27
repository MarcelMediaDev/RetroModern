-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Supplies.lua
--  Description: Dispatch inventory keys, deploy carried wards and recover health and mana over match time.
-- =====================================================================================================================

local Sound=require("Sound")
local Impact=require("Impact")
local Combat=require("Combat")
local Gear=require("Gear")
local Shop=require("Shop")
local Wards=require("Wards")
local Supplies={}
local keys={"Num1","Num2","Num3","Num5","Num6","Num7"}

local function notice(s,message)
    s.wardNotice,s.wardNoticeUntil=message,s.time+1.65
end

local function activate(s,index,x,z)
    local m=s.shop
    local id=m and m.slots[index]
    if not id then return false end
    if not s.itemReady then s.itemReady={} end
    local ready=s.itemReady
    if (ready[id] or 0)>s.time then
        notice(s,"Item ready in "..math.ceil(ready[id]-s.time).."s")
        return false
    end
    if id>=33 and id<=36 then
        return Gear.use(s,id,x,z,Combat.itemHit)
    end
    if id==24 or id==25 then
        local red=id==24
        if (red and s.hp>=s.maxHp) or (not red and s.mana>=s.maxMana) then
            notice(s,red and "Health full" or "Mana full")
            return false
        end
        s.potion,s.potionLast,s.potionEnd=id,s.time,s.time+12
        Impact.burst(s,id==24 and "Ivy" or "Ice",s.x,s.z,1.8,6)
        ready[24],ready[25]=s.time+15,s.time+15
        notice(s,red and "Restoring health  /  12s" or "Restoring mana  /  12s")
    elseif id==26 or id==27 then
        if not Wards.use(s,id==27 and "control" or "stealth",x,z) then return false end
        ready[26],ready[27]=s.time+1,s.time+1
    else
        notice(s,"Passive item")
        return false
    end
    if id==24 or id==25 then Sound.play(s,"Ready",.18,.18) end
    Shop.consume(s,index)
    return true
end

function Supplies.input(s,press,x,z)
    if s.hp<=0 or (s.stunned or 0)>s.time or (s.shop and s.shop.open) then return false end
    -- Only dispatch one key per frame. Consuming a stack can shift later slots.
    local used
    if press("Num4") then used=Wards.use(s,"4",x,z)
    elseif press("Num8") then used=Wards.use(s,"8")
    else
        for i,key in ipairs(keys) do
            if press(key) then
                used=activate(s,i,x,z)
                break
            end
        end
    end
    if used then s.recall=nil end
    return used or false
end

function Supplies.update(s)
    if not s.potion then return end
    if s.hp<=0 then s.potion=nil return end
    local elapsed=math.min(s.time,s.potionEnd)-s.potionLast
    if s.potion==24 then
        s.hp=math.min(s.maxHp,s.hp+elapsed*10)
    else
        s.mana=math.min(s.maxMana,s.mana+elapsed*7.5)
    end
    s.potionLast=s.time
    if s.time>=s.potionEnd then s.potion=nil end
end

return Supplies
