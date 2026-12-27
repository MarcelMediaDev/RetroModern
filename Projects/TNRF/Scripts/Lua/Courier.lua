-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Courier.lua
--  Description: Shared courier rig, stardust trail and Worcester flight paths.
-- =====================================================================================================================

local Courier={}
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end
-- Worcester rail seconds and world metres. A gap means the courier has flown
-- out of shot. No live camera or lens offsets drive the centre of the body.
local flights={
    -- Skim the Severn, then climb over the lettering towards the crossing tower.
    {{6,-164,6.1,244},{7.32,-158.2,4.6,240},{8.31,-150.4,7.2,232},
     {9.84,-138.4,10.9,216},{11,-122.1,15.7,193},{12.77,-90,27,144},
     {14.45,-42,43.5,67},{15,-24,51,38.4}},
    -- Ignite the station credit from left to right, then duck below Starring.
    {{16,-4.51,10.3,40},{16.9,-4.14,4.79,37.4},{17.98,2.3,4.8,37.4},{18.67,4.7,5.1,36.1},
     {19.5,3.15,3.3,31.3},{20.84,-1,3,24},{22.47,-3.27,4.3,20}},
    -- Bank towards the train. Drop under the arch before the camera.
    {{27.41,.1,5.58,12.4},{28.69,-1.1,7.1,9.1},{29.38,.36,6.42,7.49},
     {29.98,1.51,4.04,6.54},{30.62,2.35,3.46,3.7},{31.61,2.97,3.3,1.33}},
    {{34.1,2,2.53,-11},{35.75,.41,3.36,-19},{37.6,-1.23,4.11,-23.21},
     {38.6,-1.1,4.02,-24},{39.62,-.04,3.56,-25.22},{40.9,1.38,4.02,-25.92}},
    -- Curve past the inn, then leave the name clear.
    {{42,-1.74,2.6,7.65},{43.74,-1.66,4.14,5.04},{45.7,2.77,4.74,3.67},
     {46.46,3.12,4.29,4.19},{47.81,1.08,3.37,4.57},{49.5,-1.93,5,3.34}},
    {{54.15,1,2.45,16},{55.6,2.17,2.51,12.4},{57,4.17,3.13,5.21},
     {58.71,6.5,3.21,.81},{60.15,6.34,2.62,-1.12},{61.88,4.7,2.15,-2.43},{63.4,5.26,2.45,-1.74}},
    -- Rise from the water, then circle back along the quay.
    {{67,-14,1.41,30.3},{68.4,-11.4,1.83,27.97},{70.1,-5.7,3.22,21.32},
     {71.93,-.45,3.63,17.43},{73.9,-.73,2.71,15.16},{75.46,-.94,2.12,14.28},{77.6,.06,2.77,14.51}},
    -- Clear the end wall before turning along Sherriff Street. Brake at the
    -- glazing, hover, then collapse to a spark outside the lower pane.
    {{89.02,89.4,3,-5.5},{90.34,92.85,5.02,.94},{91.32,96,7.26,5.9},
     {92.7,102.32,9.94,8.29},{94.13,106.35,9.42,6.04},{95.7,106.53,11.06,2.89},
     {97.39,105.97,10.61,1.21},{98.8,106.19,10.38,.73},{99.92,106.14,10.41,.67},{100.8,106.18,10.43,.34}}
}
local sizes={.38,.267,.226,.158,.197,.193,.159,.209}

local function sample(path,i,k,u)
    local a,b=path[i],path[i+1]
    local l,r=path[math.max(1,i-1)],path[math.min(#path,i+2)]
    local h=b[1]-a[1]
    local m=(b[k]-l[k])*h/(b[1]-l[1])
    local n=(r[k]-a[k])*h/(r[1]-a[1])
    return a[k]+u*((1-u)^2*m+u*((3-2*u)*(b[k]-a[k])+(u-1)*n))
end

local function route(s,t)
    local path=flights[s.flight]
    while path and t>path[#path][1] do
        s.flight,s.leg=s.flight+1,1
        path=flights[s.flight]
    end
    if not path or t<path[1][1] then return end
    while s.leg<#path-1 and t>=path[s.leg+1][1] do s.leg=s.leg+1 end
    local i=s.leg
    local u=(t-path[i][1])/(path[i+1][1]-path[i][1])
    local x,y,z=sample(path,i,2,u),sample(path,i,3,u),sample(path,i,4,u)
    local dx=(sample(path,i,2,u+.01)-sample(path,i,2,u-.01))*50
    local scale=sizes[s.flight]*(1-.41*ease((t-94)/3))*(1-ease((t-99.94)/.86))
    if s.flight==1 then scale=scale*(1-ease((t-14.1)/.9)) end
    return Vec3(x,y+.37*scale*sin(4*t),z),scale,21*dx/(2+abs(dx))
end


function Courier.start(o)
    local s={o=o,trail={},flight=1,leg=1}
    for _,k in ipairs({"cherub","halo","wingL","wingR","finL","finR"}) do
        s[k]=o[k]:getTransform()
    end
    for i=1,10 do
        local star=o["tail"..(i-1)]
        s.trail[i]={obj=star,tr=star:getTransform()}
    end
    return s
end

function Courier.fly(s,t,dt,rotation)
    local pos,scale,turn=route(s,t)
    Courier.pose(s,t+110,dt,rotation,false,pos,scale,turn)
end

function Courier.pose(s,elapsed,dt,rotation,inside,pos,scale,turn)
    local o=s.o
    local active=pos~=nil
    o.cherub.active=active
    o.halo.active=active
    if not active then
        if s.last then
            for _,p in ipairs(s.trail) do p.obj.active=false end
            s.last=nil
        end
        return
    end
    scale=math.max(.001,scale)
    local phase=elapsed*19+1.74*sin(elapsed*2.9)
    local flap=sin(phase)
    local beat=sin(phase-.91)
    local roll=inside and 360*ease((elapsed-113.4)/2.42) or 0
    local body=rotation*Quat.fromEuler(4*sin(elapsed*2.4),turn,-turn*.7+roll+sin(elapsed*3)*4)
    s.cherub.position=pos
    s.cherub.rotation=body
    s.cherub.scale=Vec3(scale,scale,scale)
    s.wingL.rotation=Quat.fromEuler(0,-21-20*flap,-17*flap)
    s.wingR.rotation=Quat.fromEuler(0,21+20*flap,17*flap)
    s.finL.rotation=Quat.fromEuler(0,-19-17*beat,16*beat)
    s.finR.rotation=Quat.fromEuler(0,19+17*beat,-16*beat)
    s.halo.position=pos
    s.halo.rotation=rotation*Quat.fromEuler(0,0,elapsed*62)
    local glow=scale*(1+.047*sin(elapsed*9))
    s.halo.scale=Vec3(glow,glow,glow)
    -- Discard history at the dispatch, between passes and on long seeks.
    local reset=not s.last or dt>.12 or s.last~=s.flight or s.inside~=inside
    local follow=1-math.exp(-dt*21)
    local target=pos
    for i,p in ipairs(s.trail) do
        p.pos=reset and pos or p.pos+(target-p.pos)*follow
        target=p.pos
        local r=(.41-.025*i)*scale*(.81+.18*sin(15*elapsed+i))
        p.tr.position=p.pos+rotation*Vec3(1.24*r*cos(3*i+elapsed),1.24*r*sin(4*i+elapsed*3),-scale*.44)
        p.tr.scale=Vec3(r,r*1.2,r)
        p.tr.rotation=rotation*Quat.fromEuler(0,0,117*elapsed+23*i)
        p.obj.active=true
    end
    s.last,s.inside=s.flight,inside
end

return Courier
