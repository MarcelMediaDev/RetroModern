-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Mobility.lua
--  Description: Resolve W and E abilities for champions and council bots.
-- =====================================================================================================================

local Sound=require("Sound")
local Mobility={}
local min,max,sqrt=math.min,math.max,math.sqrt

Mobility.dash={binlid=.22,forklift=.22,badger=.22,hedge=.22,kettle=.22,dart=.22,pylon=0}
Mobility.info={
    binlid={W={"Lid Reversal","Shield 190 for 3s. A hit in the first second triggers a 75 damage shockwave.",0},
            E={"Kerb Charge","Rush 7m for 90 damage. Slow enemies crossed by 35% for 1s.",7}},
    forklift={W={"Heavy Goods","Armour yourself for 205 and the weakest nearby ally for 110 for 3s.",0},
              E={"Pallet Jack","Ram 5m. Scoop enemies up for 0.55s and deal 95 damage.",5}},
    hedge={W={"Dodgy Wire","Prime a third strike. Set a 5s tripwire for 70 damage and a 1s root.",8},
           E={"Fence Hop","Vault 8m. Slash on landing for 85, doubled vs monsters.",8}},
    badger={W={"Second Helpings","Restore 120 health over 3s. Roar to slow nearby enemies by 45% for 1.4s.",0},
            E={"Sett Collapse","Burrow 7m. Hit for 85, launch for 0.65s and prime your third hit.",7}},
    kettle={W={"Tea Round","Allies inside regain 105 HP and 45 mana over 3s.",6},
            E={"Steam Jet","Jet 6m. Leave a scalding trail for 2s, dealing up to 120 damage.",6}},
    pylon={W={"Live Wire","Shield 105. Cut Q cooldown by 2s. Blast nearby foes for 90 after 1.2s.",0},
           E={"Short Circuit","Blink 6m. Zap up to three nearby foes for 80 each, restoring 10 mana per hit.",6}},
    warden={W={"Body Cam","Reset attack. Shield 140. Hit within 2s? Stun nearest hero for 0.8s.",0},
            E={"Tow Away","Fire a cable 8m. Pull the first enemy 3m and deal 85 damage.",8}},
    dart={W={"Chalk Up","Prime a third strike and shield 95. Refresh your basic attack.",0},
          E={"Side Bet","Sidestep 6m and shoot the nearest enemy for 75. Reduce Q cooldown by 1s.",6}},
    lollipop={W={"Safe Crossing","Shield all nearby allied heroes for 130 for 3s. Heal yourself for 45.",0},
              E={"Red Light","Mark a stop line up to 7m away. After 0.6s stun for 0.9s and deal 75 damage.",7}},
    seer={W={"Cash Out","Shield 115. Spend charges to heal you and an ally for 40 per charge.",0},
          E={"Unlucky Draw","After 0.7s deal 80 damage, pull victims 2m towards you and cut W cooldown by 2s.",7}}
}

local function shield(s,u,n,source)
    if u==s then
        u.shield,u.shieldTime=max(u.shield or 0,n),3
    else
        local b=u.book
        if not b then return end
        b.shield,b.expires=max(b.expires>s.time and b.shield or 0,n),s.time+3
    end
    s:spellFX(u,"shield",u.x,u.z,u.x,u.z,2,.55,nil,source)
end

local function mana(s,u,n)
    if u==s then u.mana=min(u.maxMana,u.mana+n)
    elseif u.book then u.book.mana=min(u.maxMana or 420,u.book.mana+n) end
end

local function shorten(s,u,key,n)
    if u==s then
        local a=s.abilities[key]
        a.cd=max(0,a.cd-n)
    else u.book[key]=max(0,u.book[key]-n) end
end

local function heal(u,n)
    u.hp=min(u.hp+n,u.maxHp)
end

local function prime(s,u)
    if u==s then s.stacks=2 else u.book.charges=2 end
end

local function inRange(v,x,z,r)
    return v.hp>0 and (v.x-x)^2+(v.z-z)^2<=r*r
end

local function allies(s,u,x,z,r,n,tea)
    local weak
    for _,v in ipairs(s.teams) do
        if v.team==u.team and inRange(v,x,z,r) then
            if tea then heal(v,35) mana(s,v,15)
            elseif n then shield(s,v,n,u)
            elseif v~=u and (not weak or v.hp/v.maxHp<weak.hp/weak.maxHp) then weak=v end
        end
    end
    return weak
end

-- A cast stores only serialisable values so active fields survive hot reload.
local function field(s,u,id,kind,x,z,delay,count)
    local list=s.mobility or {}
    s.mobility=list
    local f={u=u,id=id,kind=kind,x=x,z=z,a=u.x,b=u.z,age=0,due=delay,count=count or 1}
    list[#list+1]=f
    return f
end

local function segment(v,a,b,x,z)
    local dx,dz=x-a,z-b
    local t=max(0,min(1,((v.x-a)*dx+(v.z-b)*dz)/max(.001,dx*dx+dz*dz)))
    return (v.x-a-t*dx)^2+(v.z-b-t*dz)^2
end

local function visible(s,u,v)
    if u==s then return s:visible(v.x,v.z) end
    return s:botVisible(u,v.x,v.z)
end

-- Field kinds cast by W. Every other field comes from E.
local guards={trap=true,tea=true,regen=true,discharge=true,counter=true}
local function pulse(s,f,x,z,r,damage,cc,time,power,line,limit)
    local u=f.u
    local hits=0
    for group=1,3 do
        local list=group==1 and s.teams or group==2 and s.drill.units or s.jungle.units
        for _,v in ipairs(list) do
            if v.hp>0 and (v.neutral or v.team~=u.team)
                and (line and segment(v,f.a,f.b,x,z) or (v.x-x)^2+(v.z-z)^2)<=r*r
                and visible(s,u,v) then
                hits=hits+1
                if f.id=="kettle" then v.scaldEnd=s.time+1.5 end
                if damage>0 then
                    local amount=f.id=="hedge" and f.kind=="dash" and v.neutral and damage*2 or damage
                    s:spellHit(u,v,amount,"hit",guards[f.kind] and "W" or "E")
                end
                if cc and v.hp>0 then s:spellCC(u,v,cc,time,power) end
                if hits==limit then return hits end
            end
        end
    end
    return hits
end

local function nearest(s,u,r,heroesOnly,beam)
    local best,dist=nil,r*r
    for group=1,heroesOnly and 1 or 3 do
        local list=group==1 and s.teams or group==2 and s.drill.units or s.jungle.units
        for _,v in ipairs(list) do
            if v.hp>0 and (v.neutral or v.team~=u.team) then
                local d=(v.x-u.x)^2+(v.z-u.z)^2
                if d<=dist and (not beam or segment(v,beam.a,beam.b,beam.x,beam.z)<=1.6)
                    and visible(s,u,v) then best,dist=v,d end
            end
        end
    end
    return best
end

local function guard(s,u,id,x,z)
    local a,b=u.x,u.z
    if id=="hedge" then
        prime(s,u)
        local f=field(s,u,id,"trap",x,z,.35)
        s:spellFX(u,"trap",x,z,x,z,2.2,5,f)
    elseif id=="kettle" then
        field(s,u,id,"tea",x,z,1,3)
        s:spellFX(u,"zone",x,z,x,z,4.5,3)
    elseif id=="badger" then
        local f=field(s,u,id,"regen",a,b,1,3)
        pulse(s,f,a,b,5,0,"slow",1.4,.55)
        s:spellFX(u,"burst",a,b,a,b,5,.42,f)
    elseif id=="forklift" then
        shield(s,u,205)
        local ally=allies(s,u,a,b,7)
        if ally then shield(s,ally,110,u) end
    elseif id=="lollipop" then
        allies(s,u,a,b,6,130)
        heal(u,45)
    elseif id=="seer" then
        local n=40*(u==s and u.stacks or u.book.charges)
        if u==s then u.stacks=0 else u.book.charges=0 end
        shield(s,u,115)
        heal(u,n)
        local ally=allies(s,u,a,b,7)
        if ally then heal(ally,n) end
    elseif id=="pylon" then
        shield(s,u,105)
        shorten(s,u,"Q",2)
        field(s,u,id,"discharge",a,b,1.2)
    else
        if id=="warden" or id=="dart" then
            if u==s then s.swing=0 else u.cd=0 end
        end
        if id=="dart" then
            prime(s,u)
            shield(s,u,95)
        else
            shield(s,u,id=="binlid" and 190 or 140)
            local f=field(s,u,id,"counter",a,b,0)
            f.initial=u==s and u.shield or u.book.shield
        end
    end
end

local function arrive(s,f)
    if f.id=="badger" then Sound.near(s,f.u,"Landing",f.u==s and .43 or .25,.08,true) end
    local u,id,x,z=f.u,f.id,f.x,f.z
    if id=="binlid" then pulse(s,f,x,z,2.25,90,"slow",1,.65,true)
    elseif id=="forklift" then pulse(s,f,x,z,2.4,95,"knockup",.55,nil,true)
    elseif id=="hedge" then pulse(s,f,x,z,3,85)
    elseif id=="badger" then
        if pulse(s,f,x,z,3.2,85,"knockup",.65)>0 then prime(s,u) end
        s:spellFX(u,"burst",x,z,x,z,3.2,.35,f)
        return true
    elseif id=="kettle" then
        f.kind,f.due,f.count="steam",f.age,4
        s:spellFX(u,"beam",f.a,f.b,x,z,2,2)
        return false
    elseif id=="dart" then
        shorten(s,u,"Q",1)
        local v=nearest(s,u,10)
        if v then
            s:spellFX(u,"bolt",x,z,v.x,v.z,.4,.18)
            s:spellHit(u,v,75,"hit","E")
        end
        return true
    elseif id=="pylon" then
        local hits=pulse(s,f,x,z,5,80,nil,nil,nil,false,3)
        mana(s,u,10*hits)
    end
    s:spellFX(u,"burst",x,z,x,z,id=="pylon" and 5 or 3,.35)
    return true
end

function Mobility.cast(s,u,key,x,z)
    local id=u==s and s.champion or u.heroId
    Sound.spell(s,u,key)
    if key=="W" then guard(s,u,id,x,z) return end
    local duration=Mobility.dash[id]
    if duration then
        if duration==0 then
            s:spellFX(u,"beam",u.x,u.z,x,z,.6,.2)
            u.x,u.z=x,z
            arrive(s,{id=id,u=u,x=x,z=z})
        else
            local f=field(s,u,id,"dash",x,z,duration)
            s:spellFX(u,"dash",u.x,u.z,x,z,1.2,duration,id=="badger" and f or nil)
        end
    elseif id=="warden" then
        field(s,u,id,"tow",x,z,.18)
        s:spellFX(u,"beam",u.x,u.z,x,z,1.2,.28)
    elseif id=="lollipop" then
        local f=field(s,u,id,"stop",x,z,.6)
        local dx,dz=x-u.x,z-u.z
        local d=sqrt(dx*dx+dz*dz)
        if d<.01 then d,dx,dz=1,1,0 end
        f.a,f.b=x-4*dz/d,z+4*dx/d
        f.x,f.z=x+4*dz/d,z-4*dx/d
        s:spellFX(u,"beam",f.a,f.b,f.x,f.z,1.65,.6)
    else
        field(s,u,id,"draw",x,z,.7)
        s:spellFX(u,"zone",x,z,x,z,3.75,.7)
    end
end

local function advance(s,f,dt)
    local u,id,x,z,k=f.u,f.id,f.x,f.z,f.kind
    if u.hp<=0 then return true end
    f.age=f.age+dt
    if k=="dash" then
        local phase=1-max(0,1-f.age/f.due)^2
        u.x,u.z=f.a+(x-f.a)*phase,f.b+(z-f.b)*phase
        if f.age>=f.due then return arrive(s,f) end
        return false
    end
    if f.age<f.due then return false end
    if k=="counter" then
        if f.age>(id=="binlid" and 1 or 2) then return true end
        if (u==s and u.shield or u.book.shield)>=f.initial then return false end
        if id=="binlid" then
            pulse(s,f,u.x,u.z,4,75)
            s:spellFX(u,"burst",u.x,u.z,u.x,u.z,4,.36)
        else
            local v=nearest(s,u,9,true)
            if v then
                s:spellCC(u,v,"stun",.8)
                s:spellFX(u,"bolt",u.x,u.z,v.x,v.z,.55,.26)
            end
        end
    elseif k=="trap" then
        if f.age>5 then return true end
        f.due=f.age+.1
        if pulse(s,f,x,z,2.2,70,"root",1)==0 then return false end
        s:spellFX(u,"burst",x,z,x,z,2.2,.3,f)
    elseif k=="discharge" then
        pulse(s,f,u.x,u.z,4.5,90)
        s:spellFX(u,"burst",u.x,u.z,u.x,u.z,4.5,.38)
    elseif k=="tow" then
        local v=nearest(s,u,9,false,f)
        if v then
            s:spellHit(u,v,85,"hit","E")
            if v.hp>0 then s:spellCC(u,v,"pull",.24,3) end
        end
    elseif k=="stop" then
        pulse(s,f,x,z,1.65,75,"stun",.9,nil,true)
        s:spellFX(u,"slash",f.a,f.b,x,z,1.65,.32)
    elseif k=="draw" then
        pulse(s,f,x,z,3.75,80,"pull",.24,2)
        shorten(s,u,"W",2)
        s:spellFX(u,"burst",x,z,x,z,3.75,.32)
    else
        if k=="tea" then allies(s,u,x,z,4.5,nil,true)
        elseif k=="regen" then heal(u,40)
        elseif k=="steam" then pulse(s,f,x,z,2,30,nil,nil,nil,true) end
        f.due=f.due+(k=="steam" and .5 or 1)
        f.count=f.count-1
        return f.count<=0
    end
    return true
end

function Mobility.cancel(s,u)
    local list=s.mobility
    if not list then return end
    for _,f in ipairs(list) do
        if f.u==u and f.kind=="dash" then f.cancelled=true end
    end
end

function Mobility.update(s,dt)
    local list=s.mobility
    if not list then return end
    for i=#list,1,-1 do
        if list[i].cancelled or advance(s,list[i],dt) then
            list[i]=list[#list]
            list[#list]=nil
        end
    end
end
return Mobility
