-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Stillwater.lua
--  Description: Fin B, Stillwater, the listening walk and the last word.
-- =====================================================================================================================

local T=require("Tide")
local H=require("Harbour")
local Q={}
local pose,view,text,phase,checkpoint,move,music
function Q.bind(p,v,t,f,c,m,b)
    pose,view,text,phase,checkpoint,move,music=p,v,t,f,c,m,b
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.quiet.shot=key
    phase(s,"quietShot")
end
local function keep(s,n)
    s.quiet.stage=n
    checkpoint(s,s.quiet.soft and n+16 or n,false)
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
    phase(s,"quietWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end

function Q.clear(s)
    s.objects.tgWorld.active=false
    s.objects.phWorld.active=false
    s.objects.hush.active=false
    s.quiet=nil
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function size(o,v) o:getTransform().scale=Vec3(v,v,v) end

local reeds={"qLow","qMid","qHigh"}
local tune={2,1,3,2}
local buoys={{-7,11},{8,-2},{-6,-17}}
local steps={{5,-41},{-5,-51},{3,-61}}
local function size(o,v) o:getTransform().scale=Vec3(v,v,v) end
local function full(s) return s.bonus and 6 or 5 end
local function shore(s,n)
    local o,h=s.objects,s.quiet
    h.stage,h.cycle=n,0
    local hill=n>=98 and n<102
    local sail=n>=94 and n<98
    local court=n==102
    o.hero.active=true
    o.qGosling.active=n<98
    o.qMother.active=n<98
    o.qReeds.active=n<98
    o.qIsle.active=court
    o.quietHill.active=not court
    o.qHeron.active=n<94
    o.qCrest.active=n<94
    o.qTwig.active=n<92
    o.qRise.active=n==91
    o.qStick.active=n>=92 and not sail and not court
    o.moonBoat.active=n<98
    o.punter.active=sail
    o.qPulse.active=false
    o.bellHouse.active=not court
    o.qRope.active=not court
    for _,k in ipairs({"qMonk","qJaw","qBrows","qOrbit","qCowl","qCup","qPeace"}) do o[k].active=court end
    for i=0,2 do
        o["reed"..i].active=n<94
        o["haloReed"..i].active=false
        o["floatLight"..i].active=n<98
        o["wake"..i].active=false
        o["caught"..i].active=false
        o["spirit"..i].active=hill
        o["listener"..i].active=false
        o["hushGate"..i].active=hill
        o["echoClue"..i].active=false
        o["hushLamp"..i].active=hill
        o["thought"..i].active=false
    end
    o.shade.active=not sail
    pose(o.qHeron,0,.02,32)
    pose(o.qTwig,-11.05,.73,32,0,0,-11)
    pose(o.bellHouse,5,0,-34)
    pose(o.qRope,5,4.91,-34)
    pose(o.moonBoat,0,-.04,19.83)
    pose(o.qCup,0,.08,-4)
    pose(o.qPeace,0,.08,-4)
    if n<94 then
        stand(s,n==92 and -8 or 0,n==90 and 41 or n==93 and 24 or n==92 and 32 or 33.7)
        music(s,22)
    elseif sail then
        if n==94 then stand(s,0,19.8)
        else
            local p=buoys[n-94]
            stand(s,p[1],p[2]-3.21)
        end
        music(s,23)
    elseif hill then
        if n==98 then stand(s,0,-32)
        else
            local p=steps[n-98]
            stand(s,p[1],p[2]-.12)
        end
        music(s,23)
    else
        stand(s,0,5)
        s.hearts=full(s)
        h.delay,h.round=0,0
        music(s,24)
    end
    view(s,s.x,4.26,s.z+6,-21)
end
function Q.start(s,n)
    local o=s.objects
    for _,k in ipairs({"zone5","gate","pad0","pad1","pad2","body0","friend","foe","tool5"}) do o[k].active=false end
    o.skyLight:setProperty("Light","intensity",1.49)
    o.body5.active=true
    o.hush.active=true
    rm.scene.setFog(Vec3(.068,.104,.234),16,172)
    T.bind(pose,view,text,keep,music,stand,shoot,play,shore)
    if n>=313 then
        T.start(s,n>=329 and n-16 or n,n>=329)
        return
    end
    H.bind(pose,view,text,keep,move,music,stand,shoot,play,shore)
    if n>=304 then H.start(s,n) return end
    s.quiet={stage=n,sequence=0,echo=0,signal=0,stroke=0,map=0}
    if n>=110 then n=n-16 s.quiet.soft=true end
    s.quiet.px,s.quiet.pz=-11.5,4
    shore(s,n)
    if n==90 then shoot(s,"mere")
    elseif n==102 then shoot(s,"tortoise")
    else play(s) end
end
function Q.bounds(s,x,z)
    local n=s.quiet.stage
    if n>=304 then return H.bounds(s,x,z) end
    if n==102 then return abs(x)<7.6 and z>=-7.6 and z<=5.7 end
    if n>=98 then
        if z> -31.54 or z< -67 or abs(x)>8.23 or (x-5)^2+(z+34)^2<3.02 then return false end
        for i,p in ipairs(steps) do
            if abs(z-p[2]+2.34)<.88 and (n<98+i or abs(x-p[1])>1.58) then return false end
        end
        return true
    end
    if n>=94 then
        if abs(x)>6.33 and z>15.56 then return false end
        if x>8.77 and z< -18.84 and z> -24.81 then return false end
        if x< -9.74 and z<6.83 and z>1.26 and not s.quiet.follow then return false end
        for _,p in ipairs(buoys) do
            if abs(x-p[1])<1.57 and abs(z-p[2])<2.97 then return false end
        end
        return abs(x)<13 and z>= -28.33 and z<=20
    end
    if (x+11)^2+(z-32)^2<2.31 or x*x+(z-32)^2<.96 then return false end
    return (abs(x)<14.48 and z>=30.45 and z<=34.59) or (abs(x)<2.06 and z>=34.54 and z<=42.48)
        or (abs(x)<7.61 and z>=25.41 and z<=30.53) or (abs(x)<1.42 and z>=22.46 and z<=25.51)
end
local function ambience(s)
    local h,o,t=s.quiet,s.objects,s.time
    local n=h.stage
    pose(o.horizon,0,0,math.min(-23,s.z-12))
    pose(o.qFire,1.1*sin(t*.46),.44*cos(t*1.4),.91*sin(t*.74))
    pose(o.vapor,4*sin(t*.19),.087*cos(t*.69),0)
    pose(o.moonroad,.17*sin(t*3),.022*cos(t*2),.31*sin(t))
    pose(o.moonWake,.62*sin(t*.8),.037*sin(t*1.6),.13*cos(t))
    if n<94 then
        if h.shot~="stick" or s.phase~="quietShot" then pose(o.qRise,-11,1.53,32,0,0,21*t) end
        local nod=h.shot=="nod" and s.phase=="quietShot" and 37*sin(math.min(1,s.clock/1.42)*math.pi)^2 or 0
        pose(o.qCrest,0,2.38+.038*sin(t*2),32.22,nod,11*sin(t),0)
        pose(o.moonBoat,0,-.03+.052*sin(t*2),19.83,0,0,3*cos(t))
        for i=1,3 do
            local x=(i-2)*6
            pose(o["reed"..(i-1)],x,.045,26.5)
            pose(o["haloReed"..(i-1)],x,.47+.22*sin(t*6),26.5,0,t*74)
        end
    end
    if n<98 then
        local px=h.soft and 10.41 or h.px
        local pz=h.soft and -21.49 or h.pz
        pose(o.qGosling,px,-.22+.061*cos(t*3.41),pz,0,h.angle or 25*sin(t*2),6*sin(t*4))
        pose(o.qMother,11.61,-.19+.073*sin(t*2),-22,0,-21+11*sin(t))
        for i,p in ipairs(buoys) do
            pose(o["floatLight"..(i-1)],p[1],-.17+.12*sin(t*1.7+i),p[2],0,t*22)
            o["caught"..(i-1)].active=n>=94+i
            pose(o["caught"..(i-1)],p[1],-.15,p[2],0,t*73)
        end
    end
    if o.qStick.active then
        local a=math.rad(s.yaw)
        pose(o.qStick,s.x+.48*cos(a),.61,s.z-.48*sin(a),24+56*sin(s.swing*9.82),s.yaw,11*sin(s.walk*.5))
    end
end
local function light(s,i)
    local o,h=s.objects,s.quiet
    cue(s,reeds[i])
    h.signal,h.echo=i,.66
    o["haloReed"..(i-1)].active=true
end
local function village(s,dt,act,cancel)
    local h,o=s.quiet,s.objects
    move(s,dt,cancel)
    local n=h.stage
    local words="Find the ferryman on the jetty."
    local hint="WASD / STICK   Walk     E / A   Nod"
    local title="STILLWATER"
    view(s,s.x*.96,3.67,s.z+5.76,-18)
    if n==90 then
        if near(s,0,32,2.54) then
            words="E / A   Nod to the ferryman"
            if act then
                cue(s,"qYes")
                stand(s,0,33.74)
                shoot(s,"nod")
            end
        end
    elseif n==91 then
        words="Follow his gaze to the west."
        if near(s,-11,32,2.88) then
            words="E / A   Lift the relic"
            if act then
                cue(s,"qBell")
                stand(s,-9.19,32)
                shoot(s,"stick")
            end
        end
    elseif n==92 then
        hint="E / A   Tap a pipe     TAB / LB   Listen again"
        words="Play back the ferryman's tune."
        title="PIPES    "..h.sequence.." / 4"
        local current=0
        for i=1,3 do
            if near(s,(i-2)*6,26.5,2.37) then current=i end
        end
        local a=ease((32-s.z)/4)
        view(s,s.x*(.96-.48*a),3.67+1.54*a,s.z+5.76+(34.8-s.z-5.76)*a,-18-10*a)
        if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
            h.note=0
            shoot(s,"listen")
        elseif current>0 then
            words=({"LOW    One red light","MIDDLE    Two blue lights","HIGH    Three gold lights"})[current]
            if act then
                s.swing=.32
                light(s,current)
                if tune[h.sequence+1]==current then
                    h.sequence=h.sequence+1
                    if h.sequence==4 then
                        keep(s,93)
                        h.echo=0
                        shoot(s,"boat")
                    end
                else
                    h.sequence,h.miss=0,1.53
                    cue(s,"qOops")
                end
            end
        end
        if h.miss and h.miss>0 then
            h.miss=h.miss-dt
            words="Try again. TAB / LB replays the tune."
        end
    else
        words="Walk out to the end of the little jetty."
        if s.z<24.53 and abs(s.x)<1.7 then
            words="E / A   Borrow the punt"
            if act then
                keep(s,94)
                shore(s,94)
                cue(s,"qPaddle")
                shoot(s,"launch")
            end
        end
    end
    text(s,nil,words,hint,title)
end

local function boat(s)
    local o,h,t=s.objects,s.quiet,s.time
    local bend=.056*sin(t*1.76)
    pose(o.moonBoat,s.x,-.01+bend,s.z,1.41*sin(t),0,2*sin(t*2))
    pose(o.hero,s.x,bend,s.z,0,180,5*sin(h.stroke))
    pose(o.leg1,-.121,.957,0,4)
    pose(o.leg3,.121,.957,0,-4)
    pose(o.arm1,-.297,1.49,0,-33-26*cos(h.stroke))
    pose(o.arm3,.297,1.49,0,-69+18*sin(h.stroke))
    pose(o.punter,s.x-.74,.82+bend,s.z,36*sin(h.stroke),0,-21)
end
local function rescue(s,dt,act)
    local h=s.quiet
    if h.soft then return end
    local dx,dz=s.x-h.px,s.z-h.pz
    local d=math.sqrt(dx*dx+dz*dz)
    if h.follow then
        h.angle=math.deg(math.atan(dx,dz))
        if d>3.31 then
            local speed=math.min(5.31,1.57*(d-3.21))
            h.px,h.pz=h.px+dx/d*dt*speed,h.pz+dz/d*dt*speed
        end
        if d>10.41 then
            h.follow=false
            cue(s,"qChick")
        elseif (h.px-11.61)^2+(h.pz+22)^2<56.25 then
            h.follow,h.soft=false,true
            cue(s,"qFeather")
            keep(s,h.stage)
            h.angle=42
            shoot(s,"reunion")
        end
    elseif d<4.98 and act then
        h.follow=true
        cue(s,"qChick")
        shoot(s,"chick")
    end
    if not h.follow and d<4.98 then return "E / A   Call the little bird." end
end
local function paddle(s,dt,act)
    local o,h=s.objects,s.quiet
    local i=h.stage-93
    local x,z=s.x,s.z
    move(s,dt,false)
    if s.x~=x or s.z~=z then
        local last=math.floor(h.stroke/6.283)
        h.stroke=h.stroke+dt*5.8
        if math.floor(h.stroke/6.283)~=last then cue(s,"qPaddle") end
    end
    boat(s)
    h.map=h.map+((h.wide and 1 or 0)-h.map)*(1-math.exp(-dt*6))
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then h.wide=not h.wide end
    local a=h.map
    h.zoom=(h.zoom or 0)+((h.follow and 1 or 0)-(h.zoom or 0))*(1-math.exp(-dt*3))
    local trail=(1-a)*h.zoom
    view(s,s.x*(.81-.72*a),5.16+a*23+5*trail,s.z+7.6-9*a+6*trail,-22-63*a-13*trail)
    local bird=rescue(s,dt,act)
    if s.phase=="quietShot" then return end
    local tip="Follow the ripple."
    local help="TAB / LB   Look down     E / A   Catch the note"
    local p=buoys[i]
    if p then
        local nextPulse=h.cycle+dt
        if h.cycle==0 or nextPulse>=3.21 then
            nextPulse=.001
            cue(s,reeds[i])
        end
        h.cycle=nextPulse
        local r=math.max(.08,7.6*(1-h.cycle/3.21))
        local wake=o["wake"..(i-1)]
        wake.active=true
        pose(wake,p[1],-.19,p[2])
        size(wake,r)
        local dx,dz=p[1]-s.x,p[2]-s.z
        local d=math.sqrt(dx*dx+dz*dz)
        local direction=abs(dx)>abs(dz) and (dx<0 and "west" or "east") or (dz<0 and "north" or "south")
        tip="Paddle "..direction.." to the "..({"red","blue","gold"})[i].." lantern."
        if d<4.18 then
            tip="Wait until the ring touches the lantern."
            local quiet=r<2.22
            if quiet then tip="NOW     E / A   Catch the note" end
            if act then
                if quiet then
                    cue(s,"qYes")
                    h.cycle=0
                    wake.active=false
                    keep(s,94+i)
                    h.miss=0
                else
                    h.miss=.84
                    cue(s,"qOops")
                end
            end
        end
        if (h.miss or 0)>0 then
            h.miss=h.miss-dt
            tip="A little early. Let it fade."
        end
    else
        tip=abs(s.x)>2.55 and (s.x<0 and "East to the landing." or "West to the landing.") or "North to the landing."
        if near(s,0,-30,4.07) then
            tip="E / A   Step ashore"
            if act then
                keep(s,313)
                T.start(s,313,h.soft)
                return
            end
        end
    end
    if bird then tip=bird
    elseif h.follow then
        if not p or not near(s,p[1],p[2],4.18) then tip="Take Pip to the north-east reeds." end
        help="Pip follows. Slow down if she falls behind."
    elseif not h.soft and near(s,11.61,-22,5) then
        help="A call from the reeds to the south-west."
        if act then cue(s,"qCall") end
    end
    text(s,nil,tip,help,"THE MERE    "..(h.stage-94).." / 3")
end
local function sleepers(s)
    local o,h,t=s.objects,s.quiet,s.time
    for i,p in ipairs(steps) do
        local k=i-1
        local awake=h.stage==97+i and h.cycle>3.39
        local x=p[1]<0 and 3 or -3
        pose(o["spirit"..k],x,.48+.21*sin(3*t+i),p[2],0,sin(t*2)*18,5*sin(t*3))
        pose(o["listener"..k],x,.48+.21*sin(3*t+i),p[2],0,sin(t*2)*18,5*sin(t*3))
        o["listener"..k].active=awake
        pose(o["hushLamp"..k],p[1]+(p[1]<0 and -1.66 or 1.66),0,p[2])
        pose(o["hushGate"..k],p[1],0,p[2]-2.34)
        o["hushGate"..k].active=h.stage<98+i
        o["echoClue"..k].active=not awake and h.stage==97+i
        pose(o["echoClue"..k],p[1],.19,p[2],0,t*44)
    end
    pose(o.qRope,5,4.9,-34,0,0,19*sin(h.cycle*6)*ease((h.cycle-3.3)*4))
end
local function walk(s,dt,act,cancel)
    local o,h=s.objects,s.quiet
    local x,z=s.x,s.z
    move(s,dt,cancel)
    local shift=s.x~=x or s.z~=z
    local old=h.cycle
    h.cycle=(h.cycle+dt)%5.96
    local i=h.stage-97
    if h.cycle>=3.39 and old<3.39 and i<=3 then cue(s,"qBell") end
    if shift and math.floor(3*s.time)~=math.floor(3*(s.time-dt)) then cue(s,"qStep") end
    local tip="Find the next pool of light."
    local hint="WASD / STICK   Move    E / A   Nod"
    view(s,s.x*.68,9.75,s.z+6.6,-44)
    if i<=3 then
        local p=steps[i]
        local audible=h.cycle>3.39
        if audible then
            tip=h.soft and "Soft steps. Wait by the light." or "Stand still until the bell fades."
            local v=math.min(1,(h.cycle-3.39)*1.49)
            o.qPulse.active=true
            size(o.qPulse,.1+v*8)
            pose(o.qPulse,p[1],.31,p[2])
            if shift and not h.soft and h.cycle>4.04 and h.cycle<5.78 and s.z<p[2]+6.95 then
                h.din=(h.din or 0)+dt
                tip="They can hear you. Stop."
                if h.din>.57 then
                    cue(s,"qOops")
                    shore(s,h.stage)
                    h.din=0
                    shoot(s,"wake")
                end
            else h.din=0 end
        else
            o.qPulse.active=false
            h.din=0
            tip="Quiet. Cross to the "..(p[1]>0 and "right." or "left.")
            if near(s,p[1],p[2],1.88) then
                tip="E / A   Nod to the sleeper"
                if act then
                    cue(s,"qYes")
                    h.cycle=0
                    keep(s,98+i)
                end
            end
        end
    else
        tip="Walk under the arch."
        if s.z<=-65.56 then
            checkpoint(s,5,true)
            shore(s,102)
            shoot(s,"tortoise")
        end
    end
    sleepers(s)
    text(s,nil,tip,hint,"VALLEY OF AWKWARD SILENCES    "..(h.stage-98).." / 3")
end
local function scholar(s)
    local o,h,t=s.objects,s.quiet,s.time
    local nod=h.nod or 0
    local y=.144*sin(t*1.71)-nod
    pose(o.qMonk,0,y,-13)
    pose(o.qJaw,0,y+3.55-(h.chat and .41*abs(sin(t*15)) or 0),-9.98)
    pose(o.qBrows,0,y+6.02+.16*sin(t*3),-9.84,0,0,9*sin(t*1.8))
    pose(o.qCowl,0,y+6.28,-11.62,0,0,7*cos(t*2.71))
    pose(o.qOrbit,0,6.48+sin(t*1.51)+nod*4,-12,0,t*32)
    pose(o.qPeace,0,.12+.11*sin(t*2),-4,0,t*49)
end
local monologue={"What if I forgot something?","Unless forgetting was the point.","But what if it was important?"}
local function thoughts(s,dt,act,cancel)
    local h,o=s.quiet,s.objects
    move(s,dt,cancel)
    view(s,.54*s.x,7.25,math.max(10.41,s.z+10.61),-20)
    local tip,hint
    if h.round<3 then
        h.delay=h.delay+dt
        local t=h.delay
        h.chat=t<3.62
        local m=h.round+1
        tip=monologue[m]
        hint="Move between the words. Wait for a pause."
        if t<dt*1.46 then
            h.mark=s.x
            cue(s,"voice5")
        end
        for j=1,3 do
            local word=o["thought"..(j-1)]
            local z=-9+(t-.38*j)*(5.42+m*.64)
            local x=(j-2)*4.77+1.29*sin(t*2+j+m)
            if m==2 then x=h.mark+(j-2)*3.23 end
            if m==3 then x=(j-2)*(6.51-.36*(z+9))+2.7*sin(t*1.31) end
            word.active=z>=-8.93 and z<7.4 and t<3.75
            pose(word,x,.08,z,0,0,7*sin(t*4))
            if word.active and s.inv==0 and near(s,x,z,1.62) then
                s.inv,s.stun=1.09,.16
                s.hearts=s.hearts-1
                cue(s,"qOops")
                if s.hearts<=0 then shoot(s,"lost") return end
            end
        end
        if t>=3.78 then
            hint="E / A   Listen"
            tip="There's a gap."
            if act then
                cue(s,reeds[m])
                h.round=h.round+1
                h.delay=0
                s.hearts=math.min(full(s),s.hearts+1)
            elseif t>=6.52 then h.delay=0 end
        end
    else
        h.chat=false
        tip="His tea's getting cold."
        hint="Walk up to the cup"
        if near(s,0,-4,2.57) then
            hint="E / A   Pass the tea"
            if act then
                stand(s,0,-2.33)
                cue(s,"qYes")
                music(s,nil)
                shoot(s,"tea")
            end
        end
    end
    text(s,nil,tip,hint,"HP "..s.hearts.." / "..full(s).."     THE OVERTHINKER     "..h.round.." / 3")
end

local skip="ENTER / A   Skip"
local function movie(s,act)
    local h,o,t=s.quiet,s.objects,s.clock
    local k=h.shot
    if k=="mere" then
        local a=ease(t/17.8)
        local b=ease((t-6)/10)
        view(s,-6.6*(1-a),1.01+sin(a*math.pi)*5.4+2.66*b,-9+55.76*a,7-25*b,-14*(1-a),-2.31*sin(a*6.28))
        text(s,t>5.41 and t<11.59 and "V    THE QUIET PLACE" or nil,nil,t<3 and skip or nil)
        if act or t>=18.1 then play(s) end
    elseif k=="nod" then
        if t<2.51 then
            view(s,-2.17,2.32,35.45,-4,-32)
            text(s,nil,t>1 and "..." or nil,skip)
        else
            local a=ease((t-2.51)/3.15)
            pose(o.qHeron,0,.02,32,0,-85*a)
            pose(o.qCrest,0,2.41,32.22,0,-85*a)
            view(s,2-8*a,3.76,35.91,-18,31+23*a)
            text(s,nil,nil,skip)
        end
        if act or t>=6.37 then
            keep(s,91)
            o.qRise.active=true
            pose(o.qHeron,0,.02,32)
            play(s)
        end
    elseif k=="stick" then
        local a=ease(t/3.48)
        pose(o.qTwig,-11.05,1+1.23*a,32,0,t*124,-11+46*a)
        pose(o.qRise,-11.26,1.61+1.2*a,32,0,0,t*41)
        view(s,-9.12-1.81*a,1.11+.61*a,35.86-.51*a,9+6*a,31-24*a)
        text(s,t>2.49 and "THE STICK" or nil,t>4.43 and "It's a stick." or nil,skip)
        if act or t>=6.89 then
            keep(s,304)
            H.start(s,304)
        end
    elseif k=="listen" then
        local i=math.floor(t/1.13)+1
        view(s,0,6.08,36,-24)
        if i<=4 and i~=h.note then
            h.note=i
            light(s,tune[i])
        end
        local line=({"TWO","TWO   ONE","TWO   ONE   THREE","TWO   ONE   THREE   TWO"})[math.min(4,i)]
        text(s,"LISTEN",line,skip)
        if act or t>=6.29 then play(s) end
    elseif k=="boat" then
        local a=ease(t/3.83)
        view(s,-3+3*a,1.31+2.54*a,24.61,-7,31-31*a)
        text(s,nil,"Three lanterns. Three pauses.",skip)
        if act or t>=4.1 then play(s) end
    elseif k=="launch" then
        local a=ease(t/5.67)
        boat(s)
        view(s,4.39-4.39*a,1.36+3.7*a,23.78+3.6*a,3-24*a,42-42*a)
        text(s,nil,t>1.94 and "Catch each note as the ripple closes." or nil,skip)
        if act or t>=5.72 then play(s) end
    elseif k=="chick" then
        o.hero.active=false
        o.punter.active=false
        o.moonBoat.active=false
        view(s,h.px+.41,1.14,h.pz+3,-11,8)
        text(s,"PIP","A call answers from the north-east.","E / A   Lead her home")
        if act or t>4.41 then
            o.hero.active=true o.punter.active=true o.moonBoat.active=true
            play(s)
        end
    elseif k=="reunion" then
        h.angle=41+sin(t*4)*13
        o.hero.active=false
        o.punter.active=false
        o.moonBoat.active=false
        view(s,8.9,1.73,-16.54,-7,-21)
        text(s,"SOFT STEPS","A feather for your boots.\nThe sleepers won't hear you.",skip)
        if act or t>5.54 then
            o.hero.active=true o.punter.active=true o.moonBoat.active=true
            play(s)
        end
    elseif k=="monastery" then
        local a=ease(t/6.8)
        sleepers(s)
        view(s,-2.77+2.77*a,1.6+8.6*a,-29+3.6*a,11-54*a,-48+48*a)
        text(s,t<4 and "THE NIGHT WALK" or nil,t>2.36 and (h.soft and "The feather softens your footsteps." or "When the bell rings, stand still.") or nil,skip)
        if act or t>=7.41 then play(s) end
    elseif k=="wake" then
        text(s,"SHH","Too loud. Try again from the last light.",skip)
        if act or t>1.87 then play(s) end
    elseif k=="tortoise" then
        local a=ease(t/6.1)
        h.chat=t>2.1 and t<5.92
        view(s,5.6-5.6*a,1.39+3.44*a,1-3*a,12-9*a,26-26*a)
        text(s,"THE OVERTHINKER",t>2.1 and "Did I leave the kettle on?\nNo. Did I turn it off?" or nil,skip)
        if act or t>=6.49 then play(s) end
    elseif k=="lost" then
        text(s,"LOST IN THOUGHT","Let the words go past.","E / A   Retry")
        if act then shore(s,102) play(s) end
    elseif k=="tea" then
        local a=ease(t/3.69)
        pose(o.qCup,0,.12+2.85*a+.38*sin(a*math.pi),-4-5.32*a)
        pose(o.qPeace,0,.12+2.85*a+.38*sin(a*math.pi),-4-5.32*a,0,t*58)
        pose(o.arm1,-.297,1.49,0,-76*sin(math.pi*a))
        pose(o.arm3,.297,1.49,0,-76*sin(math.pi*a))
        h.nod=.5*ease((t-3.76)/2)
        view(s,3.8-3.8*a,1.33+2.35*a,1.54-5*a,5,36-36*a)
        h.chat=t>5.44 and t<5.91
        if t>5.41 and not h.thanks then
            cue(s,"voice5")
            h.thanks=true
        end
        text(s,nil,t>5.41 and "Thanks." or nil,skip)
        if act or t>=8.58 then
            h.nod,h.chat=.5,false
            scholar(s)
            o.qOrbit.active=false
            o.qCup.active=false
            o.qPeace.active=false
            o.prize.active=true
            s.quiet=nil
            phase(s,"reward")
        end
    end
end
function Q.update(s,dt,act,cancel)
    local h,o=s.quiet,s.objects
    if h.stage>=304 then
        if s.phase~="quietShot" and (rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace")) then
            s.beforePause,s.phase=s.phase,"pause"
            return
        end
        s.saved=math.max(0,s.saved-dt)
        local area=h.stage>=313 and T or H
        area.update(s,math.min(dt,.075),act,cancel)
        return
    end
    if h.echo>0 then h.echo=math.max(0,h.echo-dt) end
    for i=1,3 do o["haloReed"..(i-1)].active=h.signal==i and h.echo>0 end
    ambience(s)
    if h.stage==102 then scholar(s) end
    if s.phase=="quietShot" then movie(s,act) return end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    s.saved=math.max(0,s.saved-dt)
    dt=math.min(dt,.075)
    if h.stage<94 then village(s,dt,act,cancel)
    elseif h.stage<98 then paddle(s,dt,act)
    elseif h.stage<102 then walk(s,dt,act,cancel)
    else thoughts(s,dt,act,cancel) end
end
return Q