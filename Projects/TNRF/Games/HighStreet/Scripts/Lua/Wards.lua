-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Wards.lua
--  Description: Manage the council's street cameras, signal jammers and mobile patrols.
-- =====================================================================================================================

local Sound=require("Sound")
local Vision=require("Vision")
local Impact=require("Impact")
local Wards={}
local min,max,ceil=math.min,math.max,math.ceil
local function close(u,x,z,r)
    return (x-u.x)^2+(z-u.z)^2<=r*r
end

local function notice(s,msg)
    s.wardNotice,s.wardNoticeUntil=msg,s.time+1.65
end

local function recharge(u,t)
    if not u.wardCharges then u.wardCharges=2 end
    while u.wardRecharge and u.wardRecharge<=t do
        u.wardCharges=u.wardCharges+1
        u.wardRecharge=u.wardCharges<2 and u.wardRecharge+80 or nil
    end
end

local function place(s,u,x,z,control,prepaid)
    local oldest,count=nil,0
    for i,w in ipairs(s.wards) do
        if w.team==u.team and w.hp>0 and w.expires>s.time then
            if close(w,x,z,1.6) then return false end
            if w.owner==u and w.control==control then
                count=count+1
                oldest=oldest or i
            end
        end
    end
    if count>=(control and 1 or 2) then
        local old=table.remove(s.wards,oldest)
        old.hp=0
    end
    if not prepaid then
        u.wardCharges=u.wardCharges-1
        u.wardRecharge=u.wardRecharge or s.time+80
    end
    local hp=control and 4 or 3
    s.wards[#s.wards+1]={ward=true,team=u.team,x=x,z=z,control=control,owner=u,
        hp=hp,maxHp=hp,expires=s.time+(control and 240 or 105),born=s.time}
    if u.team==1 then Impact.burst(s,control and "Rose" or "Honey",x,z,1.8,3) end
    return true
end

function Wards.use(s,key,x,z)
    if not s.teams or s.hp<=0 or (s.stunned or 0)>s.time then return false end
    s.wards=s.wards or {}
    recharge(s,s.time)
    if key=="8" or key=="Num8" then
        if (s.sweepReady or 0)>s.time then
            notice(s,"Sweep ready in "..ceil(s.sweepReady-s.time).."s")
            return false
        end
        s.sweepUntil,s.sweepReady=s.time+8,s.time+90
        Sound.play(s,"Ward",.22,.15)
        notice(s,"Traffic patrol   /   8s sweep")
        return true
    end
    local control=key=="control"
    local prepaid=control or key=="stealth"
    if not prepaid and key~="4" and key~="Num4" then return false end
    if not x or not z then notice(s,"Aim at the ground") return false end
    if not prepaid and s.wardCharges==0 then
        notice(s,"Camera ready in "..ceil(s.wardRecharge-s.time).."s")
        return false
    end
    local a,b=s:landing(x,z,8)
    if close(s,a,b,.3) or not place(s,s,a,b,control,prepaid) then
        notice(s,"Choose clear ground")
        return false
    end
    Sound.play(s,"Ward",.22,.15)
    notice(s,control and "Control ward placed" or prepaid and "Stealth ward placed" or "Street camera   /   "..s.wardCharges.." left")
    return true
end

function Wards.pick(s,x,z)
    if not s.wards or not x or not z then return end
    for _,w in ipairs(s.wards) do
        if w.team~=s.team and w.hp>0 and w.expires>s.time and close(w,x,z,1.25)
            and Vision.seen(s,s.team,w) then return w end
    end
end

function Wards.hit(s,u,w)
    if not w.ward or w.team==u.team or w.hp<=0 or w.expires<=s.time
        or u.hp<=0 or not Vision.seen(s,u.team,w) then return false end
    w.hp=w.hp-1
    if s.impacts and Vision.seen(s,s.team,w) then
        Impact.hit(s,w.x,w.z,u.team,w.hp==0 and "last" or "hit")
    end
    if w.hp==0 then
        u.gold=u.gold+30
        if u==s then notice(s,"Camera removed   /   +30g") end
    elseif u==s then notice(s,"Camera   /   "..w.hp.." HP") end
    return true
end

local function detect(s,u,r)
    for _,w in ipairs(s.wards) do
        if w.team~=u.team and close(w,u.x,u.z,r) and s:botVisible(u,w.x,w.z) then
            w.revealedUntil=s.time+.3
            if not w.control then w.disabledUntil=s.time+.3 end
        end
    end
end

-- Probe reachable gaps on both sides of the lane. Patrols choose a sweep
-- from their own position and cooldown, without looking for unseen targets.
local offsets={{0,7},{0,-7},{5,5},{5,-5},{-5,5},{-5,-5},{7,0},{-7,0}}
local function patrol(s,u)
    if s.time<(u.nextPatrol or 15+(u.seat or u.botIndex)) then return end
    u.nextPatrol=s.time+.55
    if u.hp<=0 or u.recall or u.attack or u.cast or u.target or (u.stunned or 0)>s.time then return end
    for _,w in ipairs(s.wards) do
        if w.team~=u.team and w.hp>0 and close(u,w.x,w.z,u.range) and u.cd<=0
            and s:botVisible(u,w.x,w.z) and Wards.hit(s,u,w) then
            u.cd=u.period
            return
        end
    end
    if math.abs(u.x)>42 then return end
    if u.jungler and s.time>60 and (u.sweepReady or 0)<=s.time then
        u.sweepUntil,u.sweepReady=s.time+8,s.time+90
    end
    if (u.nextPlacement or 0)>s.time then return end
    recharge(u,s.time)
    if u.wardCharges<1 then return end
    local x,z
    for _,p in ipairs(offsets) do
        local a,b=math.floor(u.x+p[1]+.5),math.floor(u.z+p[2]+.5)
        if s:botVisible(u,a,b) then
            local free=true
            for _,w in ipairs(s.wards) do
                if w.team==u.team and close(w,a,b,9) then free=false break end
            end
            if free then
                if Vision.brush(a,b) then x,z=a,b break end
                if not x then x,z=a,b end
            end
        end
    end
    if x and place(s,u,x,z,false) then u.nextPlacement=s.time+66 end
end

function Wards.update(s,dt)
    if not s.teams then return end
    s.wards=s.wards or {}
    recharge(s,s.time)
    for i=#s.wards,1,-1 do
        local w=s.wards[i]
        if w.hp<=0 or w.expires<=s.time then
            w.hp=0
            table.remove(s.wards,i)
        end
    end
    if (s.nextDetection or 0)>s.time then return end
    s.nextDetection=s.time+.1
    for _,w in ipairs(s.wards) do
        if w.control then detect(s,w,9) end
    end
    for _,u in ipairs(s.teams) do
        if u.bot then patrol(s,u) end
        if u.hp<=0 then u.sweepUntil=nil end
        if (u.sweepUntil or 0)>s.time then
            detect(s,u,8)
            for _,v in ipairs(s.teams) do
                if v.team~=u.team and v.hp>0 and close(v,u.x,u.z,8) and s:botVisible(u,v.x,v.z) then
                    v.revealedUntil=max(v.revealedUntil or 0,s.time+.3)
                end
            end
        end
    end
end

-- Clone only visible hardware, reusing the scene's painted meshes. Each
-- team can have 15 cameras and five sweeps. Hidden parts return to the pool.
local function part(s,key,x,y,z,pitch,yaw,width,height,depth)
    local pool=s.cameraParts[key]
    if not pool then pool={used=0} s.cameraParts[key]=pool end
    pool.used=pool.used+1
    local p=pool[pool.used]
    if not p then
        local obj=s.impacts[key][1].obj:clone()
        p={obj=obj,t=obj:getTransform()}
        pool[pool.used]=p
    end
    if not p.shown then p.obj.active=true p.shown=true end
    p.t.position=Vec3(x,y,z)
    p.t.rotation=Quat.fromEuler(pitch,yaw,0)
    p.t.scale=Vec3(width,height,depth)
end

local function onScreen(s,u)
    local x,y=s:project(u.x,s:height(u.x)+1,u.z)
    return x and x>-.15 and x<1.15 and y>-.25 and y<1.25
end

-- Detector range stays fixed. Only the narrow leading edge travels.
-- Short strokes follow the ramp independently and leave the centre readable.
local function radar(s,u)
    local key=u.team==1 and "IceFleck" or "FireFleck"
    local left=u.sweepUntil-s.time
    local strength=min(1,left*3,max(.01,(8-left)*5))
    local bearing=(8-left)*math.pi
    for i=0,15 do
        local a=i*math.pi/8
        local x,z=u.x+8*math.sin(a),u.z+8*math.cos(a)
        local tail=(bearing-a)%(2*math.pi)
        local glow=math.exp(-2.7*tail)
        local w=(.26+.44*glow)*strength
        part(s,key,x,s:height(x)+.14,z,0,90+i*22.5,w,w,(.44+1.52*glow)*strength)
    end
    for j=0,2 do
        local a=bearing-j*.095
        local dx,dz=math.sin(a),math.cos(a)
        local w=(.52-.18*j)*strength
        for i=1,3 do
            local r=1.15+i*2.2
            local x,z=u.x+r*dx,u.z+r*dz
            local incline=math.deg(math.atan(s:height(x-2.2*dx)-s:height(x),2.2))
            part(s,key,x,s:height(x)+.18,z,incline,math.deg(a),w,w,2.25)
        end
    end
end

function Wards.draw(s)
    if not s.wards or not s.impacts or not s.impacts.Crown[1].obj.clone then return end
    s.cameraParts=s.cameraParts or {}
    for _,pool in pairs(s.cameraParts) do pool.used=0 end
    for _,w in ipairs(s.wards) do
        if w.hp>0 and onScreen(s,w) and Vision.seen(s,s.team,w) then
            local y=s:height(w.x)
            local a=s.time*94
            local h=(w.disabledUntil or 0)>s.time and .4 or 1.24+.09*math.sin(s.time*4)
            local r=.34+.37*w.hp/w.maxHp
            part(s,"Shilling",w.x,y+.12,w.z,0,0,.43,.45,.43)
            part(s,w.team==1 and "TealShot" or "RedShot",w.x,y+h,w.z,-90,a,1.55,1.55,h*.54)
            local colour=w.control and "HoneyWave" or w.team==1 and "IceWave" or "FireWave"
            part(s,colour,w.x,y+.13,w.z,0,a*.28,r,.24,r)
        end
    end
    for _,u in ipairs(s.teams) do
        if (u.sweepUntil or 0)>s.time and onScreen(s,u) and Vision.seen(s,s.team,u) then
            radar(s,u)
        end
    end
    for _,pool in pairs(s.cameraParts) do
        for i=pool.used+1,#pool do
            local p=pool[i]
            if not p.shown then break end
            p.obj.active=false
            p.shown=false
        end
    end
end

return Wards
