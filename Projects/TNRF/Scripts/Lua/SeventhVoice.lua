-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/SeventhVoice.lua
--  Description: Six friends descend beneath Highcastle and confront the Developer.
-- =====================================================================================================================

local F={}
local pose,view,text,phase,checkpoint,move,music
function F.bind(p,v,t,f,c,m,b)
    pose,view,text,phase,checkpoint,move,music=p,v,t,f,c,m,b
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.finale.shot=key
    phase(s,"finaleShot")
end
local function keep(s,n)
    s.finale.stage=math.floor(n)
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
    phase(s,"finaleWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end

function F.clear(s)
    s.objects.seventh.active=false
    s.objects.dFestival.active=false
    s.finale=nil
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function size(o,v) o:getTransform().scale=Vec3(v,v,v) end



local names={[0]="MARCEL","JOSH PB","FIN A","SOGGY","GEORGE","FIN B"}
local leads={[150]=0,[151]=1,[152]=2,[153]=2,[154]=3,[155]=4,[156]=5,[157]=0,[158]=1}
local spawn={[150]=48,[151]=39,[152]=16,[153]=9,[154]=3,[155]=-17,[156]=-33,[157]=-39,[158]=6}
local function cast(s,j)
    local h,o=s.finale,s.objects
    h.who=j
    for i=0,5 do
        o["body"..i].active=j==i
        o["dCast"..i].active=false
    end
    o.hero.active=true
    o.shade.active=true
end
local function swap(s,n)
    local h=s.finale
    keep(s,n)
    cast(s,leads[n])
    cue(s,"mMake")
    h.beat=0
    if n==155 then music(s,30) end
end
function F.bounds(s,x,z)
    local h=s.finale
    local n=h.stage
    if n==158 then return abs(x)<=9.47 and abs(z)<=7.16 end
    if abs(x)>6.43 or z>50 then return false end
    if n>=155 and z> -16.84 then return false end
    if z>37 and z<49.97 and abs(x)>3.35 then return false end
    if n==150 then return z>37.91 end
    if z>36.9 then return true end
    if z>17.59 then
        if n~=151 or not h.visible then return false end
        if abs(z-30)<1.17 or abs(z-24)<1.17 then return x>=-6.16 and x<=1.16 end
        if z<30 and z>24 then return abs(x+5)<1.16 end
        return abs(x)<1.16
    end
    if z>5.97 then
        if n>=154 then return false end
        return (abs(x)-5)^2+(z-11)^2>1.43
    end
    if n<153 then return false end
    if z>=3 and abs(x)>2.37 then return false end
    if z>=-13 then return n<155 end
    if z>=-16 and abs(x)>2.48 then return false end
    if n<155 then return z> -13.68 end
    if n==155 then return z>=-21.13 end
    if n==156 then return z<=-24 and z>=-40.11 end
    return z<=-33 and z>=-46 and (abs(x)>3 or abs(z+44)>1.77)
end
function F.start(s,n)
    local o=s.objects
    F.clear(s)
    for _,k in ipairs({"zone7","friend","foe","gate","tool7","pad0","pad1","pad2",
        "dCut","dKey","dSlice","dRing","dShard","dSpeaker","dScan","dRay","dTrail"}) do o[k].active=false end
    o.seventh.active=true
    o.dCore.active=n==158
    o.dStudio.active=n>=155 and n<158
    o.dVault.active=n<155
    o.dDust.active=true
    o.skyLight:setProperty("Light","intensity",.82)
    rm.scene.setFog(Vec3(.041,.037,.107),12,57)
    local h={stage=n,beat=0,angle={[0]=0,0},lane=1,round=1,score=0,combo=0,
        sequence={1,0,2,1},replay=0,step=0,part=0}
    s.finale=h
    for i=0,2 do
        o["dPulse"..i].active=false
        o["dBug"..i].active=false
        o["dBlock"..i].active=false
    end
    s.hearts=s.bonus and 7 or 6
    h.visible=n>=152
    o.dFace.active=true
    o.dLid.active=true
    o.dIris.active=true
    o.dCrown.active=true
    if n>=153 then h.angle={[0]=1,3} end
    stand(s,0,spawn[n])
    cast(s,leads[n])
    music(s,n==158 and 31 or n>=155 and 30 or 29)
    if n==150 then shoot(s,"descent")
    elseif n==158 then shoot(s,"developer")
    elseif n==156 then shoot(s,"listen")
    else play(s) end
    view(s,0,4.9,s.z+7,-22)
end
local function scenery(s)
    local o,h,t=s.objects,s.finale,s.time
    local n=h.stage
    pose(o.dDust,sin(t*.23),.57*sin(t*.53),0)
    for i=0,5 do
        local gem=o["dGem"..i]
        gem.active=n==150
        local a=i*math.pi/3
        pose(gem,2.41*sin(a),3.56+2.41*cos(a),37.13,0,47*sin(t+i))
    end
    if n==158 then return end
    o.dVault.active=s.z>=-16
    o.dStudio.active=s.z< -9
    o.dArch.active=s.z>=36.1
    o.dPort.active=n==150
    o.dDial.active=n==150
    pose(o.dPort,0,0,36)
    pose(o.dDial,0,3.56,36.74,0,0,2*sin(t))
    o.dPaths.active=h.visible
    o.dRoof.active=n<153
    pose(o.dRoof,0,0,5)
    for i=0,1 do
        local x=i==0 and -5 or 5
        pose(o["dMirror"..i],x,1.86,11,0,12*sin(t*2+i),h.angle[i]*90)
        pose(o["dBeam"..i],x,1.86,11,0,h.angle[i]*90)
    end
    o.dEye.active=n<=154
    if s.phase=="finaleWalk" and n==154 and h.beat%5.34<2.06 then pose(o.dEye,0,3.43,-13.21,34,180) else pose(o.dEye,0,3.43+.09*sin(t*3),-13.21,0,19*sin(t*2)) end
    o.dEsc.active=n<155
    pose(o.dEsc,0,0,-14)
    o.dBridge.active=n<156
    pose(o.dBridge,0,0,-31.49)
    for i=0,5 do
        pose(o["dModel"..i],i%2==0 and -9.62 or 9.62,1.6+.09*sin(t*2+i),-22-8*math.floor(i/2),0,t*39+53*i)
    end
    pose(o.dMonitor,0,4,-46.8)
    pose(o.dLine,.67,4.03,-46.54)
    size(o.dLine,.68+.14*sin(t*7))
    pose(o.dFrame,0,2+.38*sin(t),-46.48)
    for i=0,2 do
        pose(o["dReed"..i],(i-1)*4,.27,-36)
    end
end
local function vault(s,dt,act)
    local h,o=s.finale,s.objects
    local n=h.stage
    local line,tip
    view(s,s.x*.76,4.27,s.z+7.32,-19)
    if n==150 then
        line="Join the six fragments at the clock."
        if s.z<40.62 and abs(s.x)<2.41 then
            line="E / A   Turn the clock"
            if act then cue(s,"mCall") shoot(s,"unlock") end
        end
    elseif n==151 then
        view(s,s.x*.61,10.6,s.z+8,-45)
        if act then
            h.visible=true
            h.echo=.91
            cue(s,"mFound")
        end
        if h.echo and h.echo>0 then
            h.echo=h.echo-dt
            o.dScan.active=true
            size(o.dScan,.19+(.91-h.echo)*12)
            pose(o.dScan,s.x,.2,s.z)
        else o.dScan.active=false end
        line=h.visible and "Follow the lit causeway." or "E / A   Scan the water"
        if s.z<=17.49 then
            swap(s,152)
            o.dScan.active=false
            shoot(s,"garden")
        end
    elseif n==152 then
        view(s,0,12.83,20,-49)
        line="Turn both beams towards the middle."
        for i=0,1 do
            if near(s,(i*2-1)*5,11,2.92) then
                tip="E / A   Rotate the prism"
                if act then
                    h.angle[i]=(h.angle[i]+1)%4
                    cue(s,"dNote"..i)
                    if h.angle[0]==1 and h.angle[1]==3 then
                        swap(s,153)
                        shoot(s,"light")
                    end
                end
            end
        end
    elseif n==153 then
        line="Pass through the far door."
        if s.z<4.13 then swap(s,154) shoot(s,"privacy") end
    elseif n==154 then
        view(s,s.x*.45,12.72,s.z+7.83,-52)
        local r=h.beat%5.34
        local on=r>=2.06
        local safe=near(s,-4,0,1.87) or near(s,4,-7,1.87)
        o.dRay.active=on
        pose(o.dRay,0,0,0)
        line=on and (safe and "Hidden." or "Stop moving!") or r>1.44 and "Hold still in a moment..." or "Cross while the eye sleeps."
        tip="E / A   Disconnect at the door"
        if on and not safe and h.lastX and (abs(s.x-h.lastX)+abs(s.z-h.lastZ))>.026 then
            stand(s,0,3)
            h.beat=0
            cue(s,"mReject")
            o.dRay.active=false
        end
        h.lastX,h.lastZ=s.x,s.z
        if s.z< -11 and abs(s.x)<2.62 and act then
            swap(s,155)
            o.dRay.active=false
            stand(s,0,-17)
            shoot(s,"lab")
        end
    end
    text(s,nil,line,tip,names[h.who].."    /    UNDER HIGHCASTLE")
end
local function note(s,i,z)
    local o=s.objects
    cue(s,"dNote"..i)
    o.dSpeaker.active=true
    pose(o.dSpeaker,(i-1)*4,.43,z)
    s.finale.flash=.48
end
local function studio(s,dt,act)
    local o,h=s.objects,s.finale
    local n=h.stage
    local line,tip,status
    if n==155 then
        view(s,s.x*.33,13.2,-7.24,-46)
        local lane=h.sequence[h.score+1]
        local x=(lane-1)*4
        status="GEORGE    /    RECOVERED   "..h.score.." OF 4"
        line="Intercept the packet on lane "..(lane+1).."."
        tip="E / A   Raise a barrier"
        if act then
            h.wall=math.floor(s.x/4+1.5)
            h.wall=math.max(0,math.min(2,h.wall))
            cue(s,"mType")
        end
        for i=0,2 do
            local block,bug=o["dBlock"..i],o["dBug"..i]
            block.active=h.wall==i
            pose(block,(i-1)*4,.15,-21.63)
            bug.active=i==lane
            pose(bug,x,.18+.14*sin(h.beat*13),-31+3.14*h.beat,0,0,9*sin(h.beat*5))
        end
        if h.beat>=2.97 then
            if h.wall==lane then
                h.score=h.score+1
                cue(s,"mMake")
            else cue(s,"mReject") end
            h.wall,h.beat=nil,0
            if h.score==4 then
                for i=0,2 do
                    o["dBug"..i].active=false
                    o["dBlock"..i].active=false
                end
                swap(s,156)
                stand(s,0,-33)
                shoot(s,"listen")
            end
        end
    elseif n==156 then
        view(s,0,8.55,math.max(-27,s.z+7),-36)
        status="FIN B    /    REPLY   "..h.step.." OF 4"
        line="Play the call back in order."
        tip="E / A   Sound pipe     TAB / LB   Listen"
        if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
            h.step,h.replay=0,0
            shoot(s,"listen")
        elseif act then
            for i=0,2 do
                if near(s,(i-1)*4,-36,2.74) then
                    note(s,i,-36)
                    if i==h.sequence[h.step+1] then
                        h.step=h.step+1
                        if h.step==4 then
                            swap(s,157)
                            stand(s,0,-39)
                            shoot(s,"answer")
                        end
                    else
                        h.step=0
                        h.replay=0
                        shoot(s,"listen")
                    end
                    break
                end
            end
        end
    else
        view(s,s.x*.71,4.42,s.z+6.21,-16)
        status="MARCEL    /    23.54"
        line="Find the live call."
        if near(s,0,-44,3.6) then
            line="E / A   Join the seventh voice"
            if act then
                checkpoint(s,7,true)
                F.start(s,158)
            end
        end
    end
    text(s,nil,line,tip,status)
end
local function mask(s)
    local h,o,t=s.finale,s.objects,s.time
    local y=4.92+.23*sin(t*1.74)-(h.sink or 0)
    pose(o.dFace,0,y,-9.8)
    pose(o.dLid,.22*sin(t*2),y,-9.8)
    pose(o.dCrown,0,y,-12.52,0,0,-t*12)
    pose(o.dIris,0,y,-9.32,0,0,t*34)
end
local function reset(s)
    local h,o=s.finale,s.objects
    h.beat,h.echo,h.lastX,h.step=0,nil,nil,0
    o.dSpeaker.active=false
    o.dRing.active=false
    o.dSlice.active=false
    o.dShard.active=false
    for i=0,2 do o["dPulse"..i].active=false end
    stand(s,0,6)
    cast(s,h.round>=6 and 0 or h.round)
end
local function harm(s)
    if s.inv>0 then return end
    s.inv=1.36
    cue(s,"mThud")
    s.hearts=s.hearts-1
    if s.hearts<=0 then shoot(s,"retry") end
end
local function relay(s)
    local h=s.finale
    cue(s,"mFound")
    h.round=h.round+1
    reset(s)
    if h.round==7 then
        shoot(s,"end")
        music(s,32)
    elseif h.round==5 then
        h.replay=0
        shoot(s,"chord")
    else shoot(s,"pass") end
end
local function pulse(s,i,r)
    local o=s.objects
    local ring=o["dPulse"..i]
    ring.active=true
    pose(ring,0,.23,-5)
    size(ring,math.max(.03,r))
    if abs(math.sqrt(s.x*s.x+(s.z+5)^2)-r)<.48 then harm(s) end
end
local function trial(s,dt,act)
    local h,o=s.finale,s.objects
    local j,b=h.round,h.beat
    local line,tip
    view(s,s.x*.34,8.61,math.max(14,s.z+11.53),-25.8)
    if j==1 then
        local r=(b%3.4)*4.62
        pulse(s,0,r)
        if s.phase~="finaleWalk" then return end
        if act then
            cue(s,"mType")
            h.echo=2.51
        end
        o.dShard.active=h.echo~=nil
        if h.echo then
            h.echo=h.echo-dt
            pose(o.dShard,-5,1.44+.17*sin(b*3),-2,0,42*sin(b))
            if h.echo<=0 then h.echo=nil end
            if near(s,-5,-2,1.91) then relay(s) end
        end
        line="Scan and touch the hidden fragment."
        tip="E / A   Scan      SHIFT / B   Roll"
    elseif j==2 then
        local x=h.step==0 and -6 or 6
        local r=(b%3.33)*4.8
        if near(s,x,0,2.19) then s.inv=math.max(s.inv,.18) end
        pulse(s,0,r)
        if s.phase~="finaleWalk" then return end
        o.dRing.active=true
        pose(o.dRing,x,.18,0)
        line="Catch a pulse inside each circle."
        tip="E / A   Reflect as the pulse passes"
        if near(s,x,0,2.19) and act then
            if abs(r-7.81)<2.94 then
                cue(s,"mMake")
                h.step=h.step+1
                if h.step==2 then relay(s) end
            else cue(s,"mReject") end
        end
    elseif j==3 then
        local watch=b%3.3>1.36
        o.dSlice.active=watch
        pose(o.dSlice,0,.22,-4+(b%3.3-1.36)*8)
        o.dRing.active=true
        pose(o.dRing,0,.16,-6)
        line=watch and "Freeze." or b%3.3>1.02 and "Get ready to stop..." or "Get under the mask."
        if watch and h.lastX and abs(s.x-h.lastX)+abs(s.z-h.lastZ)>.023 then
            harm(s)
            reset(s)
        elseif near(s,0,-6,1.88) then relay(s) end
        h.lastX,h.lastZ=s.x,s.z
    elseif j==4 then
        local x=h.step==0 and 4 or -4
        local z=-7+4*b
        o.dSlice.active=true
        pose(o.dSlice,0,.24,z)
        o.dShard.active=true
        pose(o.dShard,x,1.21,z,0,b*95)
        line="Block the marked lane at the line."
        tip="E / A   Intercept"
        o.dRing.active=true
        pose(o.dRing,x,.21,3)
        if act and near(s,x,3,2.16) and abs(z-3)<3.14 then
            h.step=h.step+1
            h.beat=0
            cue(s,"mMake")
            if h.step==2 then relay(s) end
        elseif z>=6.3 then
            h.beat=0
            harm(s)
        end
    elseif j==5 then
        for i=0,2 do
            local p=o["dPulse"..i]
            p.active=true
            pose(p,(i-1)*4,.13,0)
            size(p,1.49)
        end
        line="Answer the three notes."
        tip="E / A   Play     TAB / LB   Listen"
        if act then
            for i=0,2 do
                if near(s,(i-1)*4,0,2) then
                    note(s,i,0)
                    if i==h.sequence[h.step+1] then
                        h.step=h.step+1
                        if h.step==3 then relay(s) end
                    else
                        h.step,h.replay=0,0
                        shoot(s,"chord")
                    end
                    break
                end
            end
        elseif rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
            h.step,h.replay=0,0
            shoot(s,"chord")
        end
    else
        pulse(s,0,(b%3.84)*4.3)
        if s.phase~="finaleWalk" then return end
        local x=h.step==0 and -4 or h.step==1 and 4 or 0
        local z=h.step==2 and -4 or 0
        o.dShard.active=true
        pose(o.dShard,x,1.36,z,0,31*sin(b))
        line="Rebuild the exit key.   "..h.step.." / 3"
        tip="E / A   Strike      SHIFT / B   Roll"
        if near(s,x,z,3.08) and act and s.cool==0 then
            s.cool,s.swing=.38,.31
            h.step=h.step+1
            cue(s,"mType")
            if h.step==3 then relay(s) end
        end
    end
    text(s,nil,line,tip,names[h.who].."    /    HP "..s.hearts.."    /    "..j.." OF 6")
end
local skip="ENTER / A   Skip"
local function crowd(s,z,a)
    local h,o=s.finale,s.objects
    for i=0,5 do
        local friend=o["dCast"..i]
        friend.active=i~=h.who
        local x=({[0]=0,-1.45,1.45,-2.91,2.91,-4.36})[i]
        pose(friend,x,.056+.056*abs(sin(s.time*4+i)),z+abs(x)*.17,0,180+x*8+a*156)
    end
end
local function playback(s,act,t,core)
    local o,h=s.objects,s.finale
    local count=core and 3 or 4
    local label=core and "FIN B" or "VOICE CHAT   23.54"
    local z=core and 0 or -36
    if not core then view(s,0,5,-27,-19)
    else
        view(s,0,7.9,14,-24)
        for i=0,2 do
            local p=o["dPulse"..i]
            p.active=true
            pose(p,(i-1)*4,.13,0)
            size(p,1.49)
        end
    end
    if h.replay<count and t>1.11+h.replay*.94 then
        h.replay=h.replay+1
        note(s,h.sequence[h.replay],z)
    end
    local line=core and "Same reply. Leave off the last note." or "That's our call. Listen to the gaps."
    if h.replay>0 then
        line=""
        for j=1,h.replay do line=line..({"LEFT   ","MIDDLE   ","RIGHT   "})[h.sequence[j]+1] end
    end
    text(s,label,line,skip)
    if act or t>count*.94+3 then
        o.dSpeaker.active=false
        h.flash,h.beat=0,0
        play(s)
    end
end
local function movie(s,act)
    local o,h,t=s.objects,s.finale,s.clock
    local k=h.shot
    if k=="descent" then
        local a=ease(t/9.4)
        crowd(s,48,0)
        view(s,3*sin(a*math.pi),4.27+4.71*sin(a*math.pi),39.99+15.33*a,-7-14*a-13*sin(a*math.pi),17*sin(a*math.pi),-12*(1-a))
        text(s,t>2 and "VII    THE SEVENTH VOICE" or nil,t>4 and "JOSH PB   Downstairs, he says.\nThat's a bloody cathedral." or nil,skip)
        if act or t>9.37 then cast(s,0) play(s) end
    elseif k=="unlock" then
        local a=ease(t/3)
        local b=ease((t-2.66)/3.5)
        pose(o.dDial,0,3.56+8*b,36.74,0,0,360*a)
        pose(o.dPort,0,8*b,36)
        for i=0,5 do
            local r=2.41*(1-a)+.21
            local u=i*math.pi/3+a*math.pi
            pose(o["dGem"..i],r*sin(u),3.56+r*cos(u)+8*b,37.18)
        end
        if t>2.76 and not h.toll then h.toll=true cue(s,"mThud") end
        view(s,-2+2*b,3.6+.26*b,43-5*b,-4-15*b,-16+16*b)
        text(s,nil,t>3 and "JOSH PB   I know that water.\nGive us the scanner." or nil,skip)
        if act or t>=7.2 then swap(s,151) play(s) end
    elseif k=="garden" or k=="light" then
        local a=ease(t/4.88)
        if k=="garden" then
            view(s,-6.49+a*5.42,2.77+a*2,15.81+a*2,-12,-24+19*a)
            text(s,"FIN A","Those are my greenhouse windows.\nEven the crack in the corner.",skip)
        else
            view(s,2.39*(1-a),2.29,10.13-4.41*a,-3,26*(1-a))
            text(s,"SOGGY","Hang on. That's a camera.",skip)
        end
        if act or t>4.86 then play(s) end
    elseif k=="privacy" then
        view(s,0,3.5,-6+15*ease(t/5.3),-3)
        text(s,"SOGGY","It tracks movement. When the red light\ncomes on, stand still.",skip)
        if act or t>5.39 then play(s) end
    elseif k=="lab" then
        if t<2.38 then
            view(s,8.1-.41*t,2.46,-39.51+.54*t,4,-22)
            text(s,"MARCEL","That's my desk.",skip)
        elseif t<5.46 then
            local a=ease((t-2.38)/3.08)
            view(s,6.12+1.32*a,2.69,-26.98-.36*a,0,-49+10*a)
            text(s,"SOGGY","That's me. Why am I spinning?",skip)
        else
            local a=ease((t-5.46)/4.54)
            view(s,3.16*(1-a),6.33+5.68*a,-23.4+15.57*a,-18-26*a,17*(1-a))
            text(s,"GEORGE","Someone's wiping our call.\nI'll take the lanes.",skip)
        end
        if act or t>10 then play(s) end
    elseif k=="listen" or k=="chord" then playback(s,act,t,k=="chord")
    elseif k=="answer" then
        view(s,-2.66+2.66*ease(t/6.22),4.15,-40.3,1,-24+24*ease(t/6.22))
        text(s,t<3 and "FIN B" or "MARCEL",t<3 and "There's someone breathing." or "It's me.\nI'm still at the desk.",skip)
        if act or t>6.5 then play(s) end
    elseif k=="developer" then
        local a=ease(t/10.85)
        view(s,-2.6*(1-a),5.41+3.8*a,-4.4+20.82*a,-5-25*a,-24*(1-a),8*(1-a))
        text(s,"THE DEVELOPER",t<4 and "If you go, the clock stops." or t<8 and "I can put you back at the beginning." or "You can have tonight again.",skip)
        if act or t>11.3 then play(s) end
    elseif k=="pass" then
        local a=ease(t/3.66)
        local lines={[2]="I'll send it straight back.",[3]="It still can't see me if I stop.",[4]="Two more to catch.",[6]="This time I'll finish it."}
        view(s,2.67*(1-a),1.45+7.76*a,9.33+7.12*a,1-31*a,37*(1-a))
        pose(o.hero,0,.05,6,0,28+152*a)
        pose(o.arm3,.297,1.49,0,-82*sin(a*math.pi),0,19*sin(a*math.pi))
        text(s,names[h.who],lines[h.round],skip)
        if act or t>3.64 then play(s) end
    elseif k=="retry" then
        text(s,"CONNECTION LOST","The others are holding the line.","E / A   Try again")
        if act then
            s.hearts=6
            reset(s)
            play(s)
        end
    elseif k=="end" then
        local a=ease(t/5.32)
        local b=ease((t-5.37)/5.42)
        h.sink=14*a
        o.dKey.active=true
        pose(o.dKey,0,4-a,1+3*a,0,31*sin(t))
        o.dCut.active=t<4.97
        pose(o.dCut,0,4,-7,0,0,t*51)
        size(o.dCut,1+5*a)
        crowd(s,5,b)
        pose(o.hero,0,.052,6,0,180+180*b)
        pose(o.arm3,.297,1.49,0,-97*a)
        view(s,2.77*(1-a),4.14-2*b,15.5-1*b,-10+6*b,14*(1-a))
        text(s,nil,t<4 and "THE DEVELOPER   We were all here." or t<8 and "FIN B   We still are." or "SOGGY   Someone answer the bloody call.",skip)
        if act or t>=12.4 then
            cast(s,0)
            o.dCut.active=false
            o.dKey.active=false
            o.dSpeaker.active=false
            o.dFace.active=false
            o.dLid.active=false
            o.dIris.active=false
            pose(o.dCrown,0,2.6,-12.52)
            o.prize.active=true
            s.finale=nil
            phase(s,"reward")
        end
    end
end
function F.update(s,dt,act,cancel)
    local h,o=s.finale,s.objects
    dt=math.min(dt,.075)
    if h.flash and h.flash>0 then
        h.flash=h.flash-dt
        if h.flash<=0 then o.dSpeaker.active=false end
    end
    if s.phase=="finaleShot" then
        scenery(s)
        movie(s,act)
    elseif rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    else
        s.saved=math.max(0,s.saved-dt)
        h.beat=h.beat+dt
        move(s,dt,cancel)
        if h.stage<=154 then vault(s,dt,act)
        elseif h.stage<=157 then studio(s,dt,act)
        else trial(s,dt,act) end
        scenery(s)
    end
    if s.finale and s.finale.stage==158 then mask(s) end
end

local endings={
    "The number 42 is running again.\nThe driver still insists it's a boat.",
    "The first rose opened on Tuesday.\nMr Dibble took the credit.",
    "The archives lost a page.\nNobody has asked which one.",
    "Red and Blue met at the river.\nThey've started a fishing club.",
    "Two little wakes on the lake.\nOne just behind the other.",
    "At last, the lift runs on time.\nThe porter still gives it another fortnight."
}
function F.credits(s,t)
    local o=s.objects
    o.dFestival.active=true
    o.tool0.active=false
    local wave=math.floor((t-4)/4.8)
    local focus=wave>=0 and wave<6
    local who=(wave+1)%6
    for j=0,5 do
        local fire=o["dLight"..j]
        local life=(t+j*1.46)%8.76
        fire.active=life<2.64
        size(fire,.04+ease(life/.89)*1.05*(1-ease((life-1.57)/1.07)))
        pose(fire,(j%2==0 and -1 or 1)*(7+j),13+j*.93-life*life*.25,-28-j,0,0,life*13)
        local ally=o["ally"..j]
        local x=(j%2==0 and -1 or 1)*(1.15+1.25*math.floor(j/2))
        local a=ease((t-34-j*.35)/3)
        ally.active=not focus or j~=who
        pose(ally,x*(1-.69*a),.046+.045*abs(sin(t*4+j)),-.46*abs(x)-a*(5.82+j),0,180*a-x*5+7*sin(t+j))
        o["body"..j].active=j==who
    end
    for j=0,1 do
        pose(o["dLantern"..j],1.6*sin(t*.27+j*3),2.6*sin(t*.31+j*2),0)
    end
    pose(o.homeBirds,-2.91+.9*sin(t),.12*abs(sin(t*5)),-9.68,0,22*sin(t))
    pose(o.homeTaxi,3.36,1.42+.21*sin(t*2),-9.4,0,90,8*sin(t))
    o.hero.active=focus
    o.shade.active=focus
    local heading,line="SIX OF SIX","The clock starts again."
    if focus then
        local a=(t-4)%4.8/4.8
        local x=wave%2==0 and -.58 or .58
        pose(o.hero,x,.05+.031*sin(t*4),3.5,0,-x*23+8*sin(t*2),3*sin(t*2))
        pose(o.shade,x,.047,3.5)
        pose(o.arm1,-.297,1.49,0,-12+12*sin(t*4))
        pose(o.arm3,.297,1.49,0,-14-105*sin(a*math.pi),0,44*sin(a*math.pi)+11*sin(t*8))
        pose(o.leg1,-.121,.957,0)
        pose(o.leg3,.121,.957,0)
        view(s,x+1.21-2.42*a,1.58+.37*a,7.2+.42*sin(a*math.pi),-5,17-34*a)
        heading,line=names[who],endings[wave+1]
    else
        local a=ease((t-33)/11)
        view(s,3*sin(t*.28),2.52+4*a,10+9*a,-4+6*a,0)
        if t>=32.8 then heading,line="TNRF STUDIOS","SOGGY'S TITS OF TIME\nBuilt in RetroModern   /   Textures by Poly Haven" end
        if t>=39 then heading,line="HOME","Thanks for getting us home." end
    end
    text(s,heading,line,"ENTER / A   Books")
end
return F
