-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/LastFeed.lua
--  Description: The Algorithm and the last ferry.
-- =====================================================================================================================

local Feed={}
local pose,view,text,phase,checkpoint,move,music,stand,play,shoot
function Feed.bind(a,b,c,d,e,f,g,h,i,j)
    pose,view,text,phase,checkpoint,move,music,stand,play,shoot=a,b,c,d,e,f,g,h,i,j
end
local function ease(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end
local function grow(obj,k)
    obj:getTransform().scale=Vec3(k,k,k)
end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local names={"RAM","CRAB","HEART"}
local function hide(s)
    local o=s.objects
    for _,k in ipairs({"shriek","cursor","fdOther","fdAim","fdDot","fdHands","fdDrop","fdSparks","fdFlash","fdWave","fdRupture","fdRain"}) do o[k].active=false end
    for _,k in ipairs({"fdClaw","fdTarget","fdLaser","fdHeart","fdBolt"}) do
        o[k.."L"].active=false
        o[k.."R"].active=false
    end
    for i=0,2 do
        o["offer"..i].active=false
        o["dispatch"..i].active=false
        o["fdBadge"..(i+1)].active=false
        o["fdSeal"..(i+1)].active=false
        o["fdMini"..(i+1)].active=false
    end
end
local function gaze(s,height,spin)
    local o,t=s.objects,s.time
    pose(o.opinion,0,height,-12,0,-s.x*1.47,spin or 3.41*math.sin(t*2))
    pose(o.pupil,s.x*.164,.084*math.sin(t*3),2.44)
    pose(o.visor,0,-.07,3.21)
    pose(o.fdRing,0,height,-13.16,0,0,t*29)
    pose(o.fdSpin,0,height,-14.36,0,0,-t*17)
    pose(o.fdCrown,0,height,-11.97,0,0,6*math.sin(t))
    pose(o.fdRain,0,1.81*math.sin(t),0)
end
local function show(s)
    local o,p=s.objects,s.night.feed
    hide(s)
    o.visor.active=false
    o.opinion.active=true
    o.fdSpin.active=true
    o.fdCrown.active=true
    o.fdRing.active=true
    o.pinkWand.active=true
    o.shade.active=true
    for i=1,3 do
        local x=(2-i)*5
        local pad=o["offer"..(3-i)]
        pad.active=true
        pose(pad,x,0,3)
        local seal=o["fdSeal"..i]
        seal.active=i==p.round
        pose(seal,x,0,3,0,s.time*47)
        local mini,badge=o["fdMini"..i],o["fdBadge"..i]
        mini.active=true
        badge.active=true
        pose(mini,x,2.06+.13*math.sin(s.time*3+i),1.54,0,16*math.sin(s.time*3))
        pose(badge,x,2.06,1.51,0,0,s.time*26)
    end
    gaze(s,3.69)
end
function Feed.start(s,n)
    local h,o=s.night,s.objects
    o.stacks.active=false
    o.canal.active=false
    o.ice.active=false
    o.vpn.active=false
    o.maskHat.active=false
    o.engineRoom.active=true
    o.fdPier.active=false
    h.stage=68
    local r=n or 1
    h.feed={round=r,mode="wait",t=0,count=0}
    s.hearts=s.bonus and 6 or 5
    stand(s,0,3)
    show(s)
    music(s,r==1 and 18 or 50)
    rm.scene.setFog(Vec3(.091,.027,.137),15,46)
    view(s,0,3,6,0)
    shoot(s,({"oracle","crab","heart"})[r])
end
local function change(p,k) p.mode,p.t=k,0 end
local function bruise(s,p,force)
    if not force and s.inv>0 then return end
    s.hearts=s.hearts-1
    s.stun,s.inv=.18,1.11
    s:sound("thunder")
    if s.hearts<=0 then
        hide(s)
        shoot(s,"fail")
    end
end
local function impact(s,p)
    change(p,"break")
    cue(s,"fdGlass")
    s:sound("thunder")
end
local function selectOffer(s,p,act)
    local o=s.objects
    show(s)
    local chosen
    for i=1,3 do
        if near(s,(2-i)*5,3,1.71) then chosen=i end
    end
    local task="Choose "..names[p.round].." twice to train the feed"
    if p.last then
        o.cursor.active=true
        pose(o.cursor,(2-p.last)*5,.17,3,0,s.time*36)
        task=names[p.last].."   1 / 2    Weak to "..names[p.round]
    end
    if act and chosen then
        if p.last==chosen then
            hide(s)
            p.sx,p.sz=(2-chosen)*5,6
            p.count,p.sent,p.locked=0,false,false
            change(p,chosen~=p.round and "junk" or ({"aim","catch","pair"})[chosen])
            cue(s,"upsell")
        else
            p.last=chosen
            cue(s,"fdTick")
        end
    end
    return task,chosen and ("E / A   Recommend "..names[chosen]) or "Stand in a ring"
end
local function ram(s,p)
    local o=s.objects
    local beast=o.dispatch2
    beast.active=true
    o.fdDot.active=true
    local sw=ease(1-p.t/.84)
    local task,hint
    if p.mode=="aim" then
        local dx,dz=s.x-p.sx,s.z-p.sz
        local d=math.max(.01,math.sqrt(dx*dx+dz*dz))
        p.dx,p.dz=dx/d,dz/d
        p.yaw=math.deg(math.atan(-p.dx,-p.dz))
        local x=p.sx+(p.dx/p.dz)*(-8.58-p.sz)
        local on=math.abs(x)<2.82
        task=on and "Hold the line until the chime" or "Line up the ram with the eye"
        hint="Move to aim    "..math.max(1,math.ceil(2.52-p.t))
        pose(beast,p.sx,.11*math.sin(s.time*25),p.sz,0,p.yaw+180-180*sw)
        if sw>0 then view(s,p.sx*sw,11.26-9.47*sw,16.81-6.52*sw,-29+20*sw) end
        pose(o.shriek,p.sx,.091,p.sz,0,p.yaw)
        o.shriek:getTransform().scale=Vec3(1,1,16.21)
        pose(o.fdAim,p.sx,0,p.sz,0,p.yaw)
        pose(o.fdDot,math.max(-8,math.min(8,x)),1.74,-8.58,0,0,s.time*61)
        o.fdAim.active=on
        o.shriek.active=true
        if p.t>=2.52 then
            change(p,"lock")
            cue(s,"fdTick")
        end
    elseif p.mode=="lock" then
        task,hint="Clear the trail!","SHIFT / B   Roll"
        if p.t>=.91 then change(p,"run") s:sound("rush") end
    else
        o.fdAim.active=false
        o.shriek.active=false
        p.sx,p.sz=p.sx+p.dx*14*p.dt,p.sz+p.dz*14*p.dt
        pose(beast,p.sx,.21*math.abs(math.sin(s.time*18)),p.sz,0,p.yaw+180)
        task,hint="Delivery in progress",""
        if near(s,p.sx,p.sz,1.34) then
            bruise(s,p)
            if s.hearts<=0 then return end
        end
        if p.sz<=-8.58 and math.abs(p.sx)<2.82 then
            impact(s,p)
        elseif p.t>1.94 or p.sz< -12 or math.abs(p.sx)>11 then
            change(p,"miss")
        end
    end
    return task,hint
end
local function crab(s,p,act)
    local o=s.objects
    local side=p.count%2==0 and -1 or 1
    local x=side*5
    local slot=side<0 and "L" or "R"
    local duration=2.76-p.count*.23
    local u=p.t/duration
    local z=-9+12*u
    local can=near(s,x,3,1.92)
    view(s,0,14.72,13.11,-47)
    o.fdHands.active=true
    pose(o.fdHands,s.x,.08,s.z-1.18,0,0,6*math.sin(s.time*8))
    for _,d in ipairs({"L","R"}) do
        local k=d=="L" and -1 or 1
        o["fdTarget"..d].active=d==slot
        pose(o["fdTarget"..d],5*k,0,3,0,s.time*51)
        o["fdLaser"..d].active=d==slot and not p.sent
        pose(o["fdLaser"..d],5*k,0,-2.91)
        o["fdClaw"..d].active=true
        pose(o["fdClaw"..d],s.x+k*.54,.42,s.z-1.14,-17,0,k*(p.sent and 39 or math.sin(s.time*11)*8))
    end
    o.fdDrop.active=true
    if p.sent then
        local v=ease(p.t/.84)
        pose(o.fdDrop,x*(1-v),2.63*v,3-13*v,0,v*720)
        if p.t>=.84 then
            p.count=p.count+1
            if p.count==3 then impact(s,p)
            else p.t,p.sent=0,false cue(s,"fdPop") end
        end
        return "Return to sender",""
    end
    pose(o.fdDrop,x,.18+.14*math.sin(s.time*11),z,0,0,12*math.sin(s.time*5))
    if act and can and z>=.47 and z<=4.43 then
        p.sent,p.t=true,0
        cue(s,"poPaid")
    elseif z>4.43 then
        p.t=0
        bruise(s,p,true)
    end
    return "Return the pop-ups    "..p.count.." / 3",not can and "Stand in the blue ring" or z<.47 and "Wait for the advert" or "E / A   Snap!"
end
local pairsToLight={{4,-3},{7,2},{2,-5}}
local function pair(s,p,act)
    local o=s.objects
    local goal=pairsToLight[p.count+1]
    local x,z=goal[1],goal[2]
    local there=(math.abs(s.x)-x)^2+(s.z-z)^2<1.66^2
    o.fdOther.active=true
    pose(o.fdOther,-s.x,.11+.092*math.sin(s.time*7),s.z,0,-s.yaw)
    view(s,0,16.67,10.91,-49)
    for _,d in ipairs({"L","R"}) do
        local sign=d=="L" and -1 or 1
        o["fdHeart"..d].active=true
        pose(o["fdHeart"..d],x*sign,.078,z,0,0,11*math.sin(s.time*4))
        local bolt=o["fdBolt"..d]
        bolt.active=p.sent
        local a=ease(p.t/1.13)
        pose(bolt,x*sign*(1-a),1.37+2.61*a+2*math.sin(a*3.14),z-(11+z)*a,0,0,720*a)
    end
    if p.sent then
        if p.t>=1.13 then
            p.count=p.count+1
            if p.count==3 then impact(s,p)
            else p.t,p.sent,p.called=0,false,false cue(s,"fdGlass") end
        end
        return "Two voices. One reply.",""
    end
    local beat=3.87-p.count*.29
    local radius=math.max(.21,7-5.6*p.t/beat)
    o.fdWave.active=true
    pose(o.fdWave,-x,.13,z,0,s.time*46)
    grow(o.fdWave,radius)
    if p.t>=beat-.52 and not p.called then
        p.called=true
        cue(s,"fdTick")
    end
    if act and there and math.abs(p.t-beat)<.55 then
        p.sent,p.t=true,0
        o.fdWave.active=false
        cue(s,"fdYes")
    elseif p.t>beat+.55 then
        p.t,p.called=0,false
        bruise(s,p,true)
    end
    local hint=not there and "Stand on a heart together" or not p.called and "Wait for the gold ring" or "E / A   Answer!"
    return "Match the heartbeat    "..p.count.." / 3",hint
end
local function breakLens(s,p)
    local o=s.objects
    hide(s)
    local a=ease(p.t/1.49)
    local tremor=(1-a)*math.sin(36*s.time)
    o.fdSparks.active=true
    o.fdFlash.active=a<.38
    o.fdRupture.active=true
    pose(o.fdSparks,0,3.62,-8,0,0,231*a)
    pose(o.fdFlash,0,3.61,-10.14,0,0,120*a)
    pose(o.fdRupture,0,3.6,-8.14,0,0,175*a)
    grow(o.fdRupture,.58+2.41*a)
    grow(o.fdSparks,.41+2.73*a)
    view(s,-2+3.7*a,2.24+1.66*a,-1.32-1.54*a,7-9*a,-11+22*a,tremor*5)
    pose(o.opinion,0,3.61,-12,0,0,18*tremor)
    if p.t>=1.49 then
        if p.round==3 then
            music(s,51)
            cue(s,"fdWhirr")
            shoot(s,"shutdown")
        else
            checkpoint(s,264+p.round,false)
            Feed.start(s,p.round+1)
        end
    end
    return "RECOMMENDATION REJECTED",""
end
function Feed.update(s,dt,act,cancel)
    local o,p=s.objects,s.night.feed
    p.t,p.dt=p.t+dt,dt
    if p.mode~="break" then move(s,dt,cancel) end
    gaze(s,3.64+.16*math.sin(s.time*3))
    view(s,s.x*.17,11.26,16.81,-29)
    local task,hint
    if p.mode=="wait" then task,hint=selectOffer(s,p,act)
    elseif p.mode=="catch" then task,hint=crab(s,p,act)
    elseif p.mode=="pair" then task,hint=pair(s,p,act)
    elseif p.mode=="break" then task,hint=breakLens(s,p)
    elseif p.mode=="miss" or p.mode=="junk" then
        if p.mode=="junk" then
            local junk=o["dispatch"..(3-p.last)]
            junk.active=true
            pose(junk,p.sx,1.11*math.sin(p.t*3),6-6*p.t,0,540*p.t)
            if p.t>.47 and not p.charged then
                p.charged=true
                bruise(s,p,true)
            end
            task="Junk! The eye wants "..names[p.round]
        else task="Missed! Aim through the eye." end
        if p.t>=1.42 then
            p.last,p.charged=nil,false
            change(p,"wait")
        end
    else task,hint=ram(s,p) end
    if s.phase=="nightWalk" then
        text(s,nil,task,hint,"HP "..s.hearts.."   THE ALGORITHM    "..p.round.." / 3")
    end
end
local function pier(s,t)
    local o=s.objects
    o.engineRoom.active=false
    o.fdPier.active=true
    o.fdMarcel.active=true
    o.pinkWand.active=false
    rm.scene.setFog(Vec3(.221,.131,.351),16,67)
    o.skyLight:setProperty("Light","intensity",2.84)
    local a=ease((t-10.1)/7.76)
    local x=-1.11-17*a
    local y=-1.39+.082*math.sin(t*2)
    pose(o.fdTaxi,x,y,-13.14,0,0,1.41*math.sin(t*2))
    pose(o.fdTwin,x,y+1.061,-13.14,0,8*math.sin(t*1.61))
    o.fdTwin.active=a<.99
    pose(o.fdTide,.49*math.sin(t*1.33),.017*math.sin(t*3),.31*math.cos(t))
    pose(o.fdWake,math.cos(t),.31*math.sin(t),0)
    pose(o.fdPetals,1.26*math.cos(t*.41),.16*t,0)
    local b=ease((t-6.86)/4)
    pose(o.fdMarcel,1.58,.061,-6.19,0,-119+48*b)
    pose(o.hero,-1.51,.062,-7.33,0,180-117*b)
    pose(o.shade,-1.51,.043,-7.33)
    pose(o.arm3,.297,1.49,0,-91*math.sin(b*3.14))
    pose(o.arm1,-.297,1.49,0,0)
    o.fdNote.active=t<3.74
    o.fdClock.active=t>12.8
    o.fdStar.active=t>12.8
    pose(o.fdNote,-3.12+1.61*ease(t/3.74),1.32+.18*math.sin(t*3),-10.21+.31*t,0,0,13*math.sin(t*2))
    pose(o.fdClock,0,2.18,-7.62,0,0,t*31)
    pose(o.fdStar,0,2.18,-7.55,0,0,-t*61)
    grow(o.fdClock,math.max(.01,ease((t-12.8)/1.3)))
    grow(o.fdStar,math.max(.01,ease((t-12.8)/1.3)))
end
local function ending(s,p,t,act,skip)
    local o=s.objects
    local line
    if t<5.41 then
        hide(s)
        local a=ease(t/5.41)
        o.fdRain.active=true
        o.fdRupture.active=true
        pose(o.fdRupture,0,3,-9,0,0,192*a)
        grow(o.fdRupture,1+5*a)
        gaze(s,3.52-6.42*a,540*a)
        view(s,-1.41+2.82*a,2.31,1.26-4.81*a,4-18*a,-8+17*a,9*math.sin(6.28*a))
        if t>1.46 then line="SOGGY   Unsubscribe." end
    else
        local b=t-5.41
        pier(s,b)
        if b<3.74 then
            local u=ease(b/3.74)
            view(s,-3.74+.71*u,2.36+.59*u,-4.76-1.49*u,-8,-16+4*u)
            line=b>1.16 and "DOUBLE   One last search?" or nil
        elseif b<7.06 then
            view(s,-1.63,1.36,-9.38-.2*(b-3.7),-4,-8)
            line="DOUBLE   How to get six people home."
        elseif b<10.64 then
            view(s,.78,1.51,-4.28,-4,38-1.21*(b-7))
            line="SOGGY   Make it seven."
        elseif b<13.36 then
            local travel=ease((b-10.1)/7.76)
            view(s,-1.57-16*travel,1.24,-10.98,-2,-9)
            line="DOUBLE   I'm already there."
        elseif b<17.06 then
            view(s,0,2.69,-1.61,-6,0)
            line="MARCEL   You came back."
            if not p.chimed then cue(s,"heartTune") p.chimed=true end
        else
            local a=ease((b-17.06)/5.24)
            view(s,.47-1.61*a,1.32+3.14*a,-3.49+5.01*a,1-14*a,6-12*a)
            if b<20.64 then line="SOGGY   You left your mic on." end
        end
    end
    text(s,nil,line,skip)
    if act or t>=27.76 then
        pier(s,23)
        o.fdMarcel.active=false
        o.fdClock.active=false
        o.fdStar.active=false
        o.prize.active=true
        stand(s,0,-6.2)
        s.night=nil
        phase(s,"reward")
    end
end
function Feed.film(s,act,skip)
    local h,o,t=s.night,s.objects,s.clock
    local p=h.feed
    if h.shot=="shutdown" then ending(s,p,t,act,skip) return end
    if h.shot=="fail" then
        view(s,0,7.61,12.49,-21)
        text(s,nil,"The Archives have kept your place.","ENTER / A   Retry","SIGNED OUT")
        if act then Feed.start(s,p.round) end
        return
    end
    show(s)
    local duration=6.49
    local title,line
    if h.shot=="oracle" then
        duration=14.16
        if t<3.81 then
            local a=ease(t/3.81)
            view(s,-5.61+4.32*a,.42+3.21*a,7.31-10.73*a,11-9*a,-16+9*a,-8+9*a)
            o.visor.active=true
        elseif t<7.27 then
            local a=ease((t-3.81)/3.46)
            o.visor.active=true
            pose(o.visor,0,6*ease(a*1.56),3.21)
            view(s,1.29-a,3.28,-3.21-1.21*a,3,8-6*a)
            if not p.sang then cue(s,"fdSing") p.sang=true end
            line="You liked going home."
        elseif t<10.78 then
            local a=ease((t-7.27)/3.51)
            view(s,-1.74+3.48*a,4.71,2.58+2.28*a,-4,-6+12*a)
            title="THE ALGORITHM"
            line="Here are more ways to leave."
        else
            pose(o.hero,0,.071,3,0,31)
            view(s,1.48,1.49,6.18,-6,25)
            line="SOGGY   I know how to train this thing."
        end
    else
        hide(s)
        local second=p.round==2
        local a=ease(t/duration)
        local x=second and 0 or -5
        local beast=o["dispatch"..(3-p.round)]
        beast.active=true
        pose(beast,x,.19+.16*math.sin(t*5),3,0,360*ease(t/1.62))
        o.hero.active=false
        o.shade.active=false
        view(s,x+1.61-3.22*a,1.42+1.68*a,6.87+3.63*a,-4-9*a,21-34*a)
        title=second and "II    SPONSORED" or "III    PEOPLE LIKE YOU"
        if second then line=t<3 and "Try our ad blocker." or "Snap the adverts as they reach the blue rings."
        else line=t<3 and "Someone else liked this too." or "Stand on both hearts. Answer on the chime." end
    end
    text(s,nil,line,skip,title)
    if act or t>=duration then
        o.hero.active=true
        stand(s,0,3)
        show(s)
        play(s)
    end
end
return Feed