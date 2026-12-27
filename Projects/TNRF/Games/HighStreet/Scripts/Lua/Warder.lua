-- ======================================================================================================================
--  RetroModern Engine
-- ----------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-21
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Warder.lua
--  Description: Play the Blender tower rig while keeping targeting and damage in Match.
-- ======================================================================================================================

local frames=require("WarderFrames")
local Impact=require("Impact")
local Vision=require("Vision")
local Warder={}

function Warder.bind(t,index)
    local slot=frames.slots[index]
    if not slot then return end
    local rig=rm.scene.findByGuid(slot[1])
    if not rig then return end -- match loaded before this scene revision
    local m={rig=rig,ruin=assert(rm.scene.findByGuid(slot[2])),slot=slot}
    rig.active,m.ruin.active,t.object.active=false,false,true
    for i=3,#slot do
        m[i-2]=assert(rm.scene.findByGuid(slot[i])):getTransform()
    end
    t.warder=m
end

local function sample(t,clip,f)
    local m=t.warder
    local i=math.min(#clip,math.floor(f))
    local row=clip[i]
    if m.row==row then return end
    if not m.row then t.object.active,m.rig.active=false,true end
    m.row=row
    local j=1
    for _,p in ipairs(m) do
        p.position=Vec3(row[j]*.001,row[j+1]*.001,row[j+2]*.001)
        p.rotation=Quat.fromEuler(row[j+3]*.01,row[j+4]*.01,row[j+5]*.01)
        j=j+6
    end
end

local function seen(s,t)
    if s.vision and not Vision.point(s,1,t.x,t.z) then return false end
    local x,y=s:project(t.x,s:height(t.x)+3,t.z)
    return x and x>-.15 and x<1.15 and y>-.25 and y<1.25
end

local function spark(s,t,y,size)
    Impact.emit(s.impacts,t.team==1 and "TealSparks" or "RedSparks",
        t.x,y,t.z,.32,0,size)
end

function Warder.fire(s,t,target)
    local m=t.warder
    local primed=m.charged and m.shot and s.time-m.shot<1.65
    m.shot,m.charged,m.target=s.time,false,target
    if seen(s,t) then
        if not primed then Impact.seal(s,t,.16) end
    end
end

function Warder.breakApart(s,t)
    local m=t.warder
    m.fall,m.shot,m.target=s.time,nil,nil
    sample(t,frames.fall,1)
end

function Warder.update(s,t)
    local m=t.warder
    if m.fall then
        local f=1+(s.time-m.fall)*60
        if f>=#frames.fall then
            m.rig.active,m.ruin.active=false,true
            m.fall,m.row=nil,nil
            return
        end
        sample(t,frames.fall,f)
        if f>=42 and not m.burst then
            m.burst=true
            if seen(s,t) then
                local y=s:height(t.x)
                spark(s,t,y+3.4,4.9)
                Impact.emit(s.impacts,"Aftershock",t.x,y+.4,t.z,.48,15,6)
                Impact.emit(s.impacts,"Chip",t.x,y+1.8,t.z,.62,36,4.4)
            end
        end
        if f>=79 and not m.landed then
            m.landed=true
            if seen(s,t) then
                local y=s:height(t.x)
                Impact.emit(s.impacts,"BlastWave",t.x,y+.28,t.z,.44,0,4.6)
                Impact.emit(s.impacts,"Chip",t.x,y+.43,t.z,.49,79,3.7)
            end
        end
    elseif m.shot then
        -- A first shot is immediate. Wind up the next one during the cooldown.
        local elapsed=s.time-m.shot
        local lead=.35
        local remaining=t.cd-s.time
        if remaining<=0 or elapsed>=1.55 then
            m.rig.active,t.object.active=false,true
            m.shot,m.row,m.target=nil,nil,nil
        elseif remaining<=lead and (m.charged or (m.target.hp>0 and not m.target.unseen and
            (m.target.x-t.x)^2+(m.target.z-t.z)^2<=144)) then
            if not m.charged then
                m.charged=true
                if seen(s,t) then
                    Impact.seal(s,t,remaining+.12)
                end
            end
            sample(t,frames.fire,1+(lead-remaining)*60)
        elseif elapsed>=.75 then
            m.rig.active,t.object.active=false,true
            m.row=nil
            if remaining<=lead then m.shot,m.target=nil,nil end
        else
            sample(t,frames.fire,22+elapsed*60)
        end
    end
end

return Warder
