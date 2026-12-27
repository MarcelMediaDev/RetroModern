-- ======================================================================================================================
--  RetroModern Engine
-- ----------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-21
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Den.lua
--  Description: Drive baked worker and wildlife poses from combat phase and travelled distance.
-- ======================================================================================================================

local tracks=require("DenFrames")
local Den={}

local function bind(row)
    local m={clips=tracks[row.role],role=row.role}
    for i,id in ipairs(row) do
        local obj=rm.scene.findByGuid(id)
        if not obj then return end
        local t=obj:getTransform()
        m[i]={obj=obj,t=t,p=t.position or Vec3(0,0,0)}
    end
    if row.heavy then m.heavy=bind(row.heavy) end
    return m
end

function Den.worker(slot) return bind(tracks.crew[slot]) end
function Den.creature(i) return bind(tracks.wild[i]) end

local function sample(m,clip,phase)
    local rows=m.clips[clip]
    local f=math.max(0,math.min(1,phase))*(#rows-1)
    local index=math.min(#rows-1,math.floor(f)+1)
    local a,b,t=rows[index],rows[index+1],f-index+1
    local j=1
    for _,joint in ipairs(m) do
        local x,y,z=a[j]+(b[j]-a[j])*t,a[j+1]+(b[j+1]-a[j+1])*t,a[j+2]+(b[j+2]-a[j+2])*t
        if x~=joint.x or y~=joint.y or z~=joint.z then
            joint.x,joint.y,joint.z=x,y,z
            local p=joint.p
            joint.t.position=Vec3(p.x+x*.001,p.y+y*.001,p.z+z*.001)
        end
        j=j+3
        x,y,z=a[j]+(b[j]-a[j])*t,a[j+1]+(b[j+1]-a[j+1])*t,a[j+2]+(b[j+2]-a[j+2])*t
        if x~=joint.rx or y~=joint.ry or z~=joint.rz then
            joint.rx,joint.ry,joint.rz=x,y,z
            joint.t.rotation=Quat.fromEuler(x*.01,y*.01,z*.01)
        end
        j=j+3
    end
end

function Den.march(u,time)
    local m=u.rig.den
    if m.heavy then
        local heavy=u.reinforced==true
        if heavy~=m.reinforced then
            for _,part in ipairs(m) do part.obj.active=not heavy end
            for _,part in ipairs(m.heavy) do part.obj.active=heavy end
            m.reinforced=heavy
        end
        if heavy then m=m.heavy end
    end
    if u.dead then sample(m,"death",u.dead/.38)
    elseif u.attack then sample(m,"attack",u.attack)
    elseif u.moving then
        sample(m,"walk",m.role=="Siege" and (u.distance/3.01)%1 or (u.distance/1.56+u.slot*.19)%1)
    else sample(m,"idle",(time*.54+u.slot*.11)%1) end
end

local rates={Kite=.74,Toll=.39,Crown=.44,Cap=.68,Spring=.54,Furnace=.36}
function Den.fight(u,time)
    local m=u.rig.den
    if u.death then sample(m,"death",(time-u.death)/.6)
    elseif u.tell then sample(m,"attack",.6*(1-u.tell/u.delay))
    elseif u.strike then sample(m,"attack",1-.4*u.strike/.32)
    else sample(m,"idle",(time*rates[m.role]+u.x*.13)%1) end
end

return Den
