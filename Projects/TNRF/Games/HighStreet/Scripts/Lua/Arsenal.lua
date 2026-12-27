-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Arsenal.lua
--  Description: Resolve aimed champion attacks, delayed ground effects and trap triggers.
-- =====================================================================================================================

local Sound=require("Sound")
local Arsenal={}
local min,max,sqrt,abs=math.min,math.max,math.sqrt,math.abs
-- Range is cast distance for aimed spells or effect radius for self-centred casts.
Arsenal.info={
    binlid={
        Q={"Litter Pick","Hook the first enemy for 145 and pull them up to 7m.",10},
        R={"Collection Day","Slam a 7.5m circle for 260 and launch enemies for 0.65s.",7.5}},
    forklift={
        Q={"Double Pallet","Shove a wide line for 115 and stun for 0.6s.",8},
        R={"Stock Take","Gain 155 shield. After 0.5s deal 190 and stun nearby enemies for 1s.",6}},
    hedge={
        Q={"Fly Tipping","Lob rubbish for 120 and slow by 40%. Heal 50 if it hits a monster.",10},
        R={"Off the Books","Trap for 3s. Root for 1.3s and deal 185, plus 100 below half health.",9}},
    badger={
        Q={"Sett Upon","Bite a cone for 100 plus 10% of missing HP, up to 85 extra.",5},
        R={"Night Shift","Erupt after 0.55s for 215 and knock up. Heal 30 per hit, up to 120.",8}},
    kettle={
        Q={"Scald","Boil the ground. Three ticks of 55 damage and a 35% slow.",10},
        R={"Boil Over","Detonate for 200 after 0.45s. Burning targets take 100 more.",9}},
    pylon={
        Q={"Off Peak","Fire for 125. Arc to the closest other enemy within 5m for 100.",11},
        R={"Grid Failure","Charge a beam for 0.6s. Deal 245, root for 0.75s and refresh Q.",14}},
    warden={
        Q={"Final Notice","Plant a 3s trap. Deal 130 and root for 1s. Armed third hit adds 60.",10},
        R={"Clamped","Clamp a circle for 195 and stun for 0.9s. Closest takes 75 more.",10}},
    dart={
        Q={"Treble Twenty","Hit the first enemy for 120, or 180 beyond 7m.",12},
        R={"One Eighty","Throw three piercing darts in a narrow fan. Each deals 105.",12}},
    lollipop={
        Q={"Stop Right There","Stop the first enemy for 0.85s and deal 105. Gain 60 shield.",10},
        R={"Road Closed","Hit for 160. Stun 0.6s and slow 45%. Restore 120 HP and 50 mana.",10}},
    seer={
        Q={"Lucky Dip","Fan out cards for 110 once per target. Gain 30 mana on a kill.",10},
        R={"Jackpot","Spend all charges. After 0.65s deal 205 plus 40 per charge and stun for 0.8s.",10}}
}

local function fx(s,c,style,x,z,tx,tz,r,d)
    if s.spellFX then s:spellFX(c.u,style,x,z,tx,tz,r,d,c) end
end
local function circle(s,c,style,r,d)
    fx(s,c,style,c.x,c.z,c.x,c.z,r,d)
end
local function guard(s,u,n)
    if u==s then s.shield,s.shieldTime=max(s.shield,n),3
    elseif u.book then u.book.shield,u.book.expires=max(u.book.shield,n),s.time+3 end
end
local function gain(s,u,hp,mana)
    if u.hp<=0 then return end
    u.hp=min(u.maxHp,u.hp+hp)
    if u==s then u.mana=min(u.maxMana,u.mana+mana)
    elseif u.book then u.book.mana=min(u.maxMana or 420,u.book.mana+mana) end
end
local function hit(s,c,v,damage,kind,seconds,strength)
    if v.hp<=0 then return end
    s:spellHit(c.u,v,damage,"crit",c.key)
    if kind and v.hp>0 then s:spellCC(c.u,v,kind,seconds,strength or 0) end
end

-- Collect living rivals once at impact, never at aim time. Reuse the scratch
-- list across releases, including the three separate pulses of boiling water.
local function candidates(s,c)
    local list=s.arsenalTargets or {}
    s.arsenalTargets=list
    local n=0
    for i=1,3 do
        local group=i==1 and s.teams or i==2 and s.drill.units or s.jungle.units
        for _,v in ipairs(group) do
            if v.hp>0 and (v.neutral or v.team~=c.u.team) and abs(v.x-c.x)<20 and abs(v.z-c.z)<20 then
                n=n+1
                list[n]=v
            end
        end
    end
    for i=#list,n+1,-1 do list[i]=nil end
    return list
end

local function area(s,c)
    local id,q=c.id,c.key=="Q"
    local list=candidates(s,c)
    local n,closest,best=0,nil,math.huge
    for _,v in ipairs(list) do
        local dx,dz=v.x-c.x,v.z-c.z
        local d=dx*dx+dz*dz
        local inside=d<=c.r*c.r
        if c.width then
            local along=dx*c.dx+dz*c.dz
            inside=along>=0 and along<=c.r and abs(dx*c.dz-dz*c.dx)<=c.width+(c.cone and along*.65 or 0)
        end
        if inside then
            n=n+1
            list[n]=v
            if d<best then closest,best=v,d end
        end
    end
    if c.trap and n==0 then return false end
    if c.key=="R" and not c.u.hidden then
        Sound.near(s,c,id=="badger" and "Rupture" or "Landing",c.u==s and .5 or .28,.09,true)
    end
    if c.width then
        fx(s,c,c.cone and "slash" or "beam",c.x,c.z,c.x+c.dx*c.r,c.z+c.dz*c.r,c.width,.18)
    else circle(s,c,"burst",c.r,.22) end
    local heal=false
    for i=1,n do
        local v=list[i]
        if q then
            if id=="badger" then hit(s,c,v,100+min(85,math.floor((v.maxHp-v.hp)*.1)))
            elseif id=="forklift" then hit(s,c,v,115,"stun",.6)
            elseif id=="hedge" then
                if v.neutral then heal=true end
                hit(s,c,v,120,"slow",1.5,.6)
            elseif id=="kettle" then
                v.scaldEnd=s.time+1.5
                hit(s,c,v,55,"slow",.7,.65)
            elseif id=="warden" then hit(s,c,v,c.charges==2 and 190 or 130,"root",1)
            elseif id=="seer" then
                hit(s,c,v,110)
                if v.hp<=0 then gain(s,c.u,0,30) end
            end
        elseif id=="binlid" then hit(s,c,v,260,"knockup",.65)
        elseif id=="forklift" then hit(s,c,v,190,"stun",1)
        elseif id=="hedge" then hit(s,c,v,v.hp<v.maxHp*.5 and 285 or 185,"root",1.3)
        elseif id=="badger" then hit(s,c,v,215,"knockup",.85)
        elseif id=="kettle" then
            local hot=(v.scaldEnd or 0)>s.time or (v.burn or 0)>0
            hit(s,c,v,hot and 300 or 200)
        elseif id=="pylon" then hit(s,c,v,245,"root",.75)
        elseif id=="warden" then hit(s,c,v,v==closest and 270 or 195,"stun",.9)
        elseif id=="dart" then hit(s,c,v,105)
        elseif id=="lollipop" then
            hit(s,c,v,160,"stun",.6)
            if v.hp>0 then s:spellCC(c.u,v,"slow",1.75,.55) end
        elseif id=="seer" then hit(s,c,v,205+40*c.charges,"stun",.8) end
    end
    if heal then gain(s,c.u,50,0) end
    if id=="badger" and not q then gain(s,c.u,min(n,4)*30,0) end
    return true
end

-- Sweep the projectile's travel since the last tick so even a slow frame
-- cannot skip the nearer of two collinear units.
local function flight(s,c,old)
    local travelled=c.r*min(1,c.age/c.delay)
    local best,first=math.huge,nil
    local list=candidates(s,c)
    for _,v in ipairs(list) do
        local dx,dz=v.x-c.x,v.z-c.z
        local along=dx*c.dx+dz*c.dz
        local radius=v.slot and .79 or v.epic and 1.8 or 1.08
        if along<=c.r and along>=old*c.r/c.delay-radius and along<=travelled+radius and
            abs(dx*c.dz-dz*c.dx)<=radius and along<best then
            best,first=along,v
        end
    end
    if not first then return c.age>=c.delay end
    local v=first
    fx(s,c,"burst",v.x,v.z,v.x,v.z,1.35,.19)
    if c.id=="binlid" then
        fx(s,c,"beam",c.u.x,c.u.z,v.x,v.z,.38,.2)
        hit(s,c,v,145,"pull",.24,min(7,max(0,best-2)))
    elseif c.id=="lollipop" then
        hit(s,c,v,105,"root",.85)
        if c.u.hp>0 then guard(s,c.u,60) end
    elseif c.id=="dart" then hit(s,c,v,best>=7 and 180 or 120)
    else
        hit(s,c,v,125)
        local arc
        best=25
        for _,other in ipairs(list) do
            local d=(other.x-v.x)^2+(other.z-v.z)^2
            if other~=v and d<=best then arc,best=other,d end
        end
        if arc then
            fx(s,c,"beam",v.x,v.z,arc.x,arc.z,.4,.15)
            hit(s,c,arc,100)
        end
    end
    return true
end

local function line(s,c,width,delay,style)
    c.width,c.delay=width,delay
    -- Stop a shot at the first wall, including terrain behind a valid target.
    if s.botVisible then
        local low,high=0,c.r
        if not s:botVisible(c,c.x+c.dx*high,c.z+c.dz*high) then
            for _=1,6 do
                local mid=(low+high)*.5
                if s:botVisible(c,c.x+c.dx*mid,c.z+c.dz*mid) then low=mid else high=mid end
            end
            c.r=low
        end
    end
    if c.flight then c.delay=max(.04,c.r/32) end
    fx(s,c,style,c.x,c.z,c.x+c.dx*c.r,c.z+c.dz*c.r,width,c.delay)
end

local function queue(s,c)
    local list=s.arsenal or {}
    s.arsenal=list
    list[#list+1]=c
end

function Arsenal.cast(s,u,key,x,z)
    local id=u==s and s.champion or u.heroId
    local kit=Arsenal.info[id]
    if not kit or not kit[key] or u.hp<=0 then return false end
    local q=key=="Q"
    local r=kit[key][3]
    local dx,dz=(x or u.x)-u.x,(z or u.z)-u.z
    local d=sqrt(dx*dx+dz*dz)
    if d<.01 then dx,dz=u.team==1 and 1 or -1,0 else dx,dz=dx/d,dz/d end
    local charges=u==s and s.stacks or u.book and u.book.charges or 0
    local c={u=u,id=id,key=key,age=0,x=u.x,z=u.z,dx=dx,dz=dz,r=r,charges=charges}
    if q and (id=="binlid" or id=="pylon" or id=="dart" or id=="lollipop") then
        c.flight=true
        line(s,c,.65,.3,"bolt")
    elseif q and (id=="badger" or id=="seer") then
        c.cone=true
        line(s,c,.8,.16,"slash")
    elseif q and id=="forklift" then line(s,c,1.85,.23,"beam")
    elseif not q and id=="dart" then
        for i=-1,1 do
            local a=i*.14
            local dart={u=u,id=id,key=key,age=0,x=u.x,z=u.z,r=r,
                dx=dx*math.cos(a)-dz*math.sin(a),dz=dz*math.cos(a)+dx*math.sin(a)}
            line(s,dart,.92,.25,"bolt")
            queue(s,dart)
        end
        return true
    elseif not q and id=="pylon" then
        if u==s then s.abilities.Q.cd=0 else u.book.Q=0 end
        line(s,c,1.5,.6,"beam")
    elseif not q and id=="lollipop" then
        gain(s,u,120,50)
        line(s,c,2.2,.35,"beam")
    else
        if id=="binlid" or id=="forklift" then
            c.delay=id=="binlid" and .25 or .5
            if id=="forklift" then guard(s,u,155) end
        else
            c.x,c.z=u.x+dx*min(r,d),u.z+dz*min(r,d)
            c.r,c.delay=3.5,.4
            if id=="hedge" and not q or id=="warden" and q then
                c.trap,c.r,c.delay=true,2.45,.35
            elseif id=="kettle" and q then c.pulses,c.r,c.delay=3,3,.25
            elseif id=="kettle" then c.r,c.delay=4.5,.45
            elseif id=="badger" then c.r,c.delay=4.25,.55
            elseif id=="seer" then
                c.r,c.delay=4.75,.65
                if u==s then s.stacks=0 else u.book.charges=0 end
            end
        end
        circle(s,c,c.trap and "trap" or "zone",c.r,c.trap and 3 or c.pulses and 1.25 or c.delay)
    end
    queue(s,c)
    return true
end

function Arsenal.update(s,dt)
    local list=s.arsenal
    if not list then return end
    for i=#list,1,-1 do
        local c=list[i]
        local old=c.age
        c.age=old+dt
        local done=false
        if c.flight then done=flight(s,c,old)
        elseif c.trap and c.age>3 then done=true
        elseif c.age>=c.delay then
            done=area(s,c)
            if c.pulses and c.pulses>1 then
                c.pulses,c.delay=c.pulses-1,c.delay+.5
                done=false
            elseif not done then c.delay=c.age+.08 end
        end
        if done then
            c.done=true
            list[i]=list[#list]
            list[#list]=nil
        end
    end
end

return Arsenal
