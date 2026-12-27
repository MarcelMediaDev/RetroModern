-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/BinlidMotion.lua
--  Description: Sample the drafted champion's Blender actions against combat phases.
-- =====================================================================================================================

local frames=require("BinlidFrames")
local roster=require("RosterFrames")
roster.binlid=frames
local claws=require("ImpactRefs").SettTalons
local Motion={}

local function extend(part,length)
    local showing=length>.015
    if part.shown~=showing then part.obj.active=showing part.shown=showing end
    -- Broader silhouette at the overhead camera's normal play distance.
    if showing then part.t.scale=Vec3(1.55,1.32,length) end
end

local function talon(i)
    local obj=assert(rm.scene.findByGuid(claws[i]))
    return {obj=obj,t=obj:getTransform()}
end

local function thrust(frame,beat)
    -- Keep the edge fully out across contact, even on short casts.
    local t=math.min(1,math.max(0,(4-math.abs(frame-beat))/2.25))
    return t*t*(3-2*t)
end
local spells={Q=7,W=8,E=9,R=10}
local function bind(index,id)
    local ids=roster[id].slots[index]
    local root=rm.scene.findByGuid(ids[1])
    if not root then return end
    local m={root=root,age=0,flash=0,champion=id}
    for i,guid in ipairs(ids) do
        local t=assert(rm.scene.findByGuid(guid)):getTransform()
        m[i]={t=t,origin=t.position}
    end
    if id=="badger" then
        m.left,m.right=talon(index*2+1),talon(index*2+2)
    end
    return m
end

function Motion.equip(actor,index,id,parts,prefix)
    if actor.motion then actor.motion.root.active=false end
    actor.motion=roster[id] and bind(index,id) or nil
    if actor.motion then actor.motion.root.active=true end
    for _,name in ipairs({"Torso","LegL","LegR"}) do
        parts[prefix..name].obj.active=not actor.motion
    end
end

local function selectClip(s,u,m,dt)
    if u.hp<=0 then
        if not m.dead then m.dead=s.time end
        if m.champion=="binlid" then return 17,(s.time-m.dead)*60/99 end
        return 15,(s.time-m.dead)*60/105
    end
    if m.dead then
        m.dead=nil
        m.recover=s.time
    end
    if (u.airUntil or 0)>s.time then return 14,(s.time-u.airStart)/(u.airUntil-u.airStart) end
    if (u.stunned or 0)>s.time then return 12,(m.age%1.6)/1.6 end
    local spell=u.bot and u.cast and u.cast.key or (u.pose=="cast" and u.spell)
    if spells[spell] then return spells[spell],u.bot and u.cast and u.cast.phase or u.phase end
    local swing=u.bot and u.attack or (u.pose=="attack" and u.phase)
    if swing then
        if not m.swing or swing<m.swing then
            m.combo=u.bot and ((m.combo or -1)+1)%3 or u.stacks
        end
        m.swing=swing
        return 4+m.combo,swing
    end
    m.swing=nil
    if u.recall then
        local elapsed=8-u.recall+s.time
        if m.champion~="binlid" then return 13,(elapsed/4)%1 end
        if elapsed>=6.25 then return 15,(elapsed-6.25)/1.75 end
        return 13,(elapsed/3.125)%1
    end
    if m.hit and s.time-m.hit<.38 then return 11,(s.time-m.hit)/.38 end
    if u.moving or u.pose=="run" then
        m.recover=nil
        local slowed=(u.hindered or 0)>s.time
        m.stride=((m.stride or 0)+dt/(slowed and 1.46 or .77))%1
        return slowed and 2 or 3,m.stride
    end
    if m.recover and s.time-m.recover<1.27 then return 16,(s.time-m.recover)*60/76 end
    if m.champion=="binlid" and (m.clip==13 or (m.clip==1 and m.age>9)) then
        if m.clip~=13 then return 13,0 end
        if m.age<2.8 then return 13,m.age/2.8 end
    end
    return 1,(s.time/3)%1
end

local function mix(a,b,j,t)
    return a[j]+(b[j]-a[j])*t
end

function Motion.update(s,u,dt)
    local m=u.motion
    if u.flash>m.flash then m.hit=s.time end
    m.flash=u.flash
    local id,phase=selectClip(s,u,m,dt)
    if id~=m.clip then
        m.clip,m.age=id,0
        m.blend=(id==16 or not m.ready) and 0 or .075
        for _,p in ipairs(m) do p.ax,p.ay,p.az=p.x,p.y,p.z end
    end
    m.age=m.age+dt
    m.blend=math.max(0,m.blend-dt)
    local weight=(m.blend/.075)^2
    local tracks=roster[m.champion or "binlid"]
    local clip=tracks[id]
    local f=math.max(0,math.min(1,phase))*(#clip-1)
    if m.left then
        local frame=id==7 and f+1 or 0
        extend(m.left,math.max(1.24*thrust(frame,10),1.48*thrust(frame,27)))
        extend(m.right,1.24*thrust(frame,16))
        -- Hold the last left through the rake. Spend the neutral padding
        -- at the end of the authored clip on the drive into contact.
        if id==7 and f>15 then
            if f<26 then f=15+(f-15)*5/11
            else f=20+(f-26)*15/9 end
        end
    end
    -- Pick both poses from the retimed frame so interpolation stays in [0,1].
    local k=math.min(#clip-1,math.floor(f)+1)
    local a,b,t=clip[k],clip[k+1],f-k+1
    local j=1
    for i,p in ipairs(m) do
        if tracks==frames and (i==1 or i==2 or i==8) or tracks.pos and tracks.pos[i] then
            local x,y,z=mix(a,b,j,t),mix(a,b,j+1,t),mix(a,b,j+2,t)
            if i==1 and id==14 then y=0 end -- combat already supplies the airborne arc
            p.t.position=p.origin+Vec3(x*.0001,y*.0001,z*.0001)
            j=j+3
        end
        local x,y,z=mix(a,b,j,t)*.01,mix(a,b,j+1,t)*.01,mix(a,b,j+2,t)*.01
        if weight>0 then
            x=x+((p.ax-x+180)%360-180)*weight
            y=y+((p.ay-y+180)%360-180)*weight
            z=z+((p.az-z+180)%360-180)*weight
        end
        p.x,p.y,p.z=x,y,z
        p.t.rotation=Quat.fromEuler(x,y,z)
        j=j+3
        if tracks.scale and tracks.scale[i] then
            local size=mix(a,b,j,t)*.0001
            p.t.scale=Vec3(size,size,size)
            j=j+1
        end
    end
    m.ready=true
end

return Motion
