-- ======================================================================================================================
--  RetroModern Engine
-- ----------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-21
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Vault.lua
--  Description: Bind shared crystal parts to the existing eight fortress anchors.
-- ======================================================================================================================

local frames=require("VaultFrames")
local Impact=require("Impact")
local Vault={}
local fps=30

function Vault.bind(t,index)
    local slot=frames.slots[index]
    if not slot then return end
    local m={clip=frames[slot.model],offset=index*13}
    for i,id in ipairs(slot) do
        local o=rm.scene.findByGuid(id)
        if not o then return end
        o.active=true
        m[i]={object=o,transform=o:getTransform()}
    end
    t.vault=m
end

-- Tracks store millimetres and hundredths of a degree. Choose the
-- equivalent XYZ representation closest to the previous key at a pole.
local function delta(a,b)
    return (b-a+18000)%36000-18000
end

local function sample(m,clip,frame,loop)
    if loop and frame>=#clip then frame=0 end
    local i=math.floor(frame)
    local row=clip[i+1]
    local following=clip[i+2] or (loop and clip[1]) or row
    local blend=frame-i
    if m.row==row and (row==following or blend==m.blend) then return end
    local j=1
    for _,part in ipairs(m) do
        local size=row[j+6]+(following[j+6]-row[j+6])*blend
        if size~=part.size then
            if not part.size or (size>0)~=(part.size>0) then part.object.active=size>0 end
            part.size=size
            if size>0 then
                local v=size*.001
                part.transform.scale=Vec3(v,v,v)
            end
        end
        if size>0 then
            local x=row[j]+(following[j]-row[j])*blend
            local y=row[j+1]+(following[j+1]-row[j+1])*blend
            local z=row[j+2]+(following[j+2]-row[j+2])*blend
            if part.x~=x or part.y~=y or part.z~=z then
                part.x,part.y,part.z=x,y,z
                part.transform.position=Vec3(x*.001,y*.001,z*.001)
            end
            local a,b,c=row[j+3],row[j+4],row[j+5]
            local u,v,w=following[j+3],following[j+4],following[j+5]
            if math.abs(delta(a,u))>9000 and math.abs(delta(c,w))>9000 then
                u,v,w=u+18000,18000-v,w+18000
            end
            a,b,c=a+delta(a,u)*blend,b+delta(b,v)*blend,c+delta(c,w)*blend
            if part.a~=a or part.b~=b or part.c~=c then
                part.a,part.b,part.c=a,b,c
                part.transform.rotation=Quat.fromEuler(a*.01,b*.01,c*.01)
            end
        end
        j=j+7
    end
    m.row,m.blend=row,blend
end

local function collapse(m,time)
    local clip=m.clip.fall
    sample(m,clip,math.min(#clip-1,math.max(0,time)*fps))
end

function Vault.flash(s,t)
    local big=t.role=="Core"
    Impact.burst(s,t.team==1 and "Ice" or "Fire",t.x,t.z,big and 5 or 3.7,16)
    Impact.emit(s.impacts,t.team==1 and "TealSparks" or "RedSparks",
        t.x,s:height(t.x)+(big and 4.12 or 2.02),t.z,.45,0,big and 3 or 1.7)
end

function Vault.update(s,t)
    local m=t.vault
    if t.rebuild then
        if not m.broken then
            m.broken=s.time
            Vault.flash(s,t)
        end
        collapse(m,math.min(s.time-m.broken,t.rebuild-s.time))
    elseif t.hp>0 then
        if m.broken then
            Vault.flash(s,t)
            m.broken=nil
            m.offset=-s.time*fps
            sample(m,m.clip.idle,0,true)
        end
        local f=s.time*fps+m.offset
        local x,y=s:project(t.x,s:height(t.x)+2,t.z)
        if x and x>-.25 and x<1.25 and y>-.4 and y<1.4 then
            sample(m,m.clip.idle,f%#m.clip.idle,true)
        elseif m.row and m.row~=m.clip.idle[1] then
            sample(m,m.clip.idle,0,true)
        end
    end
end

function Vault.ending(t,time)
    local m=t.vault
    if time<0 then
        local idle=m.clip.idle
        sample(m,idle,(time*fps)%#idle,true)
    else
        collapse(m,time)
    end
end

return Vault
