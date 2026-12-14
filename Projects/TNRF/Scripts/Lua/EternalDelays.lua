-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/EternalDelays.lua
--  Description: Marcel, Early Access Village and the last release candidate.
-- =====================================================================================================================

local M={}
local pose,view,text,phase,checkpoint,move,music
function M.bind(p,v,t,f,c,m,b)
    pose,view,text,phase,checkpoint,move,music=p,v,t,f,c,m,b
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.mountain.shot=key
    phase(s,"mountainShot")
end
local function keep(s,n)
    s.mountain.stage=math.floor(n)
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
    phase(s,"mountainWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end

function M.clear(s)
    s.objects.peaks.active=false
    s.mountain=nil
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function size(o,v) o:getTransform().scale=Vec3(v,v,v) end


local function has(flags,bit) return math.floor(flags/bit)%2==1 end
local function tap(s)
    s.swing=.32
    s.cool=.44
    cue(s,"mType")
end
function M.ground(s)
    if s.mountain.stage>=137 then return 0 end
    return math.max(0,math.min(4,(18-s.z)*.25))
end
local function setFloor(s,x,z)
    stand(s,x,z)
    local y=M.ground(s)
    pose(s.objects.hero,x,.057+y,z,0,180)
    pose(s.objects.shade,x,.07+y,z)
    view(s,x,5+y,z+7,-21)
end
local function keyboard(s)
    local h,o=s.mountain,s.objects
    if not o.mBoard.active then return end
    local a=math.rad(s.yaw)
    local swing=sin(s.swing*9.817)
    local radius=.47+swing*.91
    local y=M.ground(s)+1.09+.09*sin(s.walk)+swing*.38
    pose(o.mBoard,s.x+radius*sin(a),y,s.z+radius*cos(a),-21-99*swing,s.yaw,8*sin(s.time*3))
    pose(o.arm1,-.297,1.49,0,-47-swing*51,0,-6)
    pose(o.arm3,.297,1.49,0,-47-swing*51,0,6)
end
local function hurt(s)
    if s.inv>0 then return end
    s.hearts=s.hearts-1
    cue(s,"mThud")
    s.stun,s.inv=s.mountain.stage>=137 and 0 or .17,1.23
    if s.hearts<=0 then shoot(s,"retry") end
end
local function world(s)
    local h,o,t=s.mountain,s.objects,s.time
    pose(o.mCloud,1.39*sin(t*.23),.49*sin(t*.37),0)
    pose(o.mDawn,0,0,math.min(0,s.z+6))
    pose(o.mWind,2.36*cos(t*.71),1.6*sin(t*.83),1.3*cos(t*.84))
    if h.stage<137 then
        pose(o.mDesk,0,1.117,32.21,-11)
        pose(o.mPort,0,.058,31)
        pose(o.mGlance,0,1.92+.066*sin(t*3),31,0,14*sin(t*2),7*cos(t*1.5))
        pose(o.mWest,-5.91,.046,35,0,64+14*sin(t*1.19))
        pose(o.mEast,5.91,.046,35,0,-67+11*sin(t*1.66))
        for i=0,1 do
            local x=i==0 and -9 or 9
            local open=has(h.flags,2^i)
            local repaired=has(h.flags,2^(i+2))
            o["mSpan"..i].active=open
            pose(o["mSpan"..i],x,0,0)
            o["mCap"..i].active=h.health[i]==0 and not repaired
            pose(o["mCap"..i],x,5.16+.18*sin(t*3),-1.36,0,t*51)
            o["mShell"..i].active=not repaired and h.health[i]>0
            o["mWeevil"..i].active=not repaired and h.health[i]>0
            if o["mShell"..i].active then
                local j=h.time[i]
                local leap=j>1.82 and j<2.56 and sin(math.pi*(j-1.82)/.74) or 0
                local angle=math.deg(math.atan(s.x-x,s.z+1.36))
                local y=4.14+.07*sin(t*5)+leap*2.28
                pose(o["mShell"..i],x,y+1.27,-1.36,0,angle,8*sin(t*6))
                pose(o["mWeevil"..i],x,y,-1.36,-18*leap,angle)
            end
        end
    end
end
local function bridges(s,n)
    local o,h=s.objects,s.mountain
    h.flags=math.max(0,n-121)
    h.health={[0]=3,3}
    h.time={[0]=0,0}
    o.mTown.active=true
    o.mDesk.active=n==120
    o.mBoard.active=n>120
    o.mCab.active=h.flags==15
    pose(o.mCab,0,4,-8.6)
    o.mAim0.active=false
    o.mAim1.active=false
    music(s,25)
    if h.flags>=4 then setFloor(s,0,-1.4)
    elseif h.flags>0 then setFloor(s,0,21)
    else setFloor(s,0,n==120 and 41 or 34) end
    if n==120 then shoot(s,"ascent") else play(s) end
end
local function upgrade(s,bit)
    local h=s.mountain
    if not has(h.flags,bit) then
        h.flags=h.flags+bit
        keep(s,121+h.flags)
        cue(s,"mMake")
    end
end
local function townBounds(s,x,z)
    local h=s.mountain
    if z>43 or z< -8.92 then return false end
    if z>18.29 then
        if z>25.39 and abs(x)>6.89 then return false end
        if abs(x)>12.11 or (abs(x)<2.36 and abs(z-32)<1.21) then return false end
        if abs(abs(x)-5.91)<.76 and abs(z-35)<.93 then return false end
        return true
    end
    if z<1.74 then
        if z< -5.23 then return abs(x)<1.85 and h.flags==15 end
        if abs(x)>12 then return false end
        local i=x<0 and 0 or 1
        return has(h.flags,2^(i+2)) or h.health[i]==0 or (abs(x)-9)^2+(z+1.36)^2>4.45
    end
    return (has(h.flags,1) and abs(x+9)<1.74) or (has(h.flags,2) and abs(x-9)<1.74)
end
local function village(s,dt,act,cancel)
    local o,h=s.objects,s.mountain
    move(s,dt,cancel)
    local y=M.ground(s)
    local a=ease((28-s.z)/8)
    view(s,s.x*.886,4.04+y+a*2.3,s.z+6.63+a,-17-12*a)
    local hint="E / A   Talk      SHIFT / B   Roll"
    local tip="Speak to the porter behind the desk."
    local title="EARLY ACCESS VILLAGE"
    if near(s,0,32,2.91) then
        tip="E / A   Ask the porter"
        if act then
            cue(s,"voice6")
            shoot(s,h.stage==120 and "keys" or "clerk")
        end
    elseif near(s,-5.91,35,2.42) or near(s,5.91,35,2.42) then
        tip="E / A   Ask when the lift opens"
        if act then shoot(s,s.x<0 and "west" or "east") end
    elseif h.stage>120 then
        local count=(has(h.flags,4) and 1 or 0)+(has(h.flags,8) and 1 or 0)
        title="HP "..s.hearts.."    LIFT KEYS    "..count.." / 2"
        hint="E / A   Build or swing      SHIFT / B   Roll"
        if s.z>18.29 then
            tip="Build the ramps at COPY and PASTE."
            if h.flags>0 then tip="Walk up a completed ramp." end
        else
            tip=count==2 and "Ride the lift in the middle." or "Free the keys from the bugs."
        end
        for i=0,1 do
            local x=i==0 and -9 or 9
            local open=has(h.flags,2^i)
            if not open and (near(s,x,20.81,2.36) or near(s,x,-1.36,5)) then
                tip="E / A   Complete the "..(i==0 and "west" or "east").." ramp"
                if act then
                    h.lane=i
                    upgrade(s,2^i)
                    shoot(s,"build")
                    return
                end
            end
            local ring=o["mAim"..i]
            ring.active=false
            if open and not has(h.flags,2^(i+2)) then
                if h.health[i]>0 and near(s,x,-1.36,6.26) then
                    h.time[i]=(h.time[i]+dt)%3.52
                    local j=h.time[i]
                    local close=near(s,x,-1.36,4.52)
                    tip="BUG   "..h.health[i].."    Swing before it jumps."
                    if j>1.71 and j<2.71 then
                        ring.active=true
                        pose(ring,x,4.29,-1.36)
                        size(ring,4.63)
                        tip="Roll through the landing!"
                        if j>2.5 and close then hurt(s) end
                    elseif (act or rm.input.wasKeyPressed("Space")) and close and s.cool==0 then
                        tap(s)
                        h.health[i]=h.health[i]-1
                        if h.health[i]==0 then cue(s,"mFound") end
                    end
                elseif h.health[i]<=0 and near(s,x,-1.36,3.92) then
                    tip="E / A   Take the "..(i==0 and "COPY" or "PASTE").." key"
                    if act then
                        upgrade(s,2^(i+2))
                        if h.flags==15 then
                            o.mCab.active=true
                            shoot(s,"arrive")
                        end
                    end
                end
            end
        end
        if h.flags==15 and near(s,0,-7.4,2.87) then
            tip="E / A   Take the last lift"
            if act then
                o.mBoard.active=false
                setFloor(s,0,-8.6)
                cue(s,"mMake")
                shoot(s,"ride")
            end
        end
    end
    text(s,nil,tip,hint,title)
end

-- A road exists in exactly one edition. Both collision and artwork use the same colour.
local roads={{0,20,-10,20,0},
    {-10,20,-10,10,1},
    {0,20,0,10,1},
    {0,20,10,20,0},
    {10,20,10,10,0},
    {-10,10,0,10,0},
    {-10,10,-10,0,1},
    {0,10,10,10,1},
    {10,10,10,0,0},
    {0,10,0,0,1},
    {-10,0,0,0,0},
    {0,0,10,0,1},
    {0,0,0,-10,0},
    {-10,0,-10,-10,1},
    {10,0,10,-10,1},
    {-10,-10,0,-10,0},
    {0,-10,10,-10,1}}
local archive={{-10,10},{10,0},{-10,-10}}
local function island(x,z)
    return abs(x)<=12.16 and z>=-12.16 and z<=22.16 and
        abs((x+5)%10-5)<=2.16 and abs((z+5)%10-5)<=2.16
end
function M.bounds(s,x,z)
    local h=s.mountain
    if h.stage<137 then return townBounds(s,x,z) end
    if h.stage>=146 then return abs(x)<10.42 and z>=-4 and z<9.51 end
    if island(x,z) then return true end
    if h.disks==7 and z< -10 then
        if z> -16.6 then return abs(x)<1.77 end
        return abs(x)<4.13 and z> -25 and (abs(x)>2 or abs(z+22)>1.11)
    end
    for _,r in ipairs(roads) do
        if h.mode==r[5] and abs(x-(r[1]+r[3])*.5)<(r[1]==r[3] and 1.06 or 5)
            and abs(z-(r[2]+r[4])*.5)<(r[2]==r[4] and 1.06 or 5) then return true end
    end
    return false
end
local function editions(s)
    local o,h,t=s.objects,s.mountain,s.time
    o.mGold.active=h.mode==0
    o.mBlue.active=h.mode==1
    pose(h.mode==0 and o.mGold or o.mBlue,0,-2*ease(h.lift/.29),0)
    o.mGate.active=h.disks<7
    pose(o.mGate,0,0,-14)
    pose(o.mTape,0,0,-22)
    pose(o.mCursor,1.11*sin(t*2),2.12,-21.19)
    local count=0
    for i=0,2 do
        local p=archive[i+1]
        local found=has(h.disks,2^i)
        if found then count=count+1 end
        local disk=o["mLeaf"..i]
        disk.active=not found
        pose(disk,p[1],1.57+.18*sin(t*3),p[2],0,37*sin(t*2),9*cos(t))
        pose(o["mStamp"..i],p[1],.16,p[2],0,t*21)
        o["mLock"..i].active=not found
        pose(o["mLock"..i],(i-1)*1.41,2.51,-13.59)
        local x,z=0,0
        if i==0 then x,z=-5,10+3.28*sin(t*2)
        elseif i==1 then x,z=10+3.18*cos(t*2.37),5
        else x,z=-10+3.31*sin(t*2.42),-5 end
        pose(o["mFloat"..i],x,1+.18*sin(t*4),z,0,0,t*137)
        if s.phase=="mountainWalk" and near(s,x,z,1.18) then hurt(s) end
    end
    return count
end
local function maze(s,dt,act,cancel)
    local o,h=s.objects,s.mountain
    move(s,dt,cancel)
    h.lift=math.max(0,h.lift-dt)
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then h.map=not h.map end
    if h.map then view(s,0,48,6,-90)
    else view(s,s.x*.82,10.1,s.z+7,-49) end
    for i,p in ipairs(archive) do
        if not has(h.disks,2^(i-1)) and near(s,p[1],p[2],1.69) then
            h.disks=h.disks+2^(i-1)
            keep(s,137+h.disks)
            cue(s,"mFound")
        end
    end
    local count=editions(s)
    if s.phase~="mountainWalk" then return end
    local hint="TAB / LB   Map      SHIFT / B   Roll"
    local tip="Cross to a platform to switch roads."
    if s.z< -12.16 then tip="Listen to the recording in the archive." end
    if near(s,0,-22,3.44) then
        tip="E / A   Play the recording"
        if act then
            keep(s,145)
            cue(s,"mCall")
            shoot(s,"tape")
        end
    elseif island(s.x,s.z) then
        if act then
            h.mode,h.lift=1-h.mode,.29
            cue(s,"mType")
        end
        tip=h.mode==0 and "E / A   Switch to blue" or "E / A   Switch to gold"
        if count==3 then hint="The archive gate is open to the north." end
    end
    if h.map then hint="TAB / LB   Close map" end
    text(s,nil,not h.map and tip or nil,hint,"HP "..s.hearts.."    BACKUPS   "..count.." / 3")
end
function M.start(s,n)
    local o=s.objects
    for _,k in ipairs({"zone6","foe","gate","pad0","pad1","pad2","tool6","friend",
        "mTown","mScope","mLaunch","mAfter","mExit","mMore","mSmoke","mWave","mStars",
        "mPortion0","mPortion1","mTarget0","mTarget1"}) do o[k].active=false end
    o.skyLight:setProperty("Light","intensity",1.42)
    o.peaks.active=true
    o.hero.active=true
    o.shade.active=true
    o.body0.active=true
    o.mBoard.active=true
    rm.scene.setFog(Vec3(.65,.42,.57),26,174)
    s.hearts=s.bonus and 6 or 5
    s.mountain={stage=n}
    local h=s.mountain
    if n<137 then bridges(s,n)
    elseif n<146 then
        music(s,26)
        h.mode,h.lift,h.disks=0,0,math.min(7,n-137)
        o.mScope.active=true
        setFloor(s,0,n==145 and -20 or 20)
        shoot(s,n==145 and "tape" or "scope")
        if n>137 and n<145 then play(s) end
    else
        music(s,27)
        o.mLaunch.active=true
        h.hp={[0]=2,2}
        h.turn,h.beat,h.round=0,0,1
        setFloor(s,0,7)
        shoot(s,"boot")
    end
    world(s)
end
local function machine(s)
    local o,h,t=s.objects,s.mountain,s.time
    local fall=h.fall or 0
    local y=-fall*3.31+.12*sin(t*3)
    local speed=1-fall
    pose(o.mBeast,0,y,-11)
    pose(o.mEyes,.39*s.x/10,4.77+y+.12*sin(t*2),-7.75,0,0,fall*15)
    pose(o.mWheel,0,1.44+y,-7.8,0,0,speed*t*87)
    pose(o.mFanL,-3.84,3.54+y,-8.42,0,0,speed*t*258)
    pose(o.mFanR,3.84,3.54+y,-8.42,0,0,-speed*t*258)
    for i=0,1 do
        local x=i==0 and -5.5 or 5.5
        local active=h.round==1 and h.turn==i
        local b=h.beat
        local down=active and ease((b-1.41)/.19)*(1-ease((b-3.49)/.51)) or 0
        local rest=h.round~=1 or h.hp[i]==0
        local dy=rest and -5 or (2.94+sin(t*3+i)*.23+(active and ease(b/1.3)*2 or 0))*(1-down)
        pose(o["mCrush"..i],x,.09+dy,2,0,0,rest and 24 or 0)
        pose(o["mArm"..i],0,dy*.76,0)
        local ring=o["mTarget"..i]
        ring.active=active and b<1.74
        pose(ring,x,.21,2)
        size(ring,2.91)
    end
    o.mExit.active=h.round==3
    o.mMore.active=h.round==3
    pose(o.mExit,-4,.11+.11*sin(t*3),2)
    pose(o.mMore,4,.11+.11*cos(t*3),2)
end
local function foundry(s,dt,act,cancel)
    local h,o=s.mountain,s.objects
    move(s,dt,cancel)
    local tip,hint,title
    h.beat=h.beat+dt
    local b=h.beat
    local shake=0
    if h.round==1 then
        local i=h.turn
        local x=i==0 and -5.5 or 5.5
        if b>=1.6 and not h.struck then
            h.struck=true
            cue(s,"mThud")
            if near(s,x,2,2.91) then hurt(s) end
        end
        if b>=1.6 and b<1.92 then shake=.25*sin(b*57) end
        if b>=1.6 and b<3.49 then
            tip="E / A   Hit the grounded fist!"
            if act and near(s,x,2,4.14) and s.cool==0 and s.stun==0 then
                tap(s)
                h.hp[i]=h.hp[i]-1
                if h.hp[i]==0 then
                    cue(s,"mMake")
                    h.beat=4
                end
            end
        else tip="Stay outside the red circle." end
        if h.beat>=4 then
            h.beat,h.struck=0,false
            if h.hp[1-i]>0 then h.turn=1-i end
            if h.hp[0]+h.hp[1]==0 then
                h.round=2
                h.hp={[0]=2,2}
                h.parts={[0]={-6,-3},{6,-3}}
                shoot(s,"patch")
            end
        end
        title="HP "..s.hearts.."    FISTS   "..(h.hp[0]+h.hp[1])
        hint="SHIFT / B   Roll"
    elseif h.round==2 then
        local r=(b%3)*5
        o.mWave.active=true
        size(o.mWave,math.max(.01,r))
        pose(o.mWave,0,.22,-5)
        if abs(math.sqrt(s.x^2+(s.z+5)^2)-r)<.46 then hurt(s) end
        if s.phase~="mountainWalk" then return end
        for i=0,1 do
            local p=h.parts[i]
            local part=o["mPortion"..i]
            if h.hp[i]>0 then
                local d=math.sqrt((p[1]-s.x)^2+(p[2]-s.z)^2)
                local v=math.min(dt*2.9/math.max(.1,d),1)
                p[1],p[2]=p[1]+(s.x-p[1])*v,p[2]+(s.z-p[2])*v
                if act and d<3.64 and s.cool==0 then
                    tap(s)
                    h.hp[i]=h.hp[i]-1
                    p[2]=math.max(-4,p[2]-1.27)
                elseif d<1.11 and s.swing<=0 then hurt(s) end
                pose(part,p[1],.14+.29*abs(sin(i+b*7)),p[2],0,math.deg(math.atan(s.x-p[1],s.z-p[2])))
            end
            part.active=h.hp[i]>0
        end
        title="HP "..s.hearts.."    SPARE PARTS   "..(h.hp[0]+h.hp[1])
        tip="Roll through the pulse."
        hint="E / A   Strike      SHIFT / B   Roll"
        if h.hp[0]+h.hp[1]==0 then
            h.hp={[0]=0,0}
            h.round=3
            o.mWave.active=false
            cue(s,"mReject")
            shoot(s,"offer")
        end
    else
        title="ONE LAST CHANGE"
        tip="Choose a key."
        hint="E / A   Press"
        if near(s,-4,2,2.82) or near(s,4,2,2.82) then
            tip=s.x<0 and "Finish the game" or "Start another redesign"
            if act then
                o.mBoard.active=false
                cue(s,s.x<0 and "mFound" or "mReject")
                shoot(s,s.x<0 and "finish" or "again")
            end
        end
    end
    view(s,s.x*.47,8.46+shake,math.max(13,s.z+10),-31,0,shake*2)
    text(s,nil,tip,hint,title)
end
local skip="ENTER / A   Skip"
local function movie(s,act)
    local o,h,t=s.objects,s.mountain,s.clock
    local k=h.shot
    if k=="ascent" then
        local a=ease(t/12)
        view(s,10*(1-a),12.1+9*sin(a*math.pi)-8*a,4+43.6*a,-27+10*a,21*(1-a),4*sin(a*6.28))
        text(s,t>2 and t<8 and "VI    THE MOUNTAIN OF ETERNAL DELAYS" or nil,nil,skip)
        if act or t>=12 then play(s) end
    elseif k=="keys" or k=="clerk" then
        local a=ease((t-3)/2.8)
        view(s,-2.21+.89*a,1.76+.76*a,33.24,-3-10*a,-44+10*a)
        local line="The lift opens yesterday.\nBoth its keys are in the bugs."
        if k=="keys" then
            pose(o.mDesk,0,1.117+.92*a,32.21+.34*a,-11-17*a,0,6*sin(t*3))
            if t>3 then line="Here. You left this on my desk\nwhen you went out for milk." end
            if t>7 then line="That was three winters ago." end
        end
        text(s,"PORTER",line,skip)
        if act or t>=(k=="keys" and 10 or 4) then
            if k=="keys" then
                keep(s,121)
                o.mDesk.active=false
                o.mBoard.active=true
                cue(s,"mType")
            end
            play(s)
        end
    elseif k=="west" or k=="east" then
        local d=k=="west" and -1 or 1
        view(s,d*3.1,1.71,37.32,-4,-d*51)
        text(s,"LIFT ATTENDANT",d<0 and "Tuesday. I have the ribbon ready." or "Next spring. We used the ribbon for fuel.",skip)
        if act or t>=4 then play(s) end
    elseif k=="build" then
        local x=h.lane==0 and -9 or 9
        local a=ease(t/2.1)
        pose(o["mSpan"..h.lane],x,-12*(1-a),0)
        view(s,x*.32,6+a*4,18+4*a,-22-a*7,-x*4)
        text(s,nil,nil,skip)
        if act or t>=2.74 then pose(o["mSpan"..h.lane],x,0,0) play(s) end
    elseif k=="arrive" or k=="ride" then
        local riding=k=="ride"
        local span=riding and 7.1 or 4.7
        local a=ease(t/span)
        local b=riding and a or 1-a
        local y,z=4+16*b,-8.6-32.4*b
        pose(o.mCab,0,y,z,0,0,2*sin(t*4))
        if riding then
            pose(o.hero,0,y+.24,z,0,180)
            pose(o.shade,0,y+.23,z)
            view(s,5*sin(a*math.pi),y+2.4,z+5.3+4*a,3,28*sin(a*math.pi),-3*sin(a*6.28))
        else view(s,3,6,-1,14*b,14) end
        text(s,nil,nil,skip)
        if act or t>=span then
            if riding then
                checkpoint(s,137,false)
                M.start(s,137)
            else pose(o.mCab,0,4,-8.6) play(s) end
        end
    elseif k=="scope" then
        local a=ease(t/8.4)
        view(s,0,9+13*sin(math.pi*a)+6*a,-17+44*a,-13-36*a-24*sin(a*math.pi))
        text(s,"TEMPLE OF SCOPE CREEP","Three backups. Two editions of the same road.",skip)
        if act or t>=8.4 then play(s) end
    elseif k=="tape" then
        local a=ease(t/5)
        view(s,-2.61+2.61*a,2.47, -18.96-a,-6,-43*(1-a))
        text(s,t<4 and "VOICE CHAT   23.54" or "MARCEL",t<4 and "Can you hear me?\n... Can anyone hear me?" or "That's my voice. But at midnight\nI was still setting up the call.",skip)
        if act or t>=9 then
            checkpoint(s,6,true)
            M.start(s,146)
        end
    elseif k=="boot" then
        local a=ease(t/7.6)
        view(s,5*(1-a),2.3+6.16*a,-2+17*a,19-45*a,36*(1-a))
        text(s,"THE FINAL FINAL FINAL BUILD",t>4 and "Milestone one. Pass the stress test." or nil,skip)
        if act or t>=7.6 then play(s) end
    elseif k=="patch" or k=="offer" then
        local a=ease(t/4.4)
        view(s,0,4.3+a*2,2+a*9,4-19*a)
        text(s,"BUILD REPORT",k=="patch" and "Passed! Just two tiny issues left." or "All tests passed.\nWould you like to start over?",skip)
        if act or t>=5 then
            h.beat=0
            setFloor(s,0,6)
            play(s)
        end
    elseif k=="again" then
        view(s,4,2.31,6,-8)
        text(s,"MARCEL","I could fix the lighting on that key.\n... That's how it starts.",skip)
        if act or t>=5.8 then o.mBoard.active=true play(s) end
    elseif k=="finish" then
        local a=ease((t-3)/3)
        h.fall=a
        if t<3 then
            view(s,-2.31,1.72,5.34,6,27)
            pose(o.hero,-4,.69,2.47,0,11)
            pose(o.arm3,.297,1.49,0,-107*ease(t/2))
        else
            view(s,0,4.1,5+6*a,4-a*12)
            o.mSmoke.active=t<7
            pose(o.mSmoke,0,a*7,-7,0,0,18*a)
            size(o.mSmoke,.1+1.73*a)
            o.mStars.active=true
            pose(o.mStars,0,5,-7,0,0,t*66)
        end
        text(s,t<3 and "MARCEL" or nil,t<3 and "They've waited long enough." or nil,skip)
        if act or t>=8.29 then
            o.mLaunch.active=false
            o.mAfter.active=true
            music(s,28)
            o.prize.active=true
            s.mountain=nil
            phase(s,"reward")
        end
    elseif k=="retry" then
        text(s,"BUILD FAILED","The last checkpoint is safe.","E / A   Retry")
        if act then M.start(s,h.stage) end
    end
end

function M.update(s,dt,act,cancel)
    local h=s.mountain
    world(s)
    if s.phase=="mountainShot" then
        if h.stage>=137 and h.stage<146 then editions(s) end
        movie(s,act)
    elseif rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    else
        s.saved=math.max(0,s.saved-dt)
        dt=math.min(dt,.075)
        if h.stage<137 then village(s,dt,act,cancel)
        elseif h.stage<146 then maze(s,dt,act,cancel)
        else foundry(s,dt,act,cancel) end
    end
    if s.mountain then
        if s.mountain.stage==146 then machine(s) end
        keyboard(s)
    end
end
return M
