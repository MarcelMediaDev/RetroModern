-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Midnight.lua
--  Description: The page, the loft and connecting the test session.
-- =====================================================================================================================


local M={}
local pose,view,text,phase,save,incident
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function cue(o,key) rm.audio.play(o[key]) end
function M.bind(p,v,t,f,c,i) pose,view,text,phase,save,incident=p,v,t,f,c,i end
function M.begin(s,n)
    local o=s.objects
    s.midnight={time=0}
    phase(s,"midnight")
    rm.scene.clearFog()
    incident.preview(s,0)
    if n==332 then
        s.fade=1.72
        s:sound("thunder")
    else
        s.midnight.stage=n==334 and 2 or 1
        if n==333 and not s.preview then save(s,333,false) end
    end
end
local function loft(s,h,t,act)
    local o=s.objects
    local u=ease(t/8.15)
    o.opStreet.active=t<8.15
    o.iGlass.active=not o.opStreet.active
    o.opFlash.active=t<.35 or t>3.52 and t<3.68
    pose(o.opRain,-.12*(t%1),-2.71*(t%1),0)
    if t<8.15 then
        view(s,-7.81+6.44*u,6.6-4.63*u,-24+20.41*u,-11+9*u,196-11*u,4*sin(u*math.pi))
        text(s)
    elseif t<12.4 then
        local v=ease((t-8.15)/4.25)
        view(s,-1.39+.78*v,1.46+.14*v,-.39+.27*v,2,-132-18*v,-3+3*v)
        text(s,t>8.71 and "MARCEL" or nil,t>8.71 and "One more test. Then bed." or nil,"Enter   Skip")
    else
        local a=ease((t-12.4)/5)
        view(s,-1.57+1.57*a-.52*sin(a*math.pi),1.58+.244*a,2.66-1.98*a,-2+2*a,-29+29*a,1-a)
        text(s,nil,t<16 and "Five missed calls. All from the same minute." or nil,"Enter   Skip")
    end
    if act or t>=17.4 then
        o.opStreet.active=false
        o.iGlass.active=true
        h.stage,h.lock=1,true
        if not s.preview then save(s,333,false) end
        text(s)
    end
end
function M.update(s,dt,act,cancel)
    local h,o=s.midnight,s.objects
    h.time=h.time+dt
    o.iHead.active=not h.stage and h.time<16.13
    incident.preview(s,h.time)
    if not h.stage then
        loft(s,h,h.time,act)
        if not h.stage then return end
    end
    o.iHead.active=false
    o.bar0.active=false
    o.bar1.active=false
    text(s)
    view(s,0,1.824,.68,0)
    local m=rm.input.pointer()
    local f=math.tan(s.fov*.5)*1.238
    local x,y=.014,1.493
    if m and (m.x~=h.mx or m.y~=h.my) then
        h.mouse=true
        h.mx,h.my=m.x,m.y
    end
    if m and h.mouse then x,y=m.x*m.aspect*f,1.824+m.y*f end
    local down=m and m.down
    local click=down and not h.down and abs(x-.145)<.26 and abs(y-1.50)<.073
    h.down=down
    o.iArrow.active=not h.mouse
    pose(o.iArrow,.214,1.48,-.49)
    o.invite.active=h.stage==1
    o.runBuild.active=h.stage==2
    for i=1,5 do
        o["opAvatar"..i].active=h.stage==2
        o["iCall"..i].active=h.stage==2
    end
    if not (act or click) or h.lock then h.lock=nil return end
    if h.stage==1 then
        h.stage=2
        cue(o,"iChatter")
        if not s.preview then save(s,334,false) end
    else
        o.invite.active=false
        o.runBuild.active=false
        o.iArrow.active=true
        o.iHead.active=true
        s.midnight=nil
        phase(s,"incident")
        incident.start(s,false)
        if not s.preview then save(s,0,false) end
    end
end
return M
