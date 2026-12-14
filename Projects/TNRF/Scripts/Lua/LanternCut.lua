-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/LanternCut.lua
--  Description: Free navigation and rooftop rescues beyond the Heron sluice.
-- =====================================================================================================================



local R={}
local pose,view,text,phase,checkpoint,music,land
function R.bind(p,v,t,f,c,m,l)
    pose,view,text,phase,checkpoint,music,land=p,v,t,f,c,m,l
end
local cos,sin,abs,sqrt=math.cos,math.sin,math.abs,math.sqrt
local function clamp(x,a,b) return math.max(a,math.min(b,x)) end
local function ease(x)
    x=clamp(x,0,1)
    return x*x*(3-2*x)
end
local function dist(x,z) return sqrt(x*x+z*z) end
local function scale(o,x,y,z) o:getTransform().scale=Vec3(x,y or x,z or x) end
local function cue(s,i) rm.audio.play(s.objects["rCue"..i]) end
local function press(k,b) return rm.input.wasKeyPressed(k) or rm.input.wasGamepadPressed(b) end
local function held(k,key,b) return rm.input.isKeyDown(k) or rm.input.isKeyDown(key) or rm.input.isGamepadDown(b) end
local function cut(s,k)
    s.cut.shot=k
    phase(s,"rescue")
end
local function steer(s)
    s.cut.shot=nil
    phase(s,"launch")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end
local islands={{0,13},{-18,-13},{18,-13}}
local docks={{-40,9,"Chapel"},{40,9,"Wash house"},{0,-40,"Records"}}
local function aboard(h,i) return math.floor(h.mask/2^(i-1))%2==1 end
local function people(h)
    return (aboard(h,1) and 1 or 0)+(aboard(h,2) and 1 or 0)+(aboard(h,3) and 1 or 0)
end
local function moor(s,x,z)
    local h=s.cut
    s.x,s.z,s.yaw=x,z,180
    h.vx,h.vz,h.bank,h.speed=0,0,0,0
end
local function fog(map)
    if map then rm.scene.clearFog()
    else rm.scene.setFog(Vec3(.153,.186,.291),22,133) end
end
local function save(s)
    checkpoint(s,math.floor((s.cut.cat and 190 or 180)+s.cut.mask),false)
end
function R.clear(s)
    s.objects.relief.active=false
    s.cut=nil
end
function R.start(s,code)
    local o=s.objects
    local cat=code and code>=190 or s.water and s.water.cat or false
    local mask=code and code%10 or 0
    for _,k in ipairs({"zone1","gate","foe","friend","shade","tool1","body0","raft","warning","pulse",
            "pad0","pad1","pad2","mere","sight","shopFloor","works","rent"}) do o[k].active=false end
    s.water=nil
    o.relief.active=true
    o.hero.active=true
    o.body1.active=true
    o.skyLight:setProperty("Light","intensity",1.56)
    s.bonus=cat
    s.cut={mask=mask,cat=cat,map=false,age=0,ping=0,cool=0,shield=0,hit=0,hull=cat and 5 or 4,
        asleep={0,0,0},gate=mask==7 and 1 or 0,winch=0,lock=0}
    moor(s,0,42)
    fog(false)
    music(s,37)
    if code then steer(s) else
        save(s)
        cue(s,0)
        cut(s,"intro")
    end
end
local function throttle(s,dt)
    local h=s.cut
    local x,z=rm.input.leftStick()
    if dist(x,z)<.21 then x,z=0,0 end
    if held("W","Up","DpadUp") then z=-1 end
    if held("S","Down","DpadDown") then z=1 end
    if held("A","Left","DpadLeft") then x=-1 end
    if held("D","Right","DpadRight") then x=1 end
    local l=math.max(1,dist(x,z))
    local speed=(rm.input.isKeyDown("LeftShift") or rm.input.isGamepadDown("RightShoulder")) and 13.4 or 8.6
    local turn=1-math.exp(-dt*5.7)
    h.vx=h.vx+(x/l*speed-h.vx)*turn
    h.vz=h.vz+(z/l*speed-h.vz)*turn
    local function clear(u,v)
        if abs(u)>46 or v>44 or v< -56.3 then return false end
        for _,p in ipairs(islands) do
            if abs(u-p[1])<9.77 and abs(v-p[2])<10.36 then return false end
        end
        for _,p in ipairs(docks) do
            if abs(u-p[1])<6.96 and v<p[2]+5.89 and v>p[2]-10.31 then return false end
        end
        return true
    end
    if clear(s.x+h.vx*dt,s.z) then s.x=s.x+h.vx*dt else h.vx=0 end
    if clear(s.x,s.z+h.vz*dt) then s.z=s.z+h.vz*dt else h.vz=0 end
    h.speed=dist(h.vx,h.vz)
    local delta=0
    if h.speed>.49 then
        delta=(math.deg(math.atan(h.vx,h.vz))-s.yaw+180)%360-180
        s.yaw=s.yaw+delta*(1-math.exp(-dt*8))
    end
    h.bank=h.bank+(clamp(delta*.092,-7,7)-h.bank)*turn
end
local function passenger(s,i,x,y,z,yaw)
    local o=s.objects
    pose(o["rCaller"..(i-1)],x,y,z,0,yaw)
end
local function boat(s)
    local o,h,t=s.objects,s.cut,s.time
    local a=math.rad(s.yaw)
    local y=.067+.069*sin(t*2.64)+.04*h.speed/8
    pose(o.rBoat,s.x,y,s.z,-h.speed*.22+.84*sin(t*1.61),s.yaw,h.bank+1.35*sin(t*2.3))
    pose(o.rHelm,0,1.93,-.81,-16,0,-h.bank*9)
    pose(o.rMotor,0,.023*sin(t*44),0)
    o.rWake.active=h.speed>.92
    pose(o.rWake,0,.014*sin(t*7),-.43*cos(t*11))
    o.rFroth.active=h.speed>.46
    pose(o.rFroth,s.x-4.28*sin(a),.01+.091*sin(11*t),s.z-4.28*cos(a),0,s.yaw)
    pose(o.hero,s.x-1.16*sin(a),y+.79,s.z-1.16*cos(a),2.41*sin(t*3),s.yaw,h.bank)
    pose(o.arm1,-.297,1.49,0,-53+h.bank)
    pose(o.arm3,.297,1.49,0,-53-h.bank)
    pose(o.leg1,-.121,.957,0,8)
    pose(o.leg3,.121,.957,0,-8)
    for i=1,3 do
        if aboard(h,i) then
            local u=i==1 and -.63 or i==3 and .63 or 0
            local v=i==2 and 2.1 or 1.35
            passenger(s,i,s.x+sin(a)*v+cos(a)*u,y+(i==2 and .78 or .99),s.z+cos(a)*v-sin(a)*u,s.yaw+u*35)
        end
    end
end
local function world(s)
    local o,h,t=s.objects,s.cut,s.time
    pose(o.rCloud,s.x*.41,0,s.z*.39)
    pose(o.rRain,s.x,1.4-(t*9)%2,s.z)
    pose(o.rRipples,.61*cos(t*.83),.01*sin(t*2),.34*sin(t))
    pose(o.rWall,0,9.53*h.gate,0)
    pose(o.rPortal,0,.09,-55,0,t*29)
    o.rPortal.active=h.mask==7
    o.rGangway.active=false
    o.rCompass.active=h.map
    pose(o.rCompass,s.x,3.1,s.z,0,s.yaw)
    o.rRain.active=h.shot~="wharf"
    for _,i in ipairs({0,2}) do
        for j=0,1 do pose(o["rLeg"..i..j],(j-.5)*.288,.7,0) end
    end
    pose(o.rHand,.26,1.08,0,0,0,aboard(h,1) and -46 or 68+39*sin(t*5))
    pose(o.rShawl,-.14,1.03,.334,0,0,9+7*sin(t*3))
    pose(o.rTail,0,.56,-.67,0,43*sin(t*12))
    pose(o.rEars,0,1.11,.31,6*sin(t*3))
    pose(o.rBook,.34,.79,.23,-17,0,21)
    o.rTow.active=not aboard(h,2)
    local tow=h.shot=="winch" and h.winch or 0
    pose(o.rTow,40,.11+.056*sin(t*3),12.67+tow*.71)
    o.rLine.active=h.shot=="winch"
    pose(o.rLine,40,.44,12.94+tow*.71)
    scale(o.rLine,1,1,2.23-tow*.71)
    o.rGauge.active=h.shot=="winch"
    o.rNeedle.active=o.rGauge.active
    pose(o.rGauge,40,2.94,13.02)
    pose(o.rSignal,0,.91,-38)
    pose(o.rEye,0,0,-38,0,61*sin(h.age*1.37))
    o.rEye.active=not aboard(h,3) and h.shield<=0
    o.rScan.active=h.ping>0
    pose(o.rScan,h.px or s.x,.21,h.pz or s.z)
    scale(o.rScan,.18+(1-h.ping)*16)
    for i,p in ipairs(docks) do
        local j=i-1
        local done=aboard(h,i)
        o["rCaller"..j].active=not (done and (h.shot=="bells" or h.shot=="winch" or h.shot=="ledger"))
        o["rDeck"..j].active=h.map or s.z>p[2]-8 or s.z<p[2]-23 or abs(s.x-p[1])>8
        o["rFlag"..j].active=done
        pose(o["rFlag"..j],p[1]+3,.91,p[2])
        local marker=o["rMark"..j]
        marker.active=not done and (h.map or not h.shot)
        pose(marker,p[1],(h.map and 8 or 7.39)+.31*sin(t*2),p[2]+2, h.map and -90 or 0,0,8*sin(t*3))
        scale(marker,h.map and 2.18 or 1)
        if not done then
            passenger(s,i,p[1]+(i==3 and 1.32 or (i==1 and h.shot=="bells") and -1.14 or 0),i==2 and .33+.056*sin(t*3) or .83,p[2]+(i==2 and 3.67+tow*.71 or 1.21),15*sin(t*2))
        end
        o["rBell"..j].active=h.shot=="bells"
        o["rChime"..j].active=false
        local q=islands[i]
        o["rHomes"..j].active=h.map or abs(s.x-q[1])>10 or s.z>q[2]-9 or s.z<q[2]-24
    end
    boat(s)
end

local function ping(s)
    local h=s.cut
    if h.cool>0 then return end
    h.ping,h.cool,h.px,h.pz=1,2.24,s.x,s.z
    cue(s,0)
    if dist(s.x,s.z+38)<21 then h.shield=5.41 end
end
local function water(s,dt)
    local h,o=s.cut,s.objects
    for i=1,3 do
        local j=i-1
        local a=h.age*(.87+j*.106)+i
        local x=(i==3 and 0 or i==1 and -26 or 26)+5.6*sin(a)
        local z=(i==3 and -26 or 24)+2.48*cos(a)
        if h.ping>0 and dist(x-h.px,z-h.pz)<(1-h.ping)*16 then h.asleep[i]=5 end
        local sleep=h.asleep[i]>0
        local b=(h.age+i*.79)%4
        pose(o["rGuard"..j],x,.13+.11*sin(4*a),z,0,math.deg(math.atan(cos(a),-sin(a))),sleep and 92 or 7*sin(a*3))
        pose(o["rRing"..j],x,.077,z)
        pose(o["rWave"..j],x,.047,z,0,h.age*47)
        pose(o["rSparks"..j],x,.14,z,0,h.age*116)
        o["rSparks"..j].active=sleep
        o["rRing"..j].active=not sleep and b>2.22
        o["rWave"..j].active=not sleep and b>3.43
        if dt>0 and not sleep and b>3.43 and dist(s.x-x,s.z-z)<4.76 and h.hit<=0 then
            h.hull=h.hull-1
            h.hit=1.42
            cue(s,1)
            if h.hull==0 then cut(s,"grounded") end
        end
        h.asleep[i]=math.max(0,h.asleep[i]-dt)
    end
end
local function sail(s,dt,act)
    local h,o=s.cut,s.objects
    if press("Tab","LeftShoulder") then
        h.map=not h.map
        fog(h.map)
    end
    if h.map then
        view(s,0,156,-3,-89.94)
        water(s,0)
        text(s,nil,nil,"1 Chapel     2 Wash house     3 Records      TAB / LB   Return","LANTERN CUT   /   "..people(h).." OF 3")
        if act then h.map=false fog(false) end
        return
    end
    h.age=h.age+dt
    for _,k in ipairs({"cool","hit","ping","shield","lock"}) do h[k]=math.max(0,h[k]-dt) end
    throttle(s,dt)
    local dip=math.min(1,h.hit*3)
    view(s,s.x,9.72+h.speed*.14,s.z+12.3,-32,0,-h.bank*.33+dip*3*sin(h.age*31))
    local line="Find the three flares."
    local tip="E / A   Sonar    SHIFT / RB   Boost    TAB / LB   Map"
    local best,closest=999,0
    for i,p in ipairs(docks) do
        if not aboard(h,i) then
            local d=dist(s.x-p[1],s.z-p[2]-8)
            if d<best then best,closest=d,i end
        end
    end
    local sweep=math.abs(math.deg(math.atan(s.x,s.z+38))-61*sin(h.age*1.37))
    local danger=not aboard(h,3) and h.shield<=0 and dist(s.x,s.z+38)<21
    if press("Q","North") then ping(s) end
    if h.mask==7 then
        line="Take everyone to the north shutter."
        if s.z< -51.1 and abs(s.x)<5.36 then
            line="E / A   Tie up at Mere Mart"
            if act then
                moor(s,0,-54)
                cue(s,3)
                cut(s,"wharf")
                return
            end
        elseif act then ping(s) end
    else
        local p=docks[closest]
        local dx,dz=p[1]-s.x,p[2]+8-s.z
        local dir=abs(dx)>abs(dz) and (dx>0 and "EAST" or "WEST") or (dz<0 and "NORTH" or "SOUTH")
        line=p[3].."   "..dir.."   "..math.floor(best).." m"
        if best<5.14 then
            local jam=closest==3 and h.shield<=0
            line=jam and "E / A   Jam the searchlight" or "E / A   Moor at "..p[3]
            if act then
                if jam then ping(s)
                else
                    moor(s,p[1],p[2]+8)
                    h.pick,h.winch,h.round,h.input,h.beat,h.blink,h.wrong=closest,0,1,1,0,0,false
                    if closest==1 then cut(s,"bells")
                    elseif closest==2 then cue(s,4) cut(s,"winch")
                    else cut(s,"ledger") end
                    return
                end
            end
        elseif act then ping(s) end
    end
    if danger and h.shield<=0 then
        if sweep<15 and h.lock<=0 and dist(s.x,s.z+38)<16.6 then
            h.lock=1.21
            h.vx,h.vz=0,0
            s.z=math.min(-23.3,s.z+5.7)
            cue(s,1)
        end
        if closest~=3 or best>=5.14 then line="E / A   Jam the Landlord's light!" end
    end
    if h.cool>0 and best>=5.14 then tip="Sonar charging     SHIFT / RB   Boost    TAB / LB   Map" end
    water(s,dt)
    if h.hit>1 then line="Electric tench! Sonar stuns them." end
    text(s,nil,line,tip,"ABOARD  "..people(h).."/3     HULL  "..h.hull)
end
local function collect(s)
    local h=s.cut
    if not aboard(h,h.pick) then
        h.mask=math.floor(h.mask+2^(h.pick-1))
        save(s)
        cue(s,3)
    end
    cut(s,"board")
end
local songs={{1,3,2},{2,1,2,3,1}}
local function chimes(s,dt,cancel)
    local o,h,t=s.objects,s.cut,s.clock
    local song=songs[h.round]
    local k=math.floor((t-.82)/.69)+1
    local ready=k>#song
    if k~=h.beat and k>=1 and k<=#song then
        h.beat=k
        h.note=song[k]
        h.blink=.52
        rm.audio.play(o["rPitch"..(h.note-1)])
    end
    if ready then
        local x,z=rm.input.leftStick()
        local stick=dist(x,z)>.61
        local n
        if press("A","DpadLeft") or rm.input.wasKeyPressed("Left") then n=1
        elseif press("W","DpadUp") or rm.input.wasKeyPressed("Up") then n=2
        elseif press("D","DpadRight") or rm.input.wasKeyPressed("Right") then n=3
        elseif stick and not h.stick then n=abs(x)>abs(z) and (x<0 and 1 or 3) or 2 end
        h.stick=stick
        if n then
            h.note,h.blink=n,.49
            if song[h.input]==n then
                rm.audio.play(o["rPitch"..(n-1)])
                h.input=h.input+1
                h.wrong=false
                if h.input>#song then
                    if h.round==2 then collect(s) return end
                    h.round,h.input,h.beat,s.clock=2,1,0,0
                end
            else
                s:sound("thunder")
                h.input,h.beat,s.clock,h.wrong=1,0,0,true
            end
        end
    end
    h.blink=math.max(0,h.blink-dt)
    for i=1,3 do
        local x=-40+(i-2)*2.21
        local flash=h.note==i and h.blink>0
        pose(o["rBell"..(i-1)],x,3.49,10.87,0,0,flash and 24*sin(h.blink*11) or 0)
        pose(o["rChime"..(i-1)],x,3.49,10.86)
        o["rChime"..(i-1)].active=flash
    end
    view(s,-40,4.02,17.61,-12)
    o.hero.active=false
    o.rBoat.active=false
    text(s,"MABEL    "..h.round.." / 2",ready and "Your turn   "..(h.input-1).." / "..#song or
        h.wrong and "Listen. Once more, together." or "Play it back so I know you're real.",
        "A   Left     W   Middle     D   Right     B   Leave")
    if cancel or rm.input.wasKeyPressed("Backspace") then steer(s) end
end
local function tow(s,act,cancel)
    local h,o,t=s.cut,s.objects,s.clock
    local speed=1.56+h.winch*.23
    local offset=-1.96*cos(t*speed)
    view(s,40,3.47,20.73,-14)
    pose(o.rNeedle,40+offset,2.94,13.25)
    o.hero.active=false
    o.rBoat.active=false
    text(s,"CRUMPET    "..h.winch.." / 3",abs(offset)<.78 and "E / A   Pull!" or "Pull when the marker is in the middle.","E / A   Winch     B   Leave")
    if act then
        if abs(offset)<.78 then
            h.winch=h.winch+1
            cue(s,2)
            s.clock=0
            if h.winch==3 then collect(s) end
        else
            h.winch=math.max(0,h.winch-1)
            s.clock=0
            cue(s,1)
        end
    end
    if cancel or rm.input.wasKeyPressed("Backspace") then steer(s) end
end
local function film(s,dt,act,cancel)
    local o,h,t=s.objects,s.cut,s.clock
    local k=h.shot
    local skip="ENTER / A   Skip"
    if k=="intro" then
        local a=ease(t/5.16)
        view(s,-36+25*a,8-4.7*a,31+11*a,-13+7*a,-11-79*a,-4+5*a)
        if t>5.16 then
            local b=ease((t-5.16)/4.41)
            view(s,5.1*(1-b),3.1+6.62*b,48.16+6.14*b,-12-20*b,42*(1-b))
        end
        text(s,"LANTERN CUT",t<4.91 and "FERRYMAN   Three flares beyond the lock.\nMy boat's yours. Bring them home." or "JOSH PB   The scanner's picking up fish.\nFERRYMAN   Give 'em a ping. It stuns 'em.",skip)
        if act or t>10.21 then steer(s) end
    elseif k=="grounded" then
        text(s,"HULL BREACHED","Everyone aboard is safe.","E / A   Relaunch")
        if act then R.start(s,(h.cat and 190 or 180)+h.mask) end
    elseif k=="bells" then chimes(s,dt,cancel)
    elseif k=="winch" then tow(s,act,cancel)
    elseif k=="ledger" then
        view(s,3.11,2.79,-35.68,-6,28)
        text(s,"LEN",t<3.7 and "He charged me for the view.\nThat's my roof we're standing on." or "I kept the rent book. Every last name.\nGet me to the loading bay.",skip)
        if act or t>7.73 then collect(s) end
    elseif k=="board" then
        local i=h.pick
        local p=docks[i]
        local a=ease((t-.56)/2.4)
        local side=i==1 and 1 or -1
        if i==2 then
            local leap=ease(t/1.52)
            passenger(s,i,40,.36+.51*leap+.83*sin(leap*math.pi),14.5+.4*leap,116*leap)
            view(s,43.31,2.31,13.61-.81*a,-14,111+12*a)
        else
            local dx=i==3 and 1.32 or -1.14
            local step=sin(a*math.pi*8)
            local walk=sin(a*math.pi)
            local x=p[1]+dx*(1-ease(a*3))+.63*side*ease(a*3)
            passenger(s,i,x,.86+.19*a+.077*abs(step),p[2]+1.21+a*5.44,side*(32*walk+14*a))
            o.rGangway.active=t<3.33
            pose(o.rGangway,p[1]+.63*side,.846,p[2]+2.45,-2.8)
            scale(o.rGangway,1,1,.06+ease(t/.49))
            for j=0,1 do pose(o["rLeg"..(i-1)..j],(j-.5)*.288,.7,0,(j-.5)*66*step) end
            view(s,p[1]+side*(5.38-1.9*a),3.17,p[2]+6.7+4.16*a,-11,side*(47-13*a))
        end
        text(s,i==1 and "MABEL" or i==2 and "JOSH PB" or "LEN",
            i==1 and "My husband rang that every Sunday.\nI thought I'd heard it for the last time." or i==2 and "You're all right, mate.\nLook at you. Still dry behind the ears." or "His name's in here too.\nHe's charging himself rent.",skip)
        if act or t>5.61 then
            if h.mask==7 then cue(s,2) cut(s,"gate") else steer(s) end
        end
    elseif k=="gate" then
        h.gate=ease(t/3.28)
        view(s,-4+h.gate*3,2.12,-47-5*h.gate,14-7*h.gate,-15+12*h.gate)
        text(s,"MERE MART","FERRYMAN   Bay's clear. Round the back\nof Records. Mind the sides.",skip)
        if act or t>4.32 then h.gate=1 steer(s) end
    elseif k=="wharf" then
        local a=ease(t/4.8)
        moor(s,0,-54-20.4*a)
        boat(s)
        view(s,2.81-2*a,4.36-1.36*a,-45-21*a,-9+14*a,16-11*a)
        text(s,"NIGHT ENTRANCE","MABEL   You get the pumps going.\nWe'll get everyone upstairs.",skip)
        if act or t>5.32 then
            local code=h.cat and 210 or 200
            R.clear(s)
            checkpoint(s,code,false)
            land(s,code)
        end
    end
end
function R.update(s,dt,act,cancel)
    dt=math.min(.075,dt)
    local h,o=s.cut,s.objects
    o.hero.active=true
    o.rBoat.active=true
    if h.shot then
        water(s,0)
        world(s)
        film(s,dt,act,cancel)
        return
    end
    if press("P","Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    sail(s,dt,act)
    world(s)
end
return R
