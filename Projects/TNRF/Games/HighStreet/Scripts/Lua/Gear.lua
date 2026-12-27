-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Gear.lua
--  Description: Apply unique equipment effects to movement, combat and the four council relics.
-- =====================================================================================================================

local Impact=require("Impact")
local Gear={}
local min,max,floor=math.min,math.max,math.floor
local speed={[19]=1.05,[20]=1.11,[21]=1.07,[22]=1.07,[23]=1.07}
local cooldown={[29]=5,[30]=75,[31]=4,[33]=75,[34]=65,[35]=50,[36]=60}

function Gear.has(s,id)
    local slots=s.shop and s.shop.slots
    if slots then
        for i=1,#slots do if slots[i]==id then return true end end
    end
    return false
end

-- Cooldowns follow the item, even when selling, undoing or combining moves it.
local function ready(s,id)
    return (not s.itemReady or (s.itemReady[id] or 0)<=s.time) and Gear.has(s,id)
end

local function spend(s,id)
    s.itemReady=s.itemReady or {}
    s.itemReady[id]=s.time+cooldown[id]
end

local function flare(s,u,key,radius,life)
    if not s.impacts or u.hidden then return end
    local y=s:height(u.x)+(key=="BlastWave" and .23 or 1.2)
    Impact.burst(s,key=="Gilt" and "Honey" or key=="RedSparks" and "Fire" or "Ice",u.x,u.z,math.min(3,radius),4)
    if not s.impacts.Beacon then Impact.emit(s.impacts,key,u.x,y,u.z,life,35,radius) end
end

function Gear.walkRate(s,u)
    local slow=(u.hindered or 0)>s.time and u.slowFactor or 1
    local scale=1
    if u==s and s.shop then
        for _,id in ipairs(s.shop.slots) do
            if speed[id] then
                scale=speed[id]
                if id==20 then slow=slow+(1-slow)*.30 end
                break
            end
        end
    end
    if (u.lanternUntil or 0)>s.time then scale=scale*1.18 end
    return scale*slow
end

function Gear.guard(s,amount)
    if s.hp<=s.maxHp*.30+max(0,amount-s.shield) and s.hp>0 and amount>s.shield and ready(s,30) then
        spend(s,30)
        s.shield,s.shieldTime=max(145,s.shield),max(3,s.shieldTime)
        flare(s,s,"TealSparks",2.7,.58)
    end
end

function Gear.spell(s,v)
    if v.bot and s.hp>0 and s.mana<s.maxMana and ready(s,31) then
        s.mana=min(s.maxMana,s.mana+30)
        spend(s,31)
        flare(s,s,"TealSparks",1.3,.36)
    end
end

function Gear.attack(s,v)
    if v.ward or v.structure or not s.shop then return 0 end
    if v.bot and ready(s,29) then
        -- Don't overwrite a stronger slow already on the target.
        if (v.hindered or 0)<=s.time or (v.slowFactor>=.78 and v.hindered<s.time+1.2) then
            v.hindered,v.slowFactor=s.time+1.2,.78
            spend(s,29)
            flare(s,v,"TealSparks",2,.46)
        end
    end
    if Gear.has(s,32) then
        s.bowStacks=((s.bowStacks or 0)+1)%4
        if s.bowStacks==0 then
            flare(s,v,"BlastWave",1.8,.28)
            flare(s,v,"TealSparks",2.3,.24)
            return 42
        end
    else s.bowStacks=0 end
    return 0
end

function Gear.drain(s,v,damage)
    if v.ward or v.structure or damage<=0 or s.hp<=0 or s.hp>=s.maxHp or not Gear.has(s,28) then return end
    s.hp=min(s.maxHp,s.hp+floor(damage*(v.bot and .10 or .04)))
end

local function nearby(s,u,radius)
    return u.hp>0 and (s.x-u.x)^2+(s.z-u.z)^2<=radius*radius
end

local function pulse(s,u,id)
    if id==33 then
        if u.hp>=u.maxHp then return false end
        local restored=min(115,u.maxHp-u.hp)
        u.hp=u.hp+restored
        s.damage[#s.damage+1]={x=u.x,z=u.z,time=0,amount=floor(restored),kind="heal"}
        flare(s,u,"Gilt",2,.58)
    else
        u.lanternUntil=s.time+3
        flare(s,u,"TealSparks",2.3,.57)
    end
    return true
end

local function blast(s,group,hit)
    if not group then return end
    for _,u in ipairs(group) do
        if u.team~=s.team and not u.structure and nearby(s,u,5) then hit(s,u,95,"hit") end
    end
end

-- These relics all radiate from their owner, independent of cursor position.
function Gear.use(s,id,x,z,hit)
    if s.hp<=0 or s.result or (s.stunned or 0)>s.time or not ready(s,id) then return false end
    if id==33 or id==36 then
        local used=pulse(s,s,id)
        if s.bots then
            for _,u in ipairs(s.bots) do
                if u.team==s.team and nearby(s,u,8) and pulse(s,u,id) then used=true end
            end
        end
        if not used then return false end
        flare(s,s,"BlastWave",8,.56)
    elseif id==34 then
        local a=s.abilities
        if a.Q.cd<=0 and a.W.cd<=0 and a.E.cd<=0 then return false end
        a.Q.cd,a.W.cd,a.E.cd=max(0,a.Q.cd-3),max(0,a.W.cd-3),max(0,a.E.cd-3)
        flare(s,s,"Gilt",2.5,.36)
        flare(s,s,"BlastWave",2.8,.28)
    elseif id==35 and hit then
        s.revealedUntil=s.time+1.5
        flare(s,s,"BlastWave",5,.36)
        flare(s,s,"RedSparks",4.7,.38)
        blast(s,s.rivals,hit)
        blast(s,s.drill and s.drill.units,hit)
        blast(s,s.jungle and s.jungle.units,hit)
    else return false end
    spend(s,id)
    s.shop.undo=nil
    s.recall=nil
    return true
end

return Gear
