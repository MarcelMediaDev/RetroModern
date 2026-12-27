-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/LaunchRig.lua
--  Description: Drive the airlock, launcher, prize dial and three rocket pointers on the show clock.
-- =====================================================================================================================

local BlastOff=require("BlastOff")
local Audio=require("ShowAudio")
local ids=require("BlastRefs")
local sounds=require("BlastSounds")
local travel=BlastOff.travel
local Rig={offset=80,home=36.70+2*travel}
-- One camera track in studio coordinates. Columns are seconds, XYZ in
-- metres, pitch, yaw, vertical FOV (radians), local bank and pointer weight.
-- Delay the approved wheel flight by one crossing. The walk back adds
-- the same time again before the final studio marks.
local press,reveal=BlastOff.press,BlastOff.reveal
local flight={
    {0,           .2084, 2.674,1.752, -6,     7,   .3926991,0,0},
    {.38,         .2084, 2.674,1.752, -6,     7,   .3926991,0,0},
    {1.48,       -.24,   1.71, 3.82,  -8,     1,   .907,  0,0},
    {2.38,       -.65,   1.49, 3.65, -10,   -19,   .984,  1,0},
    {3.48,       -.83,   1.29, 2.32,  -7,   -68,  1.038,  2,0},
    {4.35,       -.16,   1.27, 1.67,  -5,   -90,  1.018,  0,0},
    {5.42,        1.30,  1.33, 1.67,  -6,   -90,  1.032,  0,0},
    {BlastOff.enter,3.22,1.37, 1.67,  -7,   -90,  1.076,  0,0},
    {7.87,        3.80,  1.33, 1.44,  -6,   -95,   .969, -1,0},
    {9.53,        5.42,  1.69,  .84,  -9,  -102,   .998, -2,0},
    {11.12,       7.21,  1.81, 1.14,  -9,   -97,   .918, -1,0},
    -- Rise over the rails and descend to her countdown.
    {7.12+travel,       8.10,  1.52, 1.06,   0,   -93,   .805,  0,0},
    {7.87+travel,      -1.10,  6.09,-1.30,   8,  -101,   .966, -3,0},
    {8.95+travel,     -17.20, 13.75,  .54,   1,   -92,   .975, -1,0},
    {10.5+travel,     -19.00,    14.42, 1.56,   0,   -90,   .930,  0,0},
    {11.95+travel,    -17.60, 13.95, 2.58,   1,   -88,   .964,  1,0},
    {13.10+travel,     -0.25,  5.45, 3.02,  -3,   -82,   .906,  2,0},
    {13.90+travel,      8.47,  1.53, 1.44,  -8,   -88,   .868,  0,0},
    {14.40+travel,      9.35,  1.30, 1.35,  -7,   -87,   .805,  0,0},
    {press-.28,        10.34,  1.39, 1.85, -16,   -77,   .580,  0,0},
    {press+.23,        10.34,  1.39, 1.85, -16,   -77,   .580,  0,0},
    -- A climbing S past the rim. Cross in front of the hub, bank out
    -- towards the other side and finish level on the selected pointer.
    {16.11+travel,      8.61,  1.56, 2.07,  -4,   -78,   .863,  1,0},
    {16.96+travel,     -0.40,  5.16, 6.83,  13,   -74,   .960,  4,0},
    {17.95+travel,     -2.80, 12.72, 9.38,   7,   -71,   .828,  1,0},
    {19.20+travel,      2.65, 16.40, 1.76,   3,   -90,   .882, -4,0},
    {20.47+travel,     -1.45, 21.32,-4.09,   5,  -106,   .821, -2,0},
    {21.80+travel,     -4.28, 25.03, 1.56,   0,   -90,   .750,  0,1},
    {reveal-.50,       -3.50, 25.36, 1.56,   0,   -90,   .714,  0,1},
    {reveal+.95,       -3.50, 25.36, 1.56,   0,   -90,   .714,  0,1},
    -- Follow the shower down and track backwards through the airlock.
    {25.25+travel,     -8.18, 18.11, 5.26,  -2,   -82,   .926,  3,0},
    {26.10+travel,     -0.45,  5.65, 3.73,  -4,   -81,   .879,  2,0},
    {26.88+travel,      8.04,  1.68, 1.33,  -2,   -85,   .659,  0,0},
    {28.12+travel,      7.67,  1.58, 1.61,  -9,   -86,   .922,  0,0},
    {29.67+travel,      6.01,  1.41, 2.23,  -9,   -77,   .932,  1,0},
    {31.28+travel,      4.36,  1.72, 1.88, -10,   -86,  1.009,  1,0},
    {BlastOff.door,     3.22,  1.42, 1.67,  -9,   -90,  1.087,  0,0},
    {27.82+2*travel,   2.12,  1.37, 1.67,  -9,   -90,  1.022,  0,0},
    {29.25+2*travel,       -.59,  1.24, 1.70,  -3,   -89,   .982,  0,0},
    {30.27+2*travel,       -.84,  1.33, 2.41,  -5,   -68,  1.012, -1,0},
    {31.58+2*travel,       -.56,  1.58, 3.76, -10,   -24,  1.017,  0,0},
    {32.94+2*travel,       -.24,  1.66, 3.825,-10,     0,   .956,  0,0},
    {Rig.home,    -.24,  1.66, 3.825, -5.8,   0,   .804,  0,0},
}

-- Monotone Hermite tangents keep velocity continuous through waypoints
-- without overshooting the doorway, a lens stop or a deliberate hold.
local slopes={}
for i,b in ipairs(flight) do
    local a,c=flight[i-1],flight[i+1]
    slopes[i]={}
    for k=2,9 do
        local left=a and (b[k]-a[k])/(b[1]-a[1]) or 0
        local right=c and (c[k]-b[k])/(c[1]-b[1]) or 0
        slopes[i][k]=left*right>0 and 2*left*right/(left+right) or 0
    end
end

local function projected(t)
    return t>=BlastOff.enter and t<BlastOff.door
end

local function sample(i,k,h,u)
    local a,b=flight[i][k],flight[i+1][k]
    local v=1-u
    return a+(b-a)*u*u*(3-2*u)+h*u*v*(v*slopes[i][k]-u*slopes[i+1][k])
end

function Rig.fly(camera,obj,p)
    -- Sample by absolute show time so a reload, a rehearsal override or
    -- a long frame can rejoin the same flight without a catch-up pan.
    local i,t=1,p.elapsed
    while i<#flight-1 and t>flight[i+1][1] do i=i+1 end
    local h=flight[i+1][1]-flight[i][1]
    local u=math.min(1,(t-flight[i][1])/h)
    local x=sample(i,2,h,u)+(projected(t) and Rig.offset or 0)
    local z=sample(i,4,h,u)+((p.pick or 2)-2)*1.33*sample(i,9,h,u)
    camera.position=Vec3(x,sample(i,3,h,u),z)
    camera.rotation=Quat.fromEuler(sample(i,5,h,u),sample(i,6,h,u),0)*Quat.fromEuler(0,0,sample(i,8,h,u))
    obj:setProperty("Camera","verticalFov",sample(i,7,h,u))
end

-- The airlock opens directly onto the walkway. Translate the whole set
-- together when the camera clears the sill so the flight can pass through
-- the former studio volume. All distances before projection are in metres.
local function activate(part,on)
    if part.on~=on then part.obj.active=on part.on=on end
end

local function frame(part,x,y,z,scale)
    part.tr.position=Vec3(x,y,z)
    part.tr.scale=Vec3(scale,scale,scale)
end

local function place(r,visible,show)
    if visible==r.visible and show==r.show then return end
    r.visible,r.show,r.clock=visible,show,nil
    local x=show and Rig.offset or 0
    activate(r.Cove,false)
    activate(r.Button,visible)
    for _,part in ipairs(r.static) do
        activate(part,visible)
        part.tr.position=Vec3(x,0,0)
    end
    for _,part in ipairs(r.stage) do
        activate(part,visible)
        frame(part,x+14.8,15.2,1.56,11)
    end
    frame(r.Station,x+6,0,0,1)
    frame(r.BlastSky,x+18.30,14.95,1.56,1)
    for i=1,3 do
        frame(r.chase[i],x+14.8,15.2,1.56,11)
        frame(r.burn[i],x+14.8,15.2,1.56,11)
        r.guide[i].tr.position=Vec3(x,0,0)
        if not visible then
            activate(r.guide[i],false)
            activate(r.burn[i],false)
            activate(r.chase[i],false)
        end
    end
    for _,part in ipairs(r.fleet) do activate(part,visible) end
end

local function traffic(r,t,x)
    -- The outer flight lanes stay clear of the crown and the launch pad.
    -- Keep the ships outside the dial's silhouette even on the bank.
    local sin,cos=math.sin,math.cos
    local a=(t-BlastOff.open)*.26
    for i=1,2 do
        local side=2*i-3
        local ship=r.fleet[i]
        local u=a+i*1.84
        frame(ship,x+8+3*cos(u),16.4+3.4*sin(u),1.56+side*(18.9+3.9*cos(u)),1.21)
        ship.tr.rotation=Quat.fromEuler(-26*cos(u),side*76*sin(u),12*sin(2*u))
        local satellite=r.fleet[i+2]
        frame(satellite,x+10.6+2*sin(u),25.9+1.8*cos(u),1.56+side*(14.1+2.3*sin(u)),.96)
        satellite.tr.rotation=Quat.fromEuler(16*side,10+31*sin(u),t*8+50*i)
    end
    for i=1,6 do
        local rock=r.fleet[4+i]
        local u=a*.52+2.34*i
        local z=(i%2==0 and 1 or -1)*(12+i*1.5+2.8*sin(u))
        frame(rock,x+4+2*sin(u),1.1+(i%3)*3.9+1.3*cos(u),1.56+z,.43+.13*(i%3))
        rock.tr.rotation=Quat.fromEuler(i*70+t*6,i*36-t*8,13*i+t*3)
    end
    for i=1,5 do
        local star=r.fleet[10+i]
        local progress=((t+i*2.71)%8.8)/1.77
        activate(star,progress<1)
        if progress<1 then
            local k=math.min(1,progress*7,(1-progress)*7)
            frame(star,x+17.3,32-(i%3)*4-8*progress,1.56-27+54*progress,.86*k)
            star.tr.rotation=Quat.fromEuler(8.4,0,0)
        end
    end
end

function Rig.bind()
    local rig={chase={},burn={},foil={}}
    for key,id in pairs(ids) do
        if not key:match("^Choice") and not key:match("^Label") and not key:match("^Halo") then
            local obj=assert(rm.scene.findByGuid(id),"Missing Blast Off part "..key)
            rig[key]={obj=obj,tr=obj:getTransform()}
        end
    end
    rig.stage={rig.BlastOrbit,rig.BlastDial,rig.BlastHub}
    for i=1,3 do
        rig.stage[3+i]=rig["BlastRocket"..(i-1)]
        rig.chase[i],rig.burn[i]=rig["BlastChase"..(i-1)],rig["BlastBurn"..(i-1)]
    end
    for i=1,14 do rig.foil[i]=rig["Foil"..(i-1)] end
    rig.static={rig.Station,rig.BlastSky,rig.Gangway,rig.Crystal,rig.Podium}
    rig.guide={rig.Guide0,rig.Guide1,rig.Guide2}
    rig.fleet={rig.Comet0,rig.Comet1,rig.Relay0,rig.Relay1}
    for i=1,6 do rig.fleet[4+i]=rig["Basalt"..(i-1)] end
    for i=1,5 do rig.fleet[10+i]=rig["Streak"..(i-1)] end
    for key,id in pairs(sounds) do
        rig[key]=assert(rm.scene.findByGuid(id),"Missing launch cue "..key)
    end
    return rig
end

-- The two cannons fire outside the three prize readers. A few showers
-- of curling foil leave under gravity as the camera descends to the host.
local function salute(r,p,t)
    local age=t-BlastOff.reveal
    local active=p and p.landed and age>=0 and age<1.66 or false
    if not active and r.firing==false then return end
    r.firing=active
    for i,part in ipairs(r.foil) do
        local side=i%2==0 and 1 or -1
        local j=math.floor((i-1)*.5)
        local v=age-.084*j-(side==1 and .029 or 0)
        activate(part,active and v>=0 and v<1.54)
        if part.on then
            local z=1.56+(p.pick-2)*1.33+side*(7.2+((i*5)%11-5)*.52*v)
            local y=19.46+v*(13.4+((i*3)%8)*.94-11.3*v)
            local k=math.min(1,v*3.5,(1.54-v)*3)*(1+.45*v)
            part.tr.position=Vec3(Rig.offset+10-.41*v,y,z)
            part.tr.rotation=Quat.fromEuler(side*v*117+i*48,112*i+v*93,129*i-v*80)
            part.tr.scale=Vec3(k,k,k)
        end
    end
end

-- Camera 7 can inspect the deck between rounds without starting a draw.
local idle={angle=0,landed=false}
function Rig.pose(r,p,host,live,inspection)
    local t=p and p.kind=="blast" and p.elapsed or 0
    local open=BlastOff.doors(t)
    if open~=r.open then
        r.open=open
        local front,back=Vec3(0,0,.83*open),Vec3(0,0,-.83*open)
        r.Front.tr.position,r.FrontPrint.tr.position=front,front
        r.Back.tr.position,r.BackPrint.tr.position=back,back
    end
    local down=BlastOff.button(t)
    local show=live and projected(t) or false
    if down~=r.down or r.show~=show then
        r.down=down
        r.Button.tr.position=Vec3(6+(show and Rig.offset or 0),-.042*down,0)
    end
    if show then
        -- Apply only after the foot, palm and gaze solves in studio space.
        local base=host.Base.position
        host.Base.position=Vec3(base.x+Rig.offset,base.y,base.z)
    end
    local visible=t>=3.22 and t<BlastOff.exit+travel+4.81
    if inspection and not visible then
        visible=true
        p=idle
    end
    place(r,visible,show)
    if not visible then salute(r,nil,0) return end
    if r.angle~=p.angle then
        r.angle=p.angle
        r.BlastDial.tr.rotation=Quat.fromEuler(p.angle%360,0,0)
    end
    local clock=math.floor(t*60)
    if clock==r.clock and r.pick==p.pick then return end
    r.clock,r.pick=clock,p.pick
    traffic(r,t,show and Rig.offset or 0)
    local direction=t<BlastOff.exit and 1 or -1
    local phase=math.floor(t*5.6)*direction
    for i=1,3 do activate(r.guide[i],(phase-i+1)%3==0) end
    salute(r,p,t)
    local firing=t-BlastOff.press
    local step=math.floor(t*6+p.angle/30)
    local flare=math.max(0,1-math.abs(firing-.16)/.54)
    for i=1,3 do
        local selected=p.pick==i
        local burn=r.burn[i]
        activate(r.chase[i],(step+i)%3==0 or p.landed and (t-BlastOff.reveal)<1.9 or flare>.5)
        activate(burn,selected or not p.pick and (math.floor(t*2)+i)%3==0 or flare>.53)
        if burn.on then
            -- Keep the lit rails registered with the sector while the lamp pulses.
            local k=11*(1+.002*math.sin(22*t+i)+.004*flare)
            burn.tr.scale=Vec3(11,k,k)
        end
    end
end

-- Crossfade from the launch into the air passing over the dial. Read
-- phase from the wheel so a late frame or reload can catch up.
function Rig.sound(s,p,before,crossed)
    local t=p.elapsed
    local refs=s.refs
    local motor=refs.audio.fx.orbit
    local rig=refs.launch
    local start,stop=press+1.25,reveal-.46
    local firing=t>=start and t<stop
    if firing then
        local pace=math.floor(48*p.speed)
        local level=math.floor(28*math.min(1,(t-start)*.6,(stop-t)*1.9))
        if rig.level~=level or not rig.run then
            rig.level=level
            motor:setProperty("AudioSource","volume",level*.025)
        end
        if rig.pace~=pace or not rig.run then
            rig.pace=pace
            motor:setProperty("AudioSource","pitch",.76+.009*pace)
        end
        if not rig.run then rm.audio.play(motor) end
    elseif rig.run or (before>=start and before<stop) then
        rm.audio.stop(motor)
    end
    rig.run=firing
    -- Don't start a three-second countdown late after a hitch.
    before=math.max(before,t-.25)
    local exit=BlastOff.exit+travel
    if before<reveal and t>=reveal then
        rm.audio.play(rig.Burst)
    elseif before<press and t>=press then
        rm.audio.play(rig.Ignition)
    elseif before<BlastOff.lock and t>=BlastOff.lock then
        Audio.fx(s,"countdown",.88)
    elseif before<BlastOff.open+.30 and t>=BlastOff.open then
        -- Pan the three pointer tones across the selection fan.
        local n=t>=BlastOff.open+.30 and 3 or t>=BlastOff.open+.15 and 2 or 1
        if before<BlastOff.open+(n-1)*.15 then Audio.fx(s,"pointer"..n,.73) end
    elseif (before<3.45 and t>=3.45) or (before<BlastOff.enter and t>=BlastOff.enter) or
           (before<exit and t>=exit) or (before<exit+3.88 and t>=exit+3.88) then
        rm.audio.play(rig.Airlock)
    elseif p.crossed>crossed and p.speed<.035 and t>press+1 then
        -- Only resolve the selected beacon as the last sectors pass.
        Audio.fx(s,"pointer"..p.pick,.52,.92)
    end
end

function Rig.stop(r)
    Rig.pose(r,nil)
    for key in pairs(sounds) do rm.audio.stop(r[key]) end
end

return Rig
