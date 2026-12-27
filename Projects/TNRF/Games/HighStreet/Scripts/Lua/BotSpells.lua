-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/BotSpells.lua
--  Description: Choose council combos, wind up spells and resolve hits through the match.
-- =====================================================================================================================

local kits=require("Champions")
local Combat=require("Combat")
local Impact=require("Impact")
local Spells={maxMana=420}
local min,max,sqrt=math.min,math.max,math.sqrt
local costs=Combat.costs
local duration={Q=.46,W=.32,E=.32,R=.84}
local function distance(a,b)
    return sqrt((a.x-b.x)^2+(a.z-b.z)^2)
end

local function manaAt(s,u,b)
    return min(u.maxMana or Spells.maxMana,b.mana+8*max(0,s.time-(b.last or s.time)))
end

function Spells.manaFraction(s,u)
    return u.book and manaAt(s,u,u.book)/(u.maxMana or Spells.maxMana) or 1
end

local function book(s,u)
    if not u.book then
        u.book={Q=0,W=0,E=0,R=0,next=0,mana=u.maxMana or Spells.maxMana,last=s.time,shield=0,expires=0,charges=0}
    end
    local b=u.book
    b.mana=manaAt(s,u,b)
    b.last=s.time
    if b.expires<=s.time then b.shield=0 end
    return b
end
local function fx(s,u,v,kind)
    if s.impacts then Impact.hit(s,v.x,v.z,u.team,kind) end
end
local function shield(s,u,b,n)
    b.shield,b.expires=max(b.shield,n),s.time+3
    fx(s,u,u,"hit")
end
local function heal(u,n)
    u.hp=min(u.maxHp,u.hp+n)
end

function Spells.absorb(s,u,amount)
    local b=u.book
    if b and b.expires>s.time and b.shield>0 then
        local saved=min(amount,b.shield)
        amount,b.shield=amount-saved,b.shield-saved
        fx(s,u,u,"hit")
    end
    if amount>=u.hp then
        -- Cooldowns are absolute timestamps and must survive a short death.
        u.cast,u.stacks,u.bowStacks,u.lanternUntil=nil,0,0,0
        if b then b.charges,b.shield,b.expires=0,0,0 end
    end
    return amount
end
function Spells.basic(s,u,v)
    local b=book(s,u)
    b.charges=(b.charges+1)%3
    return u.damage+(b.charges==0 and Combat.passive(s,u,v,b) or 0)
end

-- Reuse one victim list per caster. Never splash an idle camp from a lane.
local function nearby(s,u,centre,r,skip,primary)
    local list=u.victims or {}
    u.victims=list
    local n,nearest,range=0,nil,math.huge
    for i=1,3 do
        local group=i==1 and s.teams or i==2 and s.drill.units or s.jungle.units
        for _,v in ipairs(group) do
            if v~=skip and v.hp>0 and (v.neutral and v==primary or not v.neutral and v.team~=u.team) then
                local d=distance(centre,v)
                if d<=r then
                    n=n+1
                    list[n]=v
                    if d<range then nearest,range=v,d end
                end
            end
        end
    end
    for i=#list,n+1,-1 do list[i]=nil end
    return list,nearest
end

local function burn(s,u,v,n)
    if not s.scalds then s.scalds={} end
    v.scaldEnd=s.time+n*.5
    for _,effect in ipairs(s.scalds) do
        if effect.v==v then
            effect.u,effect.remaining,effect.next=u,n,s.time+.5
            return
        end
    end
    s.scalds[#s.scalds+1]={v=v,u=u,remaining=n,next=s.time+.5}
end

function Spells.tick(s)
    local list=s.scalds
    if not list then return end
    for i=#list,1,-1 do
        local e=list[i]
        while e.remaining>0 and e.next<=s.time and e.v.hp>0 do
            e.remaining,e.next=e.remaining-1,e.next+.5
            s:botMagic(e.u,e.v,25)
        end
        if e.remaining==0 or e.v.hp<=0 then
            list[i]=list[#list]
            list[#list]=nil
        end
    end
end
local function strike(s,u,v,b,id,q,clear)
    local amount=q[3]
    local d=distance(u,v)
    if d>11 then return end
    if id=="badger" then amount=amount+min(q[4],math.floor((v.maxHp-v.hp)*.1))
    elseif id=="warden" and b.charges==2 or id=="dart" and d>=7 then amount=amount+q[4] end
    s:botMagic(u,v,amount)
    if id=="forklift" or id=="pylon" then
        local list,arc=nearby(s,u,v,id=="pylon" and 5 or 3,v,v)
        if id=="forklift" then
            for _,other in ipairs(list) do s:botMagic(u,other,q[4]) end
        elseif arc then
            if s.impacts then Impact.shot(s,v.x,v.z,arc.x,arc.z,u.team,"Ranged",.15,arc,nil,u.heroId) end
            s:botMagic(u,arc,q[4])
        end
    elseif id=="binlid" and v.hp>0 and not v.neutral and d>2.4 and clear(u.x,u.z,v.x,v.z) then
        v.x,v.z=u.x+(v.x-u.x)*2.4/d,u.z+(v.z-u.z)*2.4/d
        if v==s then s.next=#s.route+1 end
    elseif id=="hedge" and v.neutral then heal(u,q[4])
    elseif id=="seer" and v.hp<=0 then b.mana=min(u.maxMana or Spells.maxMana,b.mana+q[4])
    elseif id=="lollipop" then shield(s,u,b,q[4])
    elseif id=="kettle" and v.hp>0 then burn(s,u,v,3) end
end

local function ultimate(s,u,v,b,id,r)
    local list,nearest=nearby(s,u,u,7.5,nil,v)
    fx(s,u,u,"ultimate")
    for _,other in ipairs(list) do
        local amount=r[3]
        if id=="seer" then amount=amount+r[4]*b.charges
        elseif id=="dart" and #list==1 or id=="warden" and other==nearest
            or id=="hedge" and other.hp<other.maxHp*.5
            or id=="kettle" and (other.scaldEnd or 0)>s.time then amount=amount+r[4] end
        s:botMagic(u,other,amount)
    end
    if id=="pylon" then b.Q=0
    elseif id=="forklift" then shield(s,u,b,r[4])
    elseif id=="badger" then heal(u,min(#list,4)*r[4])
    elseif id=="seer" then b.charges=0
    elseif id=="lollipop" then heal(u,r[4]) b.mana=min(u.maxMana or Spells.maxMana,b.mana+50) end
end

local function guard(s,u,b,id,w)
    shield(s,u,b,w[3])
    if id=="lollipop" or id=="badger" then heal(u,w[4])
    elseif id=="dart" or id=="hedge" then b.charges=2
    elseif id=="pylon" then b.Q=b.Q-w[4]
    elseif id=="seer" then heal(u,b.charges*w[4]) b.charges=0
    elseif id=="warden" then u.cd=0
    elseif id=="kettle" then b.mana=min(u.maxMana or Spells.maxMana,b.mana+w[4]) end
end

local function dash(s,u,c,b,id,e)
    local f=c.phase*(2-c.phase)
    u.x,u.z=c.x+c.dx*f,c.z+c.dz*f
    if c.phase<1 then return end
    fx(s,u,u,"slash")
    local list=nearby(s,u,u,e[4]+3,nil,c.v)
    local n=0
    for _,v in ipairs(list) do
        local t=min(1,max(0,((v.x-c.x)*c.dx+(v.z-c.z)*c.dz)/max(.01,c.dx^2+c.dz^2)))
        if (v.x-c.x-t*c.dx)^2+(v.z-c.z-t*c.dz)^2<2.8^2 then
            n=n+1
            s:botMagic(u,v,e[3]*(id=="hedge" and v.neutral and 2 or 1))
            if id=="kettle" and v.hp>0 then burn(s,u,v,2) end
        end
    end
    if id=="badger" and n>0 then b.charges=2
    elseif id=="forklift" and n>0 then shield(s,u,b,min(n,3)*35)
    elseif id=="pylon" then b.mana=min(u.maxMana or Spells.maxMana,b.mana+10*min(n,3))
    elseif id=="warden" then u.cd=0
    elseif id=="dart" then b.Q=b.Q-1
    elseif id=="seer" then b.W=b.W-2
    elseif id=="lollipop" and b.shield>0 then b.expires=b.expires+2 end
end

local function choose(s,u,v,b,d)
    local id=u.heroId
    local champion=v==s or v.bot
    local priority=champion or v.epic
    local danger=u.hp<u.maxHp*.58
    local time=s.time
    local level=u.level or 6
    if level>=2 and b.W<=time and b.mana>=60 and b.shield<=0 and (danger or priority and u.hp<u.maxHp*.82) then return "W" end
    if level>=6 and priority and d<7.4 and b.R<=time and b.mana>=100 and
        (danger or v.hp<v.maxHp*.48 or id=="pylon" and b.Q>time or id=="kettle" and (v.scaldEnd or 0)>time
         or id=="seer" and b.charges==2 or id=="dart" and v.hp<380) then return "R" end
    if b.Q<=time and d<=10 and b.mana>=45 and (not v.slot or b.mana>=210 and v.hp>u.damage) then return "Q" end
    if level>=3 and b.E<=time and b.mana>=40 and not v.slot then
        if u.range<5 and d>u.range or v.neutral and id=="hedge" or
            u.range>=5 and (d<3.3 and champion or d>u.range and v.hp<u.damage*2) then return "E" end
    end
end

function Spells.step(s,u,dt,clear)
    local id=u.heroId
    local kit=kits[id]
    if not kit or not s.botMagic then return false end
    local b=book(s,u)
    local c=u.cast
    if s.botTechnique then return s:botTechnique(u,b,dt,clear) end
    if c then
        local key=c.key
        local old=c.phase
        c.phase=min(1,c.phase+dt/duration[key])
        if key=="E" then dash(s,u,c,b,id,kit.E)
        elseif old<.6 and c.phase>=.6 then
            if key=="Q" and c.v.hp>0 then strike(s,u,c.v,b,id,kit.Q,clear)
            elseif key=="R" then ultimate(s,u,c.v,b,id,kit.R) end
        end
        if c.phase>=1 then u.cast=nil end
        return true
    end
    local v=u.target
    if not v or v.structure or v.hp<=0 or b.next>s.time then return false end
    local d=distance(u,v)
    if d>11 or d<.01 then return false end
    local key=choose(s,u,v,b,d)
    if not key then return false end
    local dx,dz=v.x-u.x,v.z-u.z
    if key=="E" then
        local travel=min(d-1.5,kit.E[4])
        if d<3.3 and u.range>=5 then travel=-min(kit.E[4],u.range-d) end
        dx,dz=dx*travel/d,dz*travel/d
        if not clear(u.x,u.z,u.x+dx,u.z+dz) then b.next=s.time+.2 return false end
    elseif key=="Q" and not clear(u.x,u.z,v.x,v.z) then return false end
    u.yaw=math.atan(-dx,-dz)
    b[key],b.mana,b.next=s.time+Combat.botCooldown(u,key),b.mana-costs[key],s.time+duration[key]+.3
    u.cast={key=key,phase=0,v=v,x=u.x,z=u.z,dx=dx,dz=dz}
    if key=="W" then guard(s,u,b,id,kit.W)
    elseif key=="Q" and s.impacts then Impact.shot(s,u.x,u.z,v.x,v.z,u.team,"Siege",duration.Q*.6,v,nil,u.heroId)
    else fx(s,u,u,key=="R" and "siege" or "hit") end
    return true
end

return Spells
