-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Rift.lua
--  Description: George, the River of Blame and the Hardstuck King.
-- =====================================================================================================================

local K=require("Crown")
local C=require("Bronze")
local T=require("TollTwins")
local L=require("ExtraTime")
local B=require("BellFalls")
local R={}
local pose,view,text,phase,checkpoint,move,music,finish
function R.bind(p,v,t,f,c,m,b,endChapter)
    pose,view,text,phase,checkpoint,move,music,finish=p,v,t,f,c,m,b,endChapter
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.rift.shot=key
    phase(s,"riftShot")
end
local function keep(s,n)
    s.rift.stage=n
    checkpoint(s,n,false)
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
    phase(s,"riftWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end

function R.clear(s)
    s.objects.kgWorld.active=false
    s.objects.bcWorld.active=false
    s.objects.ttWorld.active=false
    s.objects.bf.active=false
    s.objects.rift.active=false
    s.rift=nil
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function size(o,v) o:getTransform().scale=Vec3(v,v,v) end
local function full(s) return s.bonus and 6 or 5 end
local function reset(s,n)
    if n==87 or n>=299 then K.start(s,n) return end
    local o=s.objects
    L.clear(s)
    local h={stage=n,team=2,hits={0,0,0},hp={4,4},wait={0,0},order=0}
    s.rift=h
    h.retreat={0,0,0}
    s.hearts,s.life=full(s),3
    for _,key in ipairs({"riftWake","vote","volley","ranking","rally","riftSeal"}) do o[key].active=false end
    for i=0,2 do
        o["torch"..i].active=true
        for _,k in ipairs({"pawn","threat","honour","reserve","rune"}) do o[k..i].active=false end
    end
    for i=0,1 do
        o["shell"..i].active=false
        o["sigil"..i].active=false
        o["wisp"..i].active=false
    end
    o.mouseHead.active=true
    o.mouseWire.active=true
    pose(o.riftGate,0,0,0)
    o.riftGate.active=n<86
    o.riftArch.active=n<87
    o.midGuard.active=n==80
    o.riftHaze.active=n~=81 and n~=82 and n~=87
    if n==80 then
        stand(s,0,26)
        pose(o.midGuard,0,0,20)
        music(s,19)
        shoot(s,"river")
    elseif n<=82 then
        stand(s,0,9)
        music(s,20)
        h.enemy=n==81 and {4,-2,-7} or {-7,-1,4}
        play(s)
    else
        music(s,19)
        stand(s,0,n==83 and 8 or -11)
        play(s)
    end
    view(s,0,5,s.z+7,-23)
end

local strike,mouse
function R.start(s,n)
    local o=s.objects
    for _,k in ipairs({"zone4","gate","pad0","pad1","pad2","body0","friend","foe","tool4"}) do o[k].active=false end
    o.skyLight:setProperty("Light","intensity",3.2)
    o.rift.active=true
    o.body4.active=true
    rm.scene.setFog(Vec3(.424,.299,.36),18,76)
    B.bind(pose,view,text,checkpoint,move,music,stand,shoot,play,reset)
    L.bind(pose,view,text,keep,reset,stand,music,shoot,play)
    T.bind(pose,view,text,keep,reset,stand,music,shoot,play,move,strike,mouse)
    C.bind(pose,view,text,keep,reset,stand,music,shoot,play,move,checkpoint)
    K.bind(pose,view,text,keep,stand,music,shoot,play,move,strike,mouse,finish)
    if n==87 or n>=299 then K.start(s,n)
    elseif n>=292 then C.start(s,n)
    elseif n>=276 then T.start(s,n)
    elseif n>=272 then L.start(s,n)
    elseif n>=267 then B.start(s,n) else reset(s,n) end
end
function R.bounds(s,x,z)
    local n=s.rift.stage
    if s.rift.crown then return K.bounds(s,x,z) end
    if n>=292 then return C.bounds(s,x,z) end
    if n>=276 then return T.bounds(s,x,z) end
    if n>=272 then return L.bounds(s,x,z) end
    if n>=267 then
        if s.rift.conduct then return abs(x)<4.21 and z==-12 end
        return B.bounds(x,z)
    end
    if z>27 or abs(x)>11.41 then return false end
    if (n==81 or n==82) and z>10.14 then return false end
    if n<=82 and z<4.62 then return false end
    if n==80 and z<18.8 then return false end
    if n>=83 and n<86 then
        for i=1,2 do
            if s.rift.hp[i]>0 and (n==83 or n==86-i) and (x-(i==1 and -9 or 9))^2+(z+11)^2<5.76 then return false end
        end
    end
    if n<86 and z< -14.74 then return false end
    if z< -15 and abs(x)>3.4 then return false end
    if abs(z)<4.39 and math.min(abs(x),abs(abs(x)-9))>1.69 then return false end
    if abs(abs(x)-4.5)<2.29 and (abs(z-16)<4.05 or abs(z+7)<2.21 or abs(z+13)<2.08) then return false end
    return z>=-18.7
end

strike=function(s,x,z)
    local h=s.rift
    s.swing,s.cool=.32,.44
    s.yaw=math.deg(math.atan(x-s.x,z-s.z))
    h.ax,h.az=x,z
    cue(s,"whip")
end
mouse=function(s)
    local o,h=s.objects,s.rift
    local yaw=math.rad(s.yaw)
    local x,z=s.x+.43*cos(yaw),s.z-.43*sin(yaw)
    local u,v=x+.19*cos(yaw)+.37*sin(yaw),z-.19*sin(yaw)+.37*cos(yaw)
    local k=sin(math.pi*math.min(1,s.swing/.32))
    u,v=u+((h.ax or u)-u)*k,v+((h.az or v)-v)*k
    local y=.59+.071*sin(4*s.time)+.68*k
    local d=math.sqrt((x-u)^2+(z-v)^2)
    local head=h.crown and o.kgmouseHead or h.fight and o.ttmouseHead or o.mouseHead
    local wire=h.crown and o.kgmouseWire or h.fight and o.ttmouseWire or o.mouseWire
    pose(head,u,y,v,k*360,s.yaw,18*cos(3*s.time))
    pose(wire,x,.87,z,math.deg(math.atan(.87-y,d)),math.deg(math.atan(u-x,v-z)))
    wire:getTransform().scale=Vec3(1,1,math.sqrt(d*d+(.87-y)^2))
end
local function court(s)
    local o,h,t=s.objects,s.rift,s.time
    local x=h.kingX or 0
    local scale=h.scale or 1
    local y=(.18*sin(t*2.66)+(h.bounce or 0))*scale
    if h.scale or h.restore~=true then
        size(o.riftKing,scale)
        size(o.kingJaw,scale)
        size(o.riftCrown,scale)
        h.restore=true
    end
    local lip=h.talking and .29*abs(sin(t*14)) or .031
    pose(o.riftKing,x,y,-25.5)
    pose(o.kingJaw,x,(4.26-lip)*scale+y,-25.5+1.29*scale)
    pose(o.riftCrown,x,(6.32+.16*sin(t*3))*scale+y+(h.crown or 0),-25.5,0,t*13,6*sin(t*3.8))
    pose(o.riftSeal,x,5.5+y,-27.6,0,0,t*16)
    pose(o.fieldLeaves,1.79*sin(t),.61*cos(t*1.7),2*sin(.57*t))
    pose(o.riftFoam,.48*sin(t),.091*sin(4*t),.16*cos(t*2))
end
local function soldiers(s)
    local o,h,t=s.objects,s.rift,s.time
    for i=1,3 do
        local x=9*(i-2)
        local z=h.enemy and h.enemy[i] or -3
        local live=h.hits[i]<3
        local fly=h.retreat[i]
        local k=i-1
        o["pawn"..k].active=live or fly>0
        o["reserve"..k].active=true
        o["honour"..k].active=live and h.stage>80
        o["threat"..k].active=live and z>2.3
        o["rune"..k].active=h.team==i and live and h.order>.09 and h.order<.38
        pose(o["pawn"..k],x,abs(sin(9*t+k))*.26+2.6*sin(math.pi*fly),z-fly*4,fly*307,7*sin(8*t),7*sin(6*t))
        pose(o["reserve"..k],x,.16*abs(sin(8*t)),h.stage==80 and i==2 and 18.97 or h.team==i and math.max(z+1.49,1.1) or 10.62,0,h.stage==80 and i==2 and 0 or 180,8*sin(6*t))
        if h.enemy then L.defence(s,i,x,z,live) end
        pose(o["honour"..k],x,2.69,z)
        size(o["honour"..k],1-h.hits[i]*.253)
        pose(o["threat"..k],x,.12,5)
        pose(o["rune"..k],x,.21,z,0,t*80)
    end
    o.rally.active=h.enemy~=nil
    pose(o.rally,9*(h.team-2),.12,9,0,t*58)
end
local function flank(s,dt,act)
    local h,o=s.rift,s.objects
    local lane=math.max(1,math.min(3,math.floor(s.x/9+2.5)))
    if act and h.team~=lane then
        h.team=lane
        h.order=.13
        cue(s,"order")
    end
    h.order=h.order-dt
    local attack=act or rm.input.wasKeyPressed("Space")
    local done=0
    for i=1,3 do
        local x,z=9*(i-2),h.enemy[i]
        if h.hits[i]<3 then
            z=z+dt*(h.stage==81 and 1.27 or 1.52)
            if h.team==i and h.order<=0 then
                L.hit(s,i)
                h.hits[i]=h.hits[i]+1
                h.order=1.14
                z=z-.54
                cue(s,"whip")
            end
            if attack and s.cool==0 and near(s,x,z,4.6) then
                strike(s,x,z)
                L.hit(s,i)
                h.hits[i]=h.hits[i]+1
                z=z-1.17
            end
            if h.hits[i]>=3 then h.retreat[i]=.001 end
            h.enemy[i]=z
            if z>=8.6 and h.hits[i]<3 then
                o["torch"..(i-1)].active=false
                cue(s,"breach")
                shoot(s,"lost")
                return
            end
        end
        if h.hits[i]>=3 then
            done=done+1
            if h.retreat[i]>0 then
                h.retreat[i]=h.retreat[i]+dt*1.8
                if h.retreat[i]>1 then h.retreat[i]=0 end
            end
        end
    end
    soldiers(s)
    view(s,s.x*.13,19.7,18.8,-53)
    text(s,nil,"Move to a lane and press E to send Blue","E / A   Order + swing near red      SHIFT / B   Roll",
        "WAVE "..(h.stage-80).." / 2    BLUE   "..({"WEST","MID","EAST"})[h.team].."    HELD "..done.."/3")
    if done==3 then
        local n=h.stage+1
        if n==83 then
            keep(s,272)
            L.start(s,272)
        else
            keep(s,n)
            reset(s,n)
            cue(s,"order")
            shoot(s,"again")
        end
    end
end

local function hurt(s)
    if s.inv>0 then return end
    s.hearts=s.hearts-1
    s.inv,s.stun=1.14,.22
    cue(s,"breach")
    if s.hearts<=0 then shoot(s,"lost") end
end
local function marsh(s,dt,act)
    local o,h=s.objects,s.rift
    local line="Cross the bridges. Find both bronze seals."
    local wide=rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder")
    if wide then h.wide=not h.wide end
    h.map=(h.map or 0)+((h.wide and 1 or 0)-(h.map or 0))*(1-math.exp(-dt*8))
    local a=h.map
    o.riftHaze.active=a<.45
    o.riftArch.active=a<.35
    view(s,s.x*(.89-.79*a),8.21+a*19.61,s.z+6.23-a*3.92,-46-36*a)
    local n=h.stage
    if n==86 then
        line="Through the middle. Descend into the catacombs."
        if s.z< -16.69 then
            keep(s,292)
            C.start(s,292)
            return
        end
    elseif s.z< -3 then
        line=n==83 and "Find the toll crabs in the outer lanes." or n==84 and "One seal left. Go east." or "One seal left. Go west."
    end
    for i=1,2 do
        local x,k=i==1 and -9 or 9,i-1
        local shell=o["shell"..k]
        shell.active=n==83 or n==86-i
        if shell.active then
            pose(shell,x,.09+.14*sin(s.time*3),-11,0,math.deg(math.atan(s.x-x,s.z+11)),9*sin(s.time*4))
            if near(s,x,-11,4.81) then
                line=i==1 and "E / A   Follow Pip to the cider press" or "E / A   Follow Pearl to the fishery"
                if act then
                    local code=276+3*(i-1)+(n==83 and 0 or 6)
                    keep(s,code)
                    T.start(s,code)
                    return
                end
            end
        end
    end
    text(s,nil,line,"WASD   Move     SHIFT / B   Roll     TAB / LB   Map","BRONZE SEALS "..(n==83 and 0 or n==86 and 2 or 1).." / 2")
end

local skip="ENTER / A   Skip"
local function film(s,act)
    local h,o,t=s.rift,s.objects,s.clock
    local take=h.shot
    if take=="river" then
        local k=ease(t/6.6)
        if t<6.6 then
            view(s,-15.8+15.8*k,1.32+10*k,1+17*k,-4-21*k,-76*(1-k),-9*sin(k*math.pi))
            text(s,t>2.4 and "IV    THE RIFT" or nil,t>3.6 and "One thousand seasons. Still at war." or nil,skip)
        else
            local v=ease((t-6.6)/3.6)
            view(s,-1.76+v*.9,1.91-.86*v,23.63-.81*v,-6+13*v,-148-15*v)
            local shrug=sin(math.pi*v)
            pose(o.arm1,-.297,1.49,0,-44*shrug,0,-48*shrug)
            pose(o.arm3,.297,1.49,0,-26*shrug,0,27*shrug)
            pose(o.hero,0,.05,26,0,180+sin(v*6)*16,shrug*4)
            if t<8.38 then
                text(s,nil,"GEORGE   What started it?",skip)
            elseif t<9.51 then
                view(s,-.93,1.22,21.61,0,-19)
                text(s,nil,"BLUE   Red.",skip)
            else
                view(s,.41,1.37,-.67,-3,11)
                text(s,nil,"RED   Blue.",skip)
            end
        end
        if act or t>=10.6 then stand(s,0,26) play(s) end
    elseif take=="brief" then
        local k=ease(t/6.55)
        view(s,1.72-k*.63,1.18+.58*k,21.69,-1,31-11*k)
        pose(o.reserve1,0,.18*abs(sin(6*t)),18.97,0,13*sin(4*t),9*sin(t*6))
        text(s,nil,t<3.4 and "BLUE   We're losing all three lanes." or "GEORGE   Ring the river bells.\nBoth sides. Together.",skip)
        if t>3.4 then
            local signal=sin(math.pi*ease((t-3.4)/3.15))
            pose(o.arm1,-.297,1.49,0,-99*signal,0,-14*signal)
            view(s,-1.71,1.58,18.8,2,-139)
        end
        if act or t>=6.55 then
            keep(s,267)
            B.start(s,267)
        end
    elseif take=="again" then
        local k=ease(t/3.2)
        view(s,10*(1-k),3.1+5*k,12,-12-17*k,23*(1-k))
        text(s,"SECOND WAVE","BLUE   They're coming down the right!",skip)
        if act or t>=4.3 then play(s) end
    elseif take=="open" then
        local k=ease(t/3.65)
        pose(o.riftGate,0,6.93*k,0)
        o.riftArch.active=true
        view(s,1.1*(1-k),.55+1.2*k,-9.53-3.61*k,9+5*k,9*(1-k))
        text(s,"BRONZE CATACOMBS",t>1.61 and "KING   Report both teams." or nil,skip)
        if act or t>=4.71 then o.riftGate.active=false play(s) end
    elseif take=="lost" then
        text(s,h.stage<=82 and "TOWER DOWN" or "OUT OF PLAY","The last order still stands.","ENTER / A   Retry")
        if act then reset(s,h.stage) end
    end
end
function R.update(s,dt,act,cancel)
    local h,o=s.rift,s.objects
    if h.crown and s.phase=="riftShot" then K.update(s,dt,act,cancel) return end
    if h.stage>=292 and s.phase=="riftShot" then C.update(s,dt,act,cancel) return end
    if h.stage>=276 and s.phase=="riftShot" then T.update(s,dt,act,cancel) return end
    L.crowd(s)
    if h.stage>=272 and s.phase=="riftShot" then L.update(s,dt,act) court(s) return end
    if h.stage>=267 and s.phase=="riftShot" then B.update(s,dt,act,cancel) return end
    if s.phase=="riftShot" then
        if h.stage<=82 and h.shot~="lost" then soldiers(s) end
        film(s,act)
        if s.rift then court(s) mouse(s) end
        return
    end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    s.saved=math.max(0,s.saved-dt)
    dt=math.min(dt,.075)
    if h.crown then K.update(s,dt,act,cancel) return end
    if h.stage>=292 then C.update(s,dt,act,cancel) return end
    if h.stage>=276 then T.update(s,dt,act,cancel) return end
    if h.stage>=272 then
        move(s,dt,cancel)
        L.update(s,dt,act)
        court(s)
        mouse(s)
        return
    end
    if h.stage>=267 then B.update(s,dt,act,cancel) return end
    move(s,dt,cancel)
    if h.stage==80 then
        soldiers(s)
        view(s,s.x*.84,4.83,s.z+6.87,-16)
        local ready=s.z<=22 and abs(s.x)<2.82
        text(s,nil,ready and "E / A   Take command" or "Meet Blue under the arch","WASD / STICK   Move     SHIFT / B   Roll")
        if act and ready then
            stand(s,0,20.78)
            cue(s,"voice4")
            shoot(s,"brief")
        end
    elseif h.stage<=82 then flank(s,dt,act)
    else marsh(s,dt,act) end
    court(s)
    mouse(s)
end
return R