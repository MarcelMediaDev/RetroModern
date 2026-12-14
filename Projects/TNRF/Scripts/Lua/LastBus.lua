-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/LastBus.lua
--  Description: Josh on the last service to Heron Estate.
-- =====================================================================================================================


local B={}
local pose,view,text,phase,checkpoint,move,music,estate
function B.bind(p,v,t,f,c,m,b,e)
    pose,view,text,phase,checkpoint,move,music,estate=p,v,t,f,c,m,b,e
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function cue(s,i) rm.audio.play(s.objects["bSound"..i]) end
local function press(k,b)
    return rm.input.wasKeyPressed(k) or rm.input.wasGamepadPressed(b)
end
local function cut(s,shot)
    s.bus.shot=shot
    phase(s,"coachShot")
end
local function play(s)
    s.bus.shot=nil
    phase(s,"coachWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end
local function stand(s,z,yaw)
    local o=s.objects
    s.x,s.z,s.yaw=0,z,yaw
    s.cool,s.swing,s.inv,s.walk,s.roll,s.stun,s.wave=0,0,0,0,0,0,0
    pose(o.hero,0,.058,z,0,yaw)
    pose(o.shade,0,.042,z)
    pose(o.arm1,-.297,1.49,0)
    pose(o.arm3,.297,1.49,0)
    pose(o.leg1,-.121,.957,0)
    pose(o.leg3,.121,.957,0)
end
function B.call(s,dt)
    local o,t=s.objects,s.clock
    local answer=s.phase=="talk"
    local a=answer and ease(t/1.1) or 0
    local ring=not answer and s.time%2.74<.78
    o.bLight.active=ring
    if not o.bKiosk.active then
        o.bKiosk.active=true
        pose(o.bKiosk,0,0,6.43)
        rm.audio.play(o.bRing)
    elseif not answer and s.time%2.74<dt then rm.audio.play(o.bRing) end
    o.bReceiver:getTransform().scale=Vec3(.86,.86,.86)
    pose(o.bReceiver,-.392+.339*a,1.59+.154*a,.14+1.486*a,-31*a,151*a,ring and 6*sin(t*61) or 0)
    pose(o.bCable,-.392+.339*a,1.37+.154*a,.14+1.486*a,74*a)
    o.bCable:getTransform().scale=Vec3(1,1+1.69*a,1)
    if answer then
        pose(o.hero,-.37,.054,8.12,0,164+4*sin(t*3))
        pose(o.shade,-.37,.052,8.12)
        o.arm1:getTransform().scale=Vec3(1,1-.52*a,1)
        pose(o.arm1,-.297,1.49,0,-76-42*a,0,-5*a)
        pose(o.arm3,.297,1.49,0,-8)
        pose(o.leg1,-.121,.957,0)
        pose(o.leg3,.121,.957,0)
        local close=ease((t-1.3)/4.1)
        view(s,2.66-close*.85,1.79,8.48-.66*close,-4,71+12*close)
        text(s,nil,t<1.23 and "MARCEL   Hello?" or t<3.74 and "JOSH PB   Been on this bus for hours." or
            t<5.26 and "MARCEL   Where's it going?" or "JOSH PB   Down.","ENTER / A   Next","HERON EXCHANGE")
    end
end
function B.clear(s)
    if s.objects.bKiosk.active then rm.audio.stop(s.objects.bRing) end
    s.objects.arm1:getTransform().scale=Vec3(1,1,1)
    s.objects.bKiosk.active=false
    s.objects.coach.active=false
    s.bus=nil
end
function B.start(s,n)
    local o=s.objects
    for _,k in ipairs({"zone1","raft","gate","friend","tool1","body0","foe","prize","pulse","warning","pad0","pad1","pad2"}) do o[k].active=false end
    o.arm1:getTransform().scale=Vec3(1,1,1)
    o.bKiosk.active=false
    rm.audio.stop(o.bRing)
    o.coach.active=true
    o.body1.active=true
    o.hero.active=true
    o.shade.active=true
    o.skyLight:setProperty("Light","intensity",1.28)
    rm.scene.setFog(Vec3(.055,.129,.163),12,58)
    local run=n==176
    s.bus={stage=n or 175,selected=1,drums=run and {2,2,2} or {0,2,1},
        turns={0,0,0},ease=0,elapsed=0,lives=3,wave=0}
    stand(s,run and -11.67 or 11.62,run and 0 or 180)
    music(s,run and 36 or 35)
    if n then play(s)
    else
        checkpoint(s,175,false)
        cue(s,4)
        cut(s,"saloon")
    end
end
local calls={7.2,.11,-6.71}
function B.step(s,dx,dz,dt)
    local x,z=s.x+dx*dt,s.z+dz*dt
    local function valid(u,v)
        if abs(u)>3.02 or v>13.54 or v< -13.83 then return false end
        if v< -12.91 and abs(u)<2.39 then return false end
        if abs(u)>1.39 and abs(v)<10.22 then return false end
        return true
    end
    if valid(x,s.z) then s.x=x end
    if valid(s.x,z) then s.z=z end
end
local function scene(s,dt)
    local o,h,t=s.objects,s.bus,s.time
    local intro=h.shot=="saloon"
    local running=h.stage==176
    local stairs=h.shot=="escape"
    o.hero.active=h.shot~="panel" and not (h.shot=="burst" and s.clock<2.38)
    o.shade.active=o.hero.active
    o.bRoof.active=intro and s.clock<4.41
    o.bRear.active=o.bRoof.active or running or stairs or s.z<7 or (intro and s.clock<8.17)
    o.bHatch.active=o.bRear.active and not (stairs and s.clock>2.5)
    o.bGlass.active=not running or s.z> -7
    o.bAlarm.active=running and sin(t*11)>0
    o.bGlint.active=h.shot=="panel"
    o.bCrank.active=h.shot=="burst" or running
    o.bCap.active=not running
    o.bFlood.active=running or h.shot=="burst"
    o.bStream.active=o.bFlood.active
    o.bFoam.active=h.wave>0
    h.wave=math.max(0,h.wave-dt)
    pose(o.bFoam,s.x,.31+h.wave*.27,s.z)
    pose(o.bDrizzle,.28*sin(t),1-(t*8)%2,0)
    pose(o.bWater,.24*sin(t*.66),.12*sin(t*1.61),.11*cos(t))
    pose(o.bCap,2.49,.79,-8.79,0,-16)
    pose(o.bHatch,0,stairs and 3.95*ease((s.clock-1)/1.54) or 0,0)
    pose(o.bGlint,(h.selected-2)*1.21,1.75,-13.46)
    h.ease=math.max(0,h.ease-dt)
    local height=running and .19+.44*ease(h.elapsed/18) or -.05+.25*ease((s.clock-2)/2)
    pose(o.bFlood,0,height,0)
    pose(o.bStream,0,height+.037,-(t*2.2)%1)
    for i=1,3 do
        local j=i-1
        local r=h.drums[i]-h.turns[i]*ease(h.ease/.25)
        pose(o["bNumber"..j],(i-2)*1.21,1.77,-13.73,r*120)
        o["bStar"..j].active=h.drums[i]==2
        o["bCase"..j].active=false
        o["bTrace"..j].active=false
    end

end
local skip="ENTER / A   Skip"
local function panel(s,act,cancel)
    local h=s.bus
    view(s,0,1.91,-10.21,-6)
    if cancel or rm.input.wasKeyPressed("Backspace") then play(s) return end
    local stick=rm.input.leftStick()
    if press("A","DpadLeft") or (stick<-.6 and not h.held) or rm.input.wasKeyPressed("Left") then h.selected=(h.selected+1)%3+1 end
    if press("D","DpadRight") or (stick>.6 and not h.held) or rm.input.wasKeyPressed("Right") then h.selected=h.selected%3+1 end
    h.held=abs(stick)>.34
    text(s,"RELEASE","Show three diamonds on each drum.\nEach switch turns two.","LEFT / RIGHT   Select    E / A   Turn    B   Back")
    if act and h.ease<=0 then
        h.ease=.25
        h.turns={0,0,0}
        for j=0,1 do
            local k=(h.selected+j-1)%3+1
            h.drums[k]=(h.drums[k]+1)%3
            h.turns[k]=1
        end
        cue(s,1)
        if h.drums[1]==2 and h.drums[2]==2 and h.drums[3]==2 then
            cue(s,0)
            cut(s,"burst")
            checkpoint(s,176,false)
        end
    end
end
local function film(s,dt,act,cancel)
    local h,o,t=s.bus,s.objects,s.clock
    local k=h.shot
    if k=="saloon" then
        local a=ease(t/4.41)
        if t<4.41 then
            view(s,12+3*a,2.38+4.58*a,24-13*a,-6-13*a,41+19*a,-5+7*a)
        elseif t<8.17 then
            view(s,-.71,1.71,9.47,-1,-162,3*sin(t))
            local listen=math.sin(math.pi*ease((t-4.41)/3.76))
            pose(o.hero,0,.058+.025*sin(t*4),11.62,0,180+26*listen)
            pose(o.arm1,-.297,1.49,0,-136*listen,0,-24*listen)
        else
            local b=ease((t-8.17)/4)
            pose(o.arm1,-.297,1.49,0)
            view(s,1.17*(1-b),1.7+3.16*b,12.94+4.1*b,-4-21*b,8*(1-b))
        end
        text(s,"THE NUMBER 23",t<4.41 and "MARCEL   Josh? Can you hear me?" or t<8.17 and "JOSH PB   Yeah. Lost you for a minute.\nThe stairs are under water." or "JOSH PB   Rear door needs a handle.\nThere's a release up front.",skip)
        if act or t>12.46 then stand(s,11.62,180) play(s) end
    elseif k=="panel" then panel(s,act,cancel)
    elseif k=="burst" then
        local a=ease((t-.44)/1.77)
        pose(o.bCrank,.06+.24*a,.88+.39*a,-13.08+1.09*a,0,0,a*270)
        if t<2.38 then view(s,1.48,1.8,-10.84,-16,31)
        else
            local b=ease((t-2.38)/3.8)
            view(s,-1.1*b,1.24+2.09*b,5-12*b,-5-9*b,-7*b,8*sin(t*4)*(1-b))
            pose(o.hero,0,.05,-11.73,0,180+180*ease((t-2.42)/1.41),-7*sin(t*6)*(1-b))
            pose(o.bCrank,.37,.91,-11.29,0,0,31)
            if not h.splash then h.splash=true cue(s,2) end
        end
        text(s,nil,t<2.38 and "JOSH PB   Got it!" or "MARCEL   Josh! Behind you!",skip)
        if act or t>6.17 then B.start(s,176) end
    elseif k=="sunk" then
        text(s,"UNDER WATER","Try the other side of the aisle.","ENTER / A   Retry")
        if act then B.start(s,176) end
    elseif k=="stop" then
        local i=h.stop
        local x=i==2 and 1.78 or -1.78
        view(s,x*.9,1.85,calls[i]+2.39,-7,-x*8)
        if i==2 and t>1.26 and not h.answer then cue(s,0) h.answer=true end
        local words={"JOSH PB   Still works.\nCome on, somebody hear it.","A second bell answers from outside.","FERRYMAN   Back door, lad!\nI'll bring the landing round."}
        text(s,"STOP REQUESTED",words[i],skip)
        if act or t>3.14 then play(s) end
    elseif k=="escape" then
        local a=ease(t/1.24)
        local b=ease((t-2.5)/2.41)
        pose(o.bCrank,0,1.16+3.95*ease((t-1)/1.54),14.28-1.13*(1-a),0,180,-a*720)
        local reach=1-ease((t-1.6)/.75)
        pose(o.arm3,.297,1.49,0,(-91+28*sin(t*11)*(1-a))*reach-70*sin(b*math.pi))
        pose(o.arm1,-.297,1.49,0,-61*sin(b*math.pi))
        pose(o.leg1,-.121,.957,0,27*sin(b*math.pi))
        pose(o.leg3,.121,.957,0,-41*sin(b*math.pi))
        pose(o.hero,0,.08+.26*b+sin(b*math.pi)*1.81,13.34+6.79*b,18*sin(b*math.pi),39*ease((t-5.11)/1.6))
        pose(o.shade,0,.32,20.13)
        o.shade.active=b>.82
        if t<2.5 then view(s,1.41,1.89,11.51,-9,154)
        else
            view(s,7.3-3*b,3.6-1.5*b,16.19+7*b,-13+6*b,81-27*b,-4+5*b)
            if not h.horn then h.horn=true cue(s,4) end
        end
        text(s,nil,t<2.5 and "JOSH PB   Come on. Come on..." or t<5.24 and "MARCEL   Jump!" or "JOSH PB   Next time I'm walking.",skip)
        if act or t>7.87 then
            B.clear(s)
            checkpoint(s,10,false)
            estate(s,10)
        end
    end
end

local function run(s,dt,act)
    local o,h=s.objects,s.bus
    local a=math.rad(s.yaw)
    pose(o.arm3,.297,1.49,0,-41,-11,6)
    pose(o.bCrank,s.x+.34*cos(a)+.39*sin(a),1.07+.071*abs(sin(s.walk)),s.z+.39*cos(a)-.34*sin(a),0,s.yaw,-72)
    if s.z> -11.51 or abs(s.x)>.1 then h.started=true end
    if h.started then h.elapsed=h.elapsed+dt end
    local age=h.elapsed
    local tip="W / STICK   Run     A / D   Dodge"
    local line="Get the handle to the rear door!"
    local danger=99
    for i=1,3 do
        local j=i-1
        local x=i==2 and .82 or -.82
        local gap=(age-j*1.73)
        local z=13.45-6.91*gap
        local bag=o["bCase"..j]
        local arrow=o["bTrace"..j]
        bag.active=gap>0 and z> -14
        pose(bag,x,.14+.42*ease(age/18)+.064*sin(s.time*6),z,6*sin(s.time*4),180,12*cos(s.time*4))
        local dist=z-s.z
        arrow.active=bag.active and dist>1 and dist<12
        pose(arrow,x,.31+.44*ease(age/18),s.z+1.53)
        if arrow.active and dist<danger then
            danger=dist
            line=x<0 and "Case on the right! Move left." or "Case on the left! Move right."
        end
        if bag.active and abs(dist)<.67 and abs(s.x-x)<1.02 and s.inv<=0 then
            h.lives=h.lives-1
            s.inv,s.stun=1.31,.47
            h.wave=.59
            s.z=math.max(-11.74,s.z-1.63)
            h.penalty=(h.penalty or 0)+1.12
            cue(s,2)
        end
    end
    local air=18-age-(h.penalty or 0)
    if air<=0 or h.lives==0 then cut(s,"sunk") return end
    if s.z>11.36 then
        tip="E / A   Fit handle"
        line="Emergency exit"
        if act then
            stand(s,13.34,0)
            cue(s,3)
            cut(s,"escape")
        end
    end
    view(s,s.x*.44,4.78,s.z-6.39,-24,180,1.6*sin(s.time*2.66))
    text(s,nil,line,tip,"AIR  "..math.ceil(air).."     HP  "..h.lives)
end
function B.update(s,dt,act,cancel)
    local h=s.bus
    dt=math.min(dt,.075)
    scene(s,dt)
    if h.shot then film(s,dt,act,cancel) return end
    if press("P","Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    local roll=cancel and h.stage==175
    move(s,dt,roll)
    if h.stage==176 then run(s,dt,act) return end
    view(s,s.x*.45,4.17,s.z+5.72,-22,0,1.3*sin(s.time*1.57))
    local line="Find the release at the front."
    local tip="WASD / STICK   Move"
    if s.z< -10.39 then
        if abs(s.x)<2 then
            tip="E / A   Inspect release"
            if act then
                stand(s,-11.73,180)
                cut(s,"panel")
            end
        else line="Move into the centre aisle." end
    else
        for i,z in ipairs(calls) do
            if abs(s.z-z)<1.22 then
                tip="E / A   Request stop"
                if act then
                    h.stop=i
                    cue(s,0)
                    cut(s,"stop")
                end
            end
        end
    end
    text(s,nil,line,tip,"JOSH PB    /    UPPER DECK")
end
return B
