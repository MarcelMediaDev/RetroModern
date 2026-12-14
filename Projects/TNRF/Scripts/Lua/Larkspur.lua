-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Larkspur.lua
--  Description: Larkspur Downs, the courier, Winding Beck and the orchard.
-- =====================================================================================================================

local L={}
local pose,view,text,phase,checkpoint,move,music,enter
function L.bind(p,v,t,f,c,m,b,e)
    pose,view,text,phase,checkpoint,move,music,enter=p,v,t,f,c,m,b,e
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.downs.shot=key
    phase(s,"downsShot")
end
local function keep(s,n)
    s.downs.stage=math.floor(n)
    checkpoint(s,math.floor(n),false)
end
local function stand(s,x,z)
    local o=s.objects
    s.x,s.z,s.yaw=x,z,180
    s.walk,s.wave,s.cool,s.roll,s.swing,s.stun,s.inv=0,0,0,0,0,0,0
    pose(o.hero,x,.058,z,0,180)
    pose(o.shade,x,.057,z)
    pose(o.leg1,-.121,.957,0)
    pose(o.leg3,.121,.957,0)
    pose(o.arm1,-.297,1.49,0)
    pose(o.arm3,.297,1.49,0)
end

local function play(s)
    phase(s,"downsWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end

function L.clear(s)
    s.objects.lark.active=false
    s.downs=nil
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function size(o,v) o:getTransform().scale=Vec3(v,v,v) end



function L.ground(x,z)
    return 10*ease((z-52)/35)+7*ease((-z-40)/36)+4*ease((abs(x)-31)/12)+1.2*ease((z-104)/8)
end
local ground=L.ground
local function spot(s,x,z)
    stand(s,x,z)
    pose(s.objects.hero,x,.069+ground(x,z),z,0,180)
    pose(s.objects.shade,x,.061+ground(x,z),z)
    s.downs.pan,s.downs.target,s.downs.pitch,s.downs.cy=0,0,0,nil
end
local nests={{-24,-26},{0,-8},{24,-26}}
local function has(h,i)
    return math.floor(h.mask/2^i)%2==1
end
local function count(h)
    return (has(h,0) and 1 or 0)+(has(h,1) and 1 or 0)+(has(h,2) and 1 or 0)
end
local function bird(s,x,y,z,yaw,fly)
    local o,t=s.objects,s.time
    local beat=sin(t*(fly and 17 or 4))
    size(o.lRook,.56)
    size(o.lLetter,.64)
    pose(o.lRook,x,y+.069*beat,z,0,yaw,6*sin(t*3))
    for i=0,1 do
        local side=i==0 and -1 or 1
        pose(o["lWing"..i],side*.39,.61,0,0,0,side*(fly and 48*beat or -41+7*beat))
    end
    pose(o.lFeet,0,.056,.016,fly and -38 or 0)
    pose(o.lLetter,x,y+.37+.069*beat,z+.42,0,0,-7+6*sin(t*3))
end

-- The post offices keep separate seals. Pipit's first flight stays above the beck.
local gates={{0,9},{-3,9},{-3,6},{0,6},{4,8},{1,10},{-3,7},{-5,5},{0,6},{4,8},{2,11},{0,13}}
local tunes={{1,2,4},{4,3,2,3,1},{1,3,4,2,3,2,1}}
local directions={"Left","Up","Down","Right"}
local function flightReset(h)
    local p=gates[math.max(1,h.gate-1)]
    h.fx,h.fy,h.fz,h.bank=p[1],p[2],70-10*h.gate,0
end
local function showPost(s)
    local h,o,t=s.downs,s.objects,s.time
    local flight=h.shot=="air"
    o.opPost.active=h.stage>=161 and h.stage<163
    if not h.post then
        o.opAirMark.active=false
        o.opChimeMark.active=false
        o.opBurst.active=false
        for i=0,11 do o["opLoop"..i].active=false end
        for i=0,3 do
            pose(o["opBell"..i],(i-1.5)*.97,4.01,0)
            o["opBell"..i.."Light"].active=false
        end
        return
    end
    o.opAirMark.active=h.post~=336 and not flight
    o.opChimeMark.active=h.post~=337 and not flight and h.shot~="tune"
    pose(o.opAirMark,0,7.2+.36*sin(t*3),0,0,t*71)
    pose(o.opChimeMark,0,7.2+.36*cos(t*3),0,0,t*71)
    for i=1,4 do
        local x=(i-2.5)*.97
        local a=h.ring==i and math.max(0,h.untilTime-t) or 0
        pose(o["opBell"..(i-1)],x,4.01,0,0,0,33*a*sin(24*a))
        local light=o["opBell"..(i-1).."Light"]
        light.active=a>0
        pose(light,x,2.88,.36,0,0,t*83)
    end
    for i,p in ipairs(gates) do
        local hoop=o["opLoop"..(i-1)]
        hoop.active=flight and h.flying==true and i>=h.gate and i<h.gate+4
        if hoop.active then pose(hoop,p[1],p[2],60-i*10,0,0,t*27) end
    end
    o.opBurst.active=flight and h.burst~=nil and t-h.burst<.52
    if o.opBurst.active then
        pose(o.opBurst,h.bx,h.by,h.bz,0,0,t*47)
        size(o.opBurst,1+(t-h.burst)*8)
    end
end
local function postWalk(s,act)
    local h=s.downs
    local air=h.post~=336 and near(s,-20,45,5.2)
    local tune=h.post~=337 and near(s,20,45,5.2)
    local line=h.post==335 and "Get both seals. West: Air Mail. East: Bells."
        or h.post==336 and "East to the bells for the last seal." or "West to Air Mail for the last seal."
    if air or tune then
        line=air and "E / A   Fly the post run with Pipit" or "E / A   Answer the bell keeper"
        if act then
            h.map=false
            h.gate=h.gate or 1
            h.round=h.round or 1
            h.listen,h.answer,h.note,h.ring,h.burst=-.6,1,nil,nil,nil
            flightReset(h)
            spot(s,air and -20 or 20,48)
            shoot(s,air and "air" or "tune")
            cue(s,"lSound0")
        end
    end
    text(s,nil,line,"TAB / Y   Map     SHIFT / B   Roll","THE ROYAL POST")
end
local function seal(s,n)
    local h=s.downs
    h.post=h.post==335 and n or nil
    checkpoint(s,h.post or 161,false)
    h.seal=n
    cue(s,"qYes")
    shoot(s,"seal")
end
local function held(k,a,b)
    return (rm.input.isKeyDown(k) or rm.input.isKeyDown(a) or rm.input.isGamepadDown(b)) and 1 or 0
end
local function airRun(s,dt,act,cancel)
    local h,o=s.downs,s.objects
    if cancel then h.flying=false h.shot=nil play(s) return end
    if not h.flying then
        view(s,-21.28,2.54,49.96,-4,-14)
        bird(s,-20,1.81,45.88,0,true)
        text(s,"AIR MAIL",h.miss and "Caught a crosswind. Try that hoop again." or "PIPIT   You steer. I'll flap.",
            "W / S   Rise / dive    A / D   Bank    ENTER   Fly")
        if act then h.flying=true h.miss=nil end
        return
    end
    local ax,az=rm.input.leftStick()
    local dx=held("D","Right","DpadRight")-held("A","Left","DpadLeft")
    local dy=held("W","Up","DpadUp")-held("S","Down","DpadDown")
    if abs(ax)>.18 then dx=ax end
    if abs(az)>.18 then dy=-az end
    h.bank=h.bank+(dx-h.bank)*math.min(1,dt*7)
    h.fx=math.max(-8,math.min(8,h.fx+4*dx*dt))
    h.fy=math.max(4,math.min(16,h.fy+4*dy*dt))
    h.fz=h.fz-5*dt
    local x,y,z=h.fx,h.fy,h.fz
    local p=gates[h.gate]
    o.lLetter.active=false
    bird(s,x,y-.36,z,180,true)
    o.lRook:getTransform().rotation=Quat.fromEuler(12*dy,180,28*h.bank)
    view(s,x*.91,y+.74,z+4.28,-6,0,-3*h.bank)
    local rx,ry=p[1]-x,p[2]-y
    local aim=abs(rx)>.85 and (rx<0 and "LEFT " or "RIGHT ") or ""
    aim=aim..(abs(ry)>.85 and (ry>0 and "UP" or "DOWN") or "")
    text(s,nil,aim=="" and "Hold steady" or aim,"W / S   Rise / dive    A / D   Bank    B   Land","AIR MAIL   "..h.gate.." / "..#gates)
    if z<=60-h.gate*10+.001 then
        if rx*rx+ry*ry>3.24 then
            h.miss,h.flying=true,false
            cue(s,"lSound6")
            flightReset(h)
        elseif h.gate==#gates then
            h.flying=false
            seal(s,336)
        else
            h.burst,h.bx,h.by,h.bz=s.time,x,y,z
            cue(s,"phNote"..(h.gate%5))
            h.gate=h.gate+1
        end
    end
end

local function peal(s,i)
    local h=s.downs
    h.ring,h.untilTime=i,s.time+.53
    cue(s,"phNote"..(i-1))
end
local function bells(s,dt,act,cancel)
    local h=s.downs
    if cancel then h.shot=nil play(s) return end
    local seq=tunes[h.round]
    local title="THE BELL KEEPER   "..h.round.." / 3"
    view(s,20,3.06,49.16,-3)
    bird(s,17.96,1.55,46.21,34,false)
    if act then h.listen,h.answer,h.note=-.55,1,nil end
    if h.listen<#seq then
        local old=math.floor(h.listen)
        h.listen=h.listen+dt/.79
        local i=math.floor(h.listen)
        if i>old and i>=0 and i<#seq then peal(s,seq[i+1]) end
        text(s,nil,i<0 and (h.note or "Listen for the postman's call.") or directions[seq[math.min(#seq,i+1)]],
            "Listen, then answer with the arrows.",title)
    else
        local prompt="Your turn   "..h.answer.." / "..#seq
        text(s,nil,prompt,"Arrows / D-pad    E   Repeat    B   Leave",title)
        for i,k in ipairs({"A","W","S","D"}) do
            if rm.input.wasKeyPressed(k) or rm.input.wasKeyPressed(directions[i]) or rm.input.wasGamepadPressed("Dpad"..directions[i]) then
                peal(s,i)
                if seq[h.answer]~=i then
                    h.listen,h.answer,h.note=-1.6,1,"Nearly! Listen once more."
                elseif h.answer==#seq then
                    if h.round==#tunes then seal(s,337)
                    else h.round,h.answer,h.listen,h.note=h.round+1,1,-1.55,"That's it! Here's the next one." end
                else h.answer=h.answer+1 end
                break
            end
        end
    end
end
local function reveal(s,t,act)
    local h=s.downs
    local x=h.seal==336 and -20 or 20
    bird(s,x,1.8+.38*sin(t*2),46,14*sin(t*4),true)
    view(s,x+1.03,2.32,48.32,-4,24,4*sin(t*1.2))
    text(s,"PIPIT",not h.post and "We're cleared for the crossing!\nTake the ferry or wind the mill."
        or h.seal==336 and "Airworthy! Now for the bells.\nThey rang like that when you fell."
        or "That's the tune the sky made when it split.\nCan you fly the post run too?", "ENTER / A   Continue")
    if act or t>5.4 then
        h.shot=nil
        if not h.post then spot(s,0,62) end
        play(s)
    end
end
local function world(s)
    showPost(s)
    local o,h,t=s.objects,s.downs,s.time
    local n=h.stage
    pose(o.lHorizon,s.x,1,s.z)
    pose(o.lSun,s.x,2,s.z)
    pose(o.lGrass,.061*sin(t*2.79),0,.018*cos(t*3))
    o.opReeds0.active=s.z>43
    o.opReeds1.active=s.z>12 and s.z<97
    o.opReeds2.active=s.z<58 and s.z> -51
    o.opReeds3.active=s.z<21
    pose(o.lBreeze,s.x+4.21*sin(t*.72),ground(s.x,s.z),s.z-6+1.66*sin(t*.34))
    pose(o.lPollen,1.71*cos(t*.53),.34*sin(t*1.53),2.38*sin(t*.79))
    pose(o.lBrook,1.52*sin(t*.91),.004*sin(t*4),0)
    pose(o.lFall,.117*cos(t*3),.146*sin(t*5),0)
    pose(o.lSails,-39,10.86,45.12,0,0,h.mill and t*31 or -11)
    pose(o.lSpan,-28,h.mill and 0 or -4,26)
    pose(o.lFerry,28,.03+.036*sin(t*3),h.barge,0,0,1.21*sin(t*2))
    pose(o.lGate,0,n==174 and 14 or 7,-77)
    pose(o.lThorn,0,ground(0,66)+.11,66,0,11*sin(t*4),5*cos(t*6))
    o.lThorn.active=n==160 and h.burr>0
    o.lLetter.active=n<173
    o.lSong.active=n==160 and h.burr>0
    local x,y,z,angle=0,ground(0,66)+.19,66,0
    if n==160 then
        if h.burr>0 then y=y+1.81 end
        pose(o.lSong,x,y+2,z,0,0,t*81)
    else
        x,z=s.x+1.26,s.z+.39
        y=ground(s.x,s.z)+1.83+.27*sin(t*3)
        angle=21*sin(t*3)
    end
    bird(s,x,y,z,angle,n>160)
    for i,p in ipairs(nests) do
        local j=i-1
        local clear=has(h,j)
        local nest=o["lNest"..j]
        pose(nest,p[1],0,p[2])
        local imp=o["lImp"..j]
        imp.active=not clear and h.hp[i]>0
        local b=h.beats[i]
        local jump=b>1.43 and b<2.15 and sin((b-1.43)*math.pi/.72) or 0
        local hover=i==3 and not h.grounded and 1.46 or 0
        local guard=i==1 and b<1.31 and 160 or 0
        pose(imp,p[1],2.04+guard*.011+hover+jump*2.29+.14*sin(t*4),p[2],guard,math.deg(math.atan(s.x-p[1],s.z-p[2])),jump*22)
        o["lSeed"..j].active=true
        pose(o["lSeed"..j],p[1],(clear and 2.96 or 4.61)+.16*sin(t*3),p[2],0,28*sin(t*2),t*32)
        local ring=o["lWarning"..j]
        ring.active=b>1.31 and b<2.26 and imp.active
        pose(ring,p[1],.24,p[2])
        size(ring,1)
        local flash=o["lFlash"..j]
        flash.active=h.flash[i]>0
        pose(flash,p[1],2.83,p[2],0,0,t*126)
        size(flash,.31+h.flash[i]*2.42)
    end
    o.lPulse.active=h.wave>0
    pose(o.lPulse,s.x,ground(s.x,s.z)+.25,s.z)
    size(o.lPulse,.09+(.71-h.wave)*6.58)
    o.lNorth.active=true
    o.lSouth.active=s.z> -8 or h.map
    o.lGrass.active=s.z>41
    o.lTrees.active=true
    o.lRope.active=s.z> -17
    o.lMill.active=s.z> -20
    o.lSails.active=o.lMill.active
end
local function sight(s,dt)
    local h=s.downs
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("North") then
        h.pan,h.target=0,0
        h.map=not h.map
    end
    if h.map then
        view(s,0,72,math.max(-53,math.min(81,s.z-6)),-87)
        return
    end
    local mx,my=rm.input.mouseDelta()
    local rx,ry=rm.input.rightStick()
    if abs(rx)>.16 then mx=mx+rx*910*dt end
    if abs(ry)>.16 then my=my+ry*526*dt end
    if dt>0 then
        h.target=(h.target or h.pan)-.16*mx
        h.pitch=math.max(-14,math.min(25,(h.pitch or 0)+.14*my))
    end
    h.target=h.target or h.pan
    if rm.input.isKeyDown("J") or rm.input.isGamepadDown("LeftShoulder") then h.target=h.target+120*dt end
    if rm.input.isKeyDown("L") or rm.input.isGamepadDown("RightShoulder") then h.target=h.target-120*dt end
    if rm.input.wasKeyPressed("C") then h.target=0 h.pitch=0 end
    h.pan=h.pan+((h.target-h.pan+180)%360-180)*(1-math.exp(-dt*22))
    h.tilt=(h.tilt or 0)+((h.pitch or 0)-(h.tilt or 0))*(1-math.exp(-dt*18))
    local a=math.rad(h.pan)
    local y=ground(s.x,s.z)
    local tilt=h.stage<161 and ease((92-s.z)/14) or 1
    if h.stage>=163 then tilt=1.66 end
    local pitch=14+tilt*4+h.tilt
    -- Draw in before the tracking camera crosses a post office or the mill.
    local reach=6.43
    for _,p in ipairs({{-20,45,2.78},{20,45,2.78},{-28,39,1.32}}) do
        local u,v=p[1]-s.x,p[2]-s.z
        local along=u*sin(a)+v*cos(a)
        local across=math.abs(u*cos(a)-v*sin(a))
        if along>0 and across<p[3] and along<reach+p[3] then
            reach=math.min(reach,math.max(1.85,along-math.sqrt(p[3]^2-across^2)))
        end
    end
    h.reach=math.min(reach,(h.reach or reach)+dt*9)

    local radius=h.reach*math.cos(math.rad(pitch))
    local cx,cz=s.x+radius*sin(a),s.z+radius*cos(a)
    local cy=math.max(ground(cx,cz)+.72,y+1.41+h.reach*math.sin(math.rad(pitch)))
    local follow=dt==0 and 1 or 1-math.exp(-dt*13)
    h.cy=(h.cy or cy)+(cy-(h.cy or cy))*follow
    view(s,cx,h.cy,cz,-pitch,h.pan)
end
function L.bounds(s,x,z)
    local h=s.downs
    if z>107 or abs(x)>32.46 then return false end
    if z>51 and z<58 and abs(x)>14 and abs(x)<24.3 then return false end
    if z>74 and abs(x)>6.48 then return false end
    if h.stage==160 then return z>=60.11 and x*x+(z-66)^2>2.49 end
    if h.stage>=161 and h.stage<163 and (abs(x)-20)^2+(z-45)^2<.85 then return false end
    if h.stage<163 then
        if z<36.46 then return h.mill and abs(x+28)<1.87 and z>=13 end
        return (x+28)^2+(z-39)^2>1.21
    end
    if z>15.66 or z< -76.09 then return false end
    if z< -55 and abs(x)>5.16 then return false end
    if z< -52 and h.stage<173 then return false end
    for i=0,4 do
        if (abs(x)-11.9-i%2*2.1)^2+(z+1.55+i*9.3)^2<.96 then return false end
    end
    for _,p in ipairs(nests) do
        if (x-p[1])^2+(z-p[2])^2<2.37 then return false end
    end
    return abs(x)>1.59 or abs(z+49)>1.16
end
function L.start(s,n)
    local o=s.objects
    o.lark.active=true
    for _,k in ipairs({"tool0","lTime","lHand","lDrift0","lDrift1","lPulse"}) do o[k].active=false end
    o.skyLight:setProperty("Light","intensity",1.49)
    rm.scene.setFog(Vec3(.53,.62,.81),48,345)
    local post=n>=335 and n<=337 and n or nil
    if post then n=161 end
    s.downs={post=post,stage=n,map=false,pan=0,burr=2,mill=n==162 or n==163,barge=n==164 and 17 or 35,
        mask=math.max(0,math.min(7,n-165)),hp={2,2,2},beats={0,0,0},flash={0,0,0},wave=0}
    if n==160 then spot(s,0,100)
    elseif n==161 then spot(s,0,62)
    elseif n==162 then spot(s,-28,37.42)
    elseif n==163 or n==164 then spot(s,n==163 and -28 or 28,13)
    elseif n==173 then spot(s,0,-46)
    else spot(s,0,4) end
    music(s,33)
    play(s)
    world(s)
    sight(s,0)
end
function L.wake(s)
    shoot(s,"morning")
end
local function hit(s)
    s.cool,s.swing=.37,.32
    cue(s,"lSound5")
end
local function whistle(s)
    s.downs.wave=.71
    cue(s,"lSound0")
end
local function arrival(s,east)
    local h=s.downs
    keep(s,east and 164 or 163)
    spot(s,east and 28 or -28,13)
    shoot(s,"orchard")
    whistle(s)
end
local function south(s,dt,act)
    local h,o=s.downs,s.objects
    local line,tip="Follow the sound down the hill.","Mouse   Look     C   Centre     Tab   Map"
    if h.stage==160 then
        if s.z<84 then line="A bird is tangled in the brambles." end
        if near(s,0,66,4.2) then
            if h.burr>0 then
                line="E / A   Break the brambles   "..h.burr.."/2"
                if act and s.cool<=0 then
                    hit(s)
                    h.burr=h.burr-1
                    s.yaw=math.deg(math.atan(-s.x,66-s.z))
                end
            else
                line="E / A   Check the little bird"
                if act then
                    spot(s,0,68.17)
                    cue(s,"lSound0")
                    shoot(s,"letter")
                end
            end
        end
        if s.z>70 and s.z<94 and s.time%3.41<dt then cue(s,"lSound0") end
    else
        tip="TAB / Y   Map     SHIFT / B   Roll"
        line="West to the mill. East to the ferry."
        if h.mill then line="Cross the mill bridge to the west." end
        if near(s,-28,39,4.63) and not h.mill then
            line="E / A   Wind the mill"
            if act then
                spot(s,-28,41.26)
                h.pins=0
                o.lTime.active=true
                o.lHand.active=true
                shoot(s,"mill")
            end
        elseif near(s,28,36,4.86) then
            line="E / A   Take the cable ferry"
            if act then
                h.barge,h.duck,h.bumps,h.last=35,0,0,0
                h.map=false
                spot(s,28,35)
                o.lDrift0.active=true
                o.lDrift1.active=true
                shoot(s,"ferry")
            end
        elseif h.mill and s.z<15.68 then arrival(s,false) end
    end
    if h.map then line="Winding Beck     /     North is up" tip="TAB / Y   Return" end
    text(s,nil,line,tip,"LARKSPUR DOWNS")
end
local function mill(s,act)
    local h,o,t=s.downs,s.objects,s.clock
    local speed=93+h.pins*27
    local angle=(t*speed-111)%360
    view(s,-27.92,3.51,45.56,1,1)
    pose(o.lTime,-28,3.67,39.69)
    pose(o.lHand,-28,3.67,39.89,0,0,-angle)
    text(s,"MILL   "..h.pins.." / 3","Catch the hand between the jewels.\nE / A   Set pin","BACKSPACE / B   Leave")
    if act then
        if angle<=26 or angle>=334 then
            h.pins=h.pins+1
            s.clock=0
            cue(s,"lSound"..(h.pins+1))
            if h.pins==3 then
                h.mill=true
                o.lTime.active=false
                o.lHand.active=false
                keep(s,162)
                shoot(s,"bridge")
            end
        else cue(s,"mReject") end
    end
end
local function ferry(s,dt,act,cancel)
    local h,o=s.downs,s.objects
    h.barge=math.max(16.61,h.barge-2.86*dt)
    h.duck=math.max(0,h.duck-dt)
    if (act or cancel or rm.input.wasKeyPressed("LeftShift")) and h.duck<=0 then
        h.duck=.87
        s:sound("turn")
    end
    local crouch=ease(h.duck/.19)*ease((.87-h.duck)/.19)
    s.z=h.barge
    bird(s,26.43,2.47,h.barge+1.64,36,true)
    pose(o.hero,28,.08,h.barge,62*crouch,180)
    pose(o.shade,28,.11,h.barge)
    view(s,34.41,4.27,h.barge+4.33,-21,51)
    local warning=false
    for i=1,2 do
        local z=i==1 and 30 or 23
        local gap=h.barge-z
        pose(o["lDrift"..(i-1)],28,1.03+3.89*ease(-gap/1.44),z)
        if gap<2.04 and gap>0 then warning=true end
        if gap<=.06 and h.last<i then
            h.last=i
            if crouch<.43 then
                h.bumps=h.bumps+1
                cue(s,"lSound6")
            else cue(s,"lSound1") end
        end
    end
    text(s,"WINDING BECK",warning and "DUCK!" or "Pass under both red boards.","E / A   Duck")
    if h.barge<16.7 then
        o.lDrift0.active=false
        o.lDrift1.active=false
        if h.bumps>0 then
            shoot(s,"missed")
        else arrival(s,true) end
    end
end
local function north(s,dt,act)
    local h,o=s.downs,s.objects
    local title="APPLE WALK     /     "..count(h).." OF 3     HP "..s.hearts
    local line="Free the three nests. Follow the stars."
    local tip="TAB / Y   Map      SHIFT / B   Roll"
    local nearby=false
    if h.stage<172 then
        for i,p in ipairs(nests) do
            local x,z=p[1],p[2]
            if not has(h,i-1) then
                if near(s,x,z,5.65) and h.hp[i]>0 then
                    nearby=true
                    h.beats[i]=i==3 and not h.grounded and 0 or (h.beats[i]+dt)%3.67
                    local b=h.beats[i]
                    local close=near(s,x,z,4.26)
                    if i==3 and not h.grounded then
                        line="E / A   Pipit, bring it down!"
                        if act then
                            whistle(s)
                            h.grounded=true
                            h.beats[i]=0
                            h.flash[i]=.55
                        end
                    elseif i==1 and b<1.31 then
                        line="Armoured! Strike after it lands."
                    elseif b>=1.31 and b<2.27 then
                        line="Get clear or roll through the landing!"
                        if close and b>=2.09 and s.inv<=0 then
                            cue(s,"lSound6")
                            s.hearts=s.hearts-1
                            s.inv,s.stun=1.03,.24
                            if s.hearts<=0 then shoot(s,"retry") return end
                        end
                    else
                        line=close and "E / A   Knock it off the nest" or "Move closer to the nest."
                        if act and close and s.roll<=0 and s.cool<=0 then
                            hit(s)
                            s.yaw=math.deg(math.atan(x-s.x,z-s.z))
                            h.hp[i]=h.hp[i]-1
                            h.flash[i]=.55
                            if h.hp[i]<=0 then h.beats[i]=0 end
                        end
                    end
                elseif h.hp[i]<=0 and near(s,x,z,4.61) then
                    nearby=true
                    line="E / A   Whistle for Pipit"
                    if act then
                        whistle(s)
                        h.mask=math.floor(h.mask+2^(i-1))
                        keep(s,165+h.mask)
                        h.perch=i
                        cue(s,"lSound"..(i+1))
                        shoot(s,"nest")
                        break
                    end
                end
            end
        end
        if not nearby and h.stage<172 then
            local best=99999
            for i,p in ipairs(nests) do
                if not has(h,i-1) then
                    local dx,dz=p[1]-s.x,p[2]-s.z
                    if dx*dx+dz*dz<best then
                        best=dx*dx+dz*dz
                        line="Next nest   "..(abs(dx)>abs(dz) and (dx<0 and "WEST" or "EAST") or (dz<0 and "NORTH" or "SOUTH"))
                    end
                end
            end
        end
        music(s,nearby and 34 or 33)
    elseif h.stage==172 then
        music(s,33)
        line="Take the letter to the red postbox."
        if near(s,0,-49,4.14) then
            line="E / A   Deliver"
            if act then
                cue(s,"mCall")
                keep(s,173)
                shoot(s,"reply")
            end
        end
    else
        title="HIGHCASTLE"
        line="Follow the pillars up to the gate."
        if near(s,0,-77,4.14) then
            line="E / A   Enter the market"
            if act then
                cue(s,"lSound1")
                shoot(s,"market")
            end
        end
    end
    if h.map then tip="TAB / Y   Return" end
    text(s,nil,line,tip,title)
end
local skip="ENTER / A   Skip"
local function film(s,dt,act,cancel)
    local h,o,t=s.downs,s.objects,s.clock
    local k=h.shot
    if k=="air" then airRun(s,dt,act,cancel)
    elseif k=="tune" then bells(s,dt,act,cancel)
    elseif k=="seal" then reveal(s,t,act)
    elseif k=="morning" then
        local a=ease((t-1)/6.9)
        local rise=ease((t-2.6)/3.81)
        local roll=86*(1-rise)
        pose(o.hero,.57*(1-rise),10.078+.202*(1-rise),100,0,180,roll)
        pose(o.arm1,-.297,1.49,0,-66*sin(rise*math.pi))
        pose(o.arm3,.297,1.49,0,-103*sin(rise*math.pi))
        pose(o.leg3,.121,.957,0,42*sin(rise*math.pi))
        view(s,2.61*(1-a),10.54+2.86*a,103.16+4.27*a,3-10*a,26*(1-a),-5*(1-a))
        local who,line,area
        if t>8.36 and t<11.46 then
            view(s,-.49,11.74,98.31,1,-164)
            pose(o.hero,0,10.078,100,0,174+6*sin(t*3))
            if t>9.11 then line="MARCEL   Oh, for fuck's sake." end
        elseif t>=11.46 then
            who,line,area="TNRF","SOGGY'S TITS OF TIME","THE SCATTERED KINGDOM"
        end
        text(s,who,line,skip,nil,area)
        if act or t>=15 then
            spot(s,0,100)
            sight(s,0)
            play(s)
        end
    elseif k=="letter" then
        local a=ease(t/3)
        local y=ground(0,66)
        bird(s,0,y+.12+1.21*a,66,21*sin(t*3),true)
        view(s,1.13,y+.89+1.21*a,68.32,-6,26)
        text(s,t<3.5 and "MARCEL" or "PIPIT",t<3.5 and "What's this?\nA letter addressed to me?" or t<7.2 and "Undeliverable. Addressee not born\nfor another nine hundred years." or "Two seals before we cross the beck.\nAir Mail west. Bells east. Then my nests.",skip)
        if act or t>12 then
            h.stage,h.post=161,335
            checkpoint(s,335,false)
            spot(s,0,62)
            whistle(s)
            play(s)
        end
    elseif k=="mill" then
        mill(s,act)
        if cancel or rm.input.wasKeyPressed("Backspace") then
            o.lTime.active=false
            o.lHand.active=false
            play(s)
        end
    elseif k=="bridge" then
        local a=ease(t/3.3)
        view(s,-16-2*a,3.19+4*a,31+6*a,-14-11*a,62-21*a)
        pose(o.lSpan,-28,-5*(1-a),26)
        text(s,nil,"The old bridge rises.",skip)
        if act or t>=4.41 then spot(s,-28,37.42) play(s) end
    elseif k=="ferry" then ferry(s,dt,act,cancel)
    elseif k=="missed" then
        text(s,"MIND YOUR HEAD","Duck just before each board.","E / A   Return to the bank")
        if act then
            h.barge=35
            spot(s,28,38)
            play(s)
        end
    elseif k=="orchard" then
        local a=ease(t/6.12)
        view(s,s.x*(.22+.78*a),15-9*a,-4+24*a,-31+9*a,s.x*(1-a)*.67)
        text(s,"APPLE WALK","PIPIT   Burrs! Knock them off, then whistle.\nI'll stamp the letter.",skip)
        if act or t>=6.4 then play(s) end
    elseif k=="nest" then
        local p=nests[h.perch]
        local a=ease(t/1.44)
        bird(s,p[1]*a+(s.x+1)*(1-a),1.84+sin(a*math.pi)*1.71,p[2]*a+s.z*(1-a),26*sin(t*3),true)
        view(s,p[1]-2.61,2.44,p[2]+4,-5,-31)
        text(s,"PIPIT",count(h)==3 and "All stamped. Red box, up the hill!" or count(h)==1 and "First class!" or "Second class. Sorry.",skip)
        if act or t>3.47 then play(s) end
    elseif k=="retry" then
        text(s,"THORNS","The stamps are safe.","E / A   Try again")
        if act then s.hearts=5 L.start(s,h.stage) end
    elseif k=="reply" then
        local y=ground(0,-49)
        local a=ease(t/3.24)
        view(s,2.51-1.77*a,y+1.84,-44.9-1.09*a,-4,36-21*a)
        if t>7.42 then
            local push=ease((t-7.42)/3)
            pose(o.hero,s.x,ground(s.x,s.z)+.069,s.z,0,180+11*sin(t*4))
            view(s,s.x-.53,ground(s.x,s.z)+1.69,s.z-2.19+.52*push,1,-164)
        end
        o.lLetter.active=t<3.24
        pose(o.lLetter,0,y+1.34+sin(a*math.pi)*.91,-46.61-2.06*a,0,0,24*(1-a))
        text(s,t<3.24 and "PIPIT" or t<7.42 and "A VOICE IN THE BOX" or "MARCEL",
            t<3.24 and "Signed for. By whom, I wonder?" or t<7.42 and "If you're hearing this, I'm still on the bus.\nThe water's up to the windows." or "Josh? Josh!\nWhich bus?",skip)
        if act or t>10.91 then o.lLetter.active=false play(s) end
    elseif k=="market" then
        local a=ease(t/4.1)
        pose(o.lGate,0,7+a*6,-77)
        view(s,1.6*(1-a),8.81,-70-8*a,6,14*(1-a))
        text(s,"HIGHCASTLE","PIPIT   Try the man by the puddle.",skip)
        if act or t>4.27 then
            checkpoint(s,174,false)
            enter(s,0,false,true,174)
        end
    end
end
function L.update(s,dt,act,cancel)
    local h=s.downs
    dt=math.min(dt,.075)
    h.wave=math.max(0,h.wave-dt)
    for i=1,3 do h.flash[i]=math.max(0,h.flash[i]-dt) end
    if s.phase=="downsShot" then
        world(s)
        film(s,dt,act,cancel)
        return
    end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    s.saved=math.max(0,s.saved-dt)
    move(s,dt,cancel)
    sight(s,dt)
    if h.post then postWalk(s,act)
    elseif h.stage<163 then south(s,dt,act) else north(s,dt,act) end
    world(s)
end
return L
