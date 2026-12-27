-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/ChapterReveal.lua
--  Description: The Draw. Match the window shot, hold the portrait and slip into Marcel's seat.
-- =====================================================================================================================

local Chapter={}
local function ease(u)
    u=math.min(1,math.max(0,u))
    return u*u*(3-2*u)
end

-- Both scenes run the same performance. Time zero is the held frame at the
-- scene boundary, with the first flash from the display already dying away.
function Chapter.actor(o)
    o.marcel.active=true
    o.head.active=true
    return {head=o.head:getTransform(),left=o.foreL:getTransform(),right=o.foreR:getTransform(),desk=o.desk}
end

function Chapter.perform(actor,t)
    local typing=1-ease((t+2.34)/.59)
    local glance=ease((t+3.45)/1.28)-ease((t+1.97)/.58)
    local impact=ease((t+1.86)/.11)-ease((t+1.71)/1.18)
    local beat=ease((t-.34)/.16)-ease((t-.56)/1.05)
    local look=ease((t+1.79)/.53)-ease((t-2.49)/1.47)
    actor.left.rotation=Quat.fromEuler(0,0,typing*(1.11*math.sin(t*18)+.72*math.sin(t*24)))
    actor.right.rotation=Quat.fromEuler(0,0,typing*(1.32*math.cos(t*22)+.57*math.sin(t*16)))
    actor.head.rotation=Quat.fromEuler(2.6*look,-16*glance-5*look+typing*1.6*math.sin(2*t),
                                       -9+look*7.5+impact*4+beat*2+.59*math.sin(t*3))
    actor.desk:setProperty("Light","intensity",.7+.38*look+1.97*impact+1.45*beat)
end

-- Seconds, metres, yaw, pitch, vertical field of view. The lens stays in
-- front of the display, rounds the near shoulder and rises clear of the head.
local rail={
    {0,106.97,10.39,-1.335,70,-5,.61},
    {2.95,106.959,10.392,-1.329,69,-5,.61},
    {3.5,106.926,10.405,-1.249,59,-6,.684},
    {4.1,106.644,10.519,-.975,18,-14,.83},
    {4.6,106.293,10.622,-.94,-31,-21,.895},
    {5.15,106.298,10.71,-1.15,-66,-27,.80},
    {5.55,106.55,10.701,-1.42,-80,-39,.70},
    {6.25,106.51,10.355,-1.52,-90,-20,1.17}
}
local function sample(i,u,j)
    local a,b=rail[i],rail[i+1]
    local l,r=rail[i-1],rail[i+2]
    local h=b[1]-a[1]
    -- Brake to a hold under the lettering, then pick up speed on the turn.
    local v=i>2 and (b[j]-l[j])*h/(b[1]-l[1]) or 0
    local w=i>1 and r and (r[j]-a[j])*h/(r[1]-a[1]) or 0
    return a[j]+u*((1-u)^2*v+u*((3-2*u)*(b[j]-a[j])+(u-1)*w))
end

local function camera(s,t)
    local i=1
    while i<#rail-1 and t>rail[i+1][1] do i=i+1 end
    local u=(t-rail[i][1])/(rail[i+1][1]-rail[i][1])
    s.cam.position=Vec3(sample(i,u,2),sample(i,u,3),sample(i,u,4))
    s.cam.rotation=Quat.fromEuler(sample(i,u,6),sample(i,u,5),0)
    s.gameObject:setProperty("Camera","verticalFov",sample(i,u,7))
end

-- The press moves with the portrait dolly. The two front faces settle
-- square to the lens so perspective doesn't pull the lettering off centre.
local function letters(s,obj,tr,t,delay,width,height,dir)
    local rise=ease((t-delay)/.27)
    local settle=ease((t-delay-.27)/.32)
    local exit=ease((t-3.04-.32*delay)/.43)
    obj.active=rise>0 and exit<1
    if not obj.active then return end
    local bank=1-rise-.035*(rise-settle)
    local size=width*(1-.17*bank)
    local y=height+dir*(.091*bank+.145*exit)
    tr.position=s.cam.position+s.cam.rotation*Vec3(0,y,-.28-.042*bank+.036*exit)
    tr.rotation=s.cam.rotation*Quat.fromEuler(dir*(74*bank-82*exit),-4*bank,0)
    tr.scale=Vec3(size,size,size)
end

function Chapter.start(s)
    s.actor=Chapter.actor(s.o)
    s.revealTime=0
    s.o.chapter.active=false
    s.o.draw.active=false
    s.chapterType=s.o.chapter:getTransform()
    s.drawType=s.o.draw:getTransform()
    camera(s,0)
    Chapter.perform(s.actor,0)
    rm.scene.setLensDefocus(0)
end

function Chapter.update(s,dt)
    local t=s.revealTime+dt
    local stop=rail[#rail][1]
    if t>.55 and (rm.input.wasKeyPressed("Enter") or rm.input.wasKeyPressed("Space")
                 or rm.input.wasGamepadPressed("South")) then t=stop end
    t=math.min(t,stop)
    s.revealTime=t
    camera(s,t)
    letters(s,s.o.chapter,s.chapterType,t,.015,.093,.047,1)
    letters(s,s.o.draw,s.drawType,t,.235,.252,0,-1)
    Chapter.perform(s.actor,t)
    -- The camera is now above his forehead, looking away from the model.
    -- Keep his hands on the keyboard while dropping into first person.
    if t>=5.55 then s.o.head.active=false end
    return t>=stop
end

return Chapter
