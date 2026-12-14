-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/ExtraTime.lua
--  Description: Extra time on the River of Blame.
-- =====================================================================================================================

local L={}
local pose,view,text,keep,reset,stand,music,shoot,play
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(a)
    a=math.min(1,math.max(0,a))
    return a*a*(3-2*a)
end
local function cue(s,k) rm.audio.play(s.objects[k]) end
local function scale(obj,v) obj:getTransform().scale=Vec3(v,v,v) end
function L.bind(a,b,c,d,e,f,g,h,i)
    pose,view,text,keep,reset,stand,music,shoot,play=a,b,c,d,e,f,g,h,i
end
function L.clear(s)
    local o=s.objects
    o.lsMatch.active=false
    for i=1,3 do
        o["lsShock"..i].active=false
        o["lsAlert"..i].active=false
    end
end
function L.crowd(s)
    local t=s.time
    for i=1,3 do
        pose(s.objects["lsCrowd"..i],0,.34*abs(sin(t*4.6+i)),0)
    end
end
function L.hit(s,i)
    local h=s.rift
    h.pop=h.pop or {}
    h.pop[i]={time=s.time,z=h.enemy[i]}
end
function L.defence(s,i,x,z,live)
    local o,h,t=s.objects,s.rift,s.time
    local alert=o["lsAlert"..i]
    alert.active=live and z>3
    if alert.active then pose(alert,x,.31+.18*sin(9*t),9,0,t*86) end
    local pop=h.pop and h.pop[i]
    local obj=o["lsShock"..i]
    obj.active=pop and t-pop.time<.43 or false
    if obj.active then
        local d=(t-pop.time)/.43
        pose(obj,x,1.23+d,pop.z,0,0,d*113)
        scale(obj,.41+1.33*d)
    end
    h.guard=h.guard or {10.62,10.62,10.62}
    local aim=h.team==i and live and math.max(z+1.49,1.1) or 10.62
    local g=h.guard[i]
    local limit=math.min(.075,math.max(0,t-(h.lastGuard or t-.05)))*17.2
    if i==3 then h.lastGuard=t end
    local step=math.max(-limit,math.min(limit,aim-g))
    h.guard[i]=g+step
    pose(o["reserve"..(i-1)],x,.17*abs(sin(9*t))+.32*abs(step),g+step,0,step>.26 and 0 or 180,11*sin(6*t))
end
local function official(s,x,y,z,yaw,flag)
    local o,t=s.objects,s.time
    y=y+.104*sin(t*4)
    local a=math.rad(yaw)
    local u,v=cos(a),sin(a)
    local function part(k,dx,dy,dz,roll)
        pose(o[k],x+u*dx+v*dz,y+dy,z+u*dz-v*dx,0,yaw,roll or 0)
    end
    part("lsRef",0,0,0)
    part("lsWhistle",0,1.19+.057*sin(t*17),2.27,7*sin(t*4))
    for j=1,2 do
        local d=2*j-3
        part("lsArm"..j,1.36*d,.18+.26*flag,.18,d*(9+5*sin(t*5)-61*flag))
        part("lsEye"..j,.74*d+math.max(-.16,math.min(.16,(s.x-x)*.024)),2.26,1.83)
        part("lsBoot"..j,.86*d,-1.72+.16*d*sin(t*5),.12+.28*d*cos(t*5))
    end
end
local function cell(s,i,x,z,raised)
    local o=s.objects
    pose(o["lsCage"..i],x,raised,z,0,5*sin(s.time*2+i))
    pose(o["lsPage"..i],x,.06+.146*abs(sin(s.time*6+i)),z,0,19*sin(s.time*3+i))
end
local function prepare(s)
    local o=s.objects
    for _,key in ipairs({"lsClock","lsHand","lsFlash","lsGoal","lsBlush","lsSpark","lsLine","lsTrack","rally"}) do o[key].active=false end
    for i=1,3 do
        o["lsGuard"..i].active=false
        if i<=2 then
            for _,k in ipairs({"lsCage","lsPage","lsTicket","lsRing","lsBar"}) do o[k..i].active=false end
        end
    end
end
function L.start(s,n)
    reset(s,83)
    local h,o=s.rift,s.objects
    h.stage,h.t,h.round=n,0,1
    h.saved={n==274,n==275}
    h.mark=0
    h.side=0
    h.active=0
    h.back=0
    h.lastX,h.lastZ=0,9
    h.lives=3
    o.riftHaze.active=false
    o.lsMatch.active=true
    prepare(s)
    stand(s,0,9)
    official(s,0,3,-8,0,0)
    music(s,n==272 and 54 or 55)
    if n<=273 then
        shoot(s,n==272 and "appeal" or "custody")
    else play(s) end
end
function L.bounds(s,x,z)
    if z>10.11 or abs(x)>10.55 then return false end
    if s.rift.stage==272 then return z>=5.39 end
    if s.rift.active~=0 and abs(x-9*(s.rift.active*2-3))>2.58 then return false end
    if z< -6.22 then return false end
    if abs(z)<4.53 then return math.min(abs(x),abs(abs(x)-9))<1.48 end
    return true
end
local charges={{1,2},{2,3},{1,3}}
local lane={"WEST","MID","EAST"}
local function covered(s,i)
    return s.rift.mark==i or (abs(s.x-9*(i-2))<2.13 and s.z>6.86)
end
local function penalty(s,dt,act)
    local o,h,t=s.objects,s.rift,s.time
    local c=charges[h.round]
    local duration=({6.91,6.21,5.93})[h.round]
    h.t=h.t+dt
    local k=math.min(1,h.t/duration)
    local switch=h.round==3 and ease((h.t-1.68)/.61) or 1
    if switch>0 and h.round==3 and not h.feint then
        h.feint=true
        cue(s,"lsPip")
    end
    local laneHere=math.floor(s.x/9+2.5)
    if act and not h.result and abs(s.x-9*(laneHere-2))<2.31 and s.z>6.86 then
        h.mark=laneHere
        cue(s,"order")
    end
    local hit=h.t-duration
    local f=ease(hit/1.48)
    local pass=h.result=="win"
    official(s,0,2.29,-7.12,-s.x*1.1,k+.7*sin(f*3.14))
    o.lsClock.active=true
    o.lsHand.active=true
    pose(o.lsClock,-5.42,3.23,-6.94)
    pose(o.lsHand,-5.42,3.23,-6.69,0,0,-360*k)
    if h.mark>0 then
        local x=9*(h.mark-2)
        h.side=h.side+(x-h.side)*(1-math.exp(-dt*12))
        o.reserve1.active=true
        pose(o.reserve1,h.side,.11+abs(sin(9*t))*.24,7.53,0,180,6*sin(11*t))
        o.rally.active=true
        pose(o.rally,x,.146,9,0,t*89)
    end
    for i=1,3 do
        local guard=o["lsGuard"..i]
        guard.active=covered(s,i)
        if guard.active then pose(guard,9*(i-2),.06,9,0,t*44) end
    end
    for j,i in ipairs(c) do
        local x=9*(i-2)
        if j==2 then x=x-9*(1-switch) end
        for _,name in ipairs({"lsRing","lsBar","lsTicket"}) do o[name..j].active=true end
        pose(o["lsRing"..j],x,.15,9,0,51*t)
        pose(o["lsBar"..j],x,.059,.43)
        local z=-6.19+13.52*k
        pose(o["lsTicket"..j],x,1.81+.17*sin(t*6)+4.3*sin(math.pi*f),z-(pass and 16 or -2)*f,-21+390*f,0,8*sin(4*t)+420*f)
        scale(o["lsTicket"..j],1-.86*f)
    end
    view(s,s.x*.071,24.41,19.68,-54,0,hit>0 and 2.6*sin(hit*47)*(1-f) or 0)
    if k==1 and not h.result then
        pass=covered(s,c[1]) and covered(s,c[2])
        h.result=pass and "win" or "miss"
        if not pass then h.lives=h.lives-1 end
        cue(s,pass and "lsSafe" or "lsCrash")
        o.lsFlash.active=true
    end
    if k==1 then
        pose(o.lsFlash,0,2.71,-6.2,0,0,186*f)
        scale(o.lsFlash,.13+f*2.3)
    end
    local line="Hold "..lane[c[1]].." and "..lane[c[2]].." when the cards arrive."
    if switch==0 then line="Hold WEST and MID when the cards arrive."
    elseif switch<1 then line="He's switching lanes!" end
    if h.result then line=pass and "BOTH HELD" or "Uncovered! Leave Blue on one circle." end
    text(s,nil,line,"E / A   Station Blue here     Stand on the other",
        "APPEAL "..h.round.." / 3     BLUE   "..(lane[h.mark] or "FREE").."     CHANCES "..h.lives)
    if f>=1 then
        o.lsFlash.active=false
        if h.lives==0 then shoot(s,"rejected") return end
        if pass and h.round==3 then
            keep(s,273)
            L.start(s,273)
            return
        end
        if pass then h.round=h.round+1 end
        h.t,h.result,h.feint=0,nil,nil
        cue(s,"lsPip")
    end
end
local function rescue(s,dt,act)
    local h,o,t=s.rift,s.objects,s.time
    local elapsed=h.t+dt
    h.t=elapsed%6.8
    local red=h.t>=4.8
    local warn=h.t>=3.83 and not red
    if elapsed>=6.8 then
        h.warned,h.penalty,h.seen=nil,nil,nil
        cue(s,"bfStep")
    end
    if warn and not h.warned then cue(s,"lsTurn") h.warned=true end
    if red and not h.seen then h.seen=true cue(s,"lsPip") end
    local turn=ease((h.t-3.89)/.94)-ease((h.t-6.54)/.26)
    official(s,0,2.49,-10.43,180*(1-turn)-turn*s.x*2,turn)
    o.lsBlush.active=red
    o.lsTrack.active=not red and not warn
    o.lsLine.active=red
    pose(o.lsBlush,0,1.61,-5.93)
    pose(o.lsTrack,0,1.61,-5.93)
    pose(o.lsLine,0,.16,1.39*sin(t*9))
    local line="Get the runners out of the cages."
    local hint="Move on green. Stand still on red."
    if red then
        line="FREEZE"
        if (abs(s.x-h.lastX)+abs(s.z-h.lastZ)>.007 or act) and not h.penalty then
            h.penalty=true
            s.hearts=s.hearts-1
            s.stun=.29
            cue(s,"lsCrash")
            if s.hearts<=0 then shoot(s,"rejected") return end
        end
        if h.penalty then line="Spotted! Wait for green." end
    elseif warn then line="He's turning! Stop now." end
    h.lastX,h.lastZ=s.x,s.z
    for i=1,2 do
        local x=i==1 and -9 or 9
        local cage,page=o["lsCage"..i],o["lsPage"..i]
        local here=abs(s.x-x)<2.49 and s.z< -4.86
        local released=h.active==i
        page.active=true
        cage.active=not h.saved[i] and (not released or h.back<.76)
        if h.saved[i] then
            pose(page,x,.16*abs(sin(t*5)),9,0,180,9*sin(t*6))
        elseif not released then
            cell(s,i,x,-7.67,0)
            if here and not red and h.active==0 then
                line="E / A   Lift the "..(i==1 and "blue" or "red").." cage"
                if act then
                    h.active=i
                    h.back=0
                    cue(s,"lsSafe")
                end
            end
        else
            h.back=h.back+dt
            local f=ease(h.back/.76)
            pose(cage,x,f*7.69,-7.67)
            pose(page,x+.48*(i*2-3),.15+.24*abs(sin(t*9)),-7.67+(math.max(-7.67,s.z-1.53)+7.67)*f,0,0,7*sin(8*t))
            o.lsGoal.active=true
            pose(o.lsGoal,x,.22,9,0,61*t)
            if not red and not warn then line="Bring "..(i==1 and "Blue west" or "Red east").." to the green circle." end
            if not red and abs(s.x-x)<1.94 and s.z>=7.21 then
                h.saved[i]=true
                h.active=0
                h.t=0
                h.warned,h.seen,h.penalty=nil,nil,nil
                o.lsGoal.active=false
                cue(s,"lsFree")
                if h.saved[3-i] then
                    prepare(s)
                    stand(s,0,6.19)
                    o.mouseHead.active=false
                    o.mouseWire.active=false
                    shoot(s,"dismissed")
                    return
                end
                keep(s,273+i)
                s.hearts=s.bonus and 6 or 5
                line="Safe! Find the other runner."
            end
        end
    end
    view(s,s.x*.39,27.62,18.59,-59,0,0)
    local label=red and "STOP" or warn and "WAIT" or "RUN"
    local left=math.ceil((red and 6.8 or 4.8)-h.t)
    text(s,nil,line,hint,"HP "..s.hearts.."    "..label.."  "..left.."    HOME "..(h.stage==273 and 0 or 1).." / 2")
end
local function movie(s,act)
    local o,h,t=s.objects,s.rift,s.clock
    local skip="ENTER / A   Skip"
    local line,title
    local duration
    if h.shot=="appeal" then
        duration=13.14
        local a=ease(t/3.89)
        local b=ease((t-3.89)/2.34)
        official(s,0,11.11-8.08*a,-6.19,360*a,b)
        if t<3.89 then
            view(s,4.11-2.46*a,1.06,6.72-3.16*a,19-4*a,17-9*a,9*sin(3.14*a))
            if t>2.91 and not h.pip then cue(s,"lsPip") h.pip=true end
        elseif t<7.82 then
            title="THE LINESMAN"
            line="Unauthorised harmony. Both teams."
            view(s,1.84-3.21*b,4.61,-.22+.9*b,2,19-32*b)
        elseif t<10.44 then
            local a=sin(3.14*ease((t-7.82)/2.62))
            pose(o.arm1,-.297,1.49,0,-66*a,0,-41*a)
            pose(o.arm3,.297,1.49,0,-66*a,0,41*a)
            view(s,1.83,1.61,6.13,-4,149)
            line="GEORGE   You can't send everyone off."
        else
            pose(o.arm1,-.297,1.49,0)
            pose(o.arm3,.297,1.49,0)
            view(s,0,7.33,11.16,-14)
            line="Two cards. Two bridges. Fancy an appeal?"
            for i=1,2 do
                o["lsTicket"..i].active=true
                pose(o["lsTicket"..i],(i*2-3)*3.81,3.31,-2.21,-7,0,(i*2-3)*18)
            end
        end
    elseif h.shot=="custody" then
        duration=10.4
        local a=ease(t/4.6)
        official(s,0,3.24,-11,180*ease((t-5.6)/2.21),1-a)
        for i=1,2 do
            o["lsCage"..i].active=true
            o["lsPage"..i].active=true
            cell(s,i,9*(2*i-3),-7.67,6*(1-ease((t-(i-1)*2.31)/1.46)))
        end
        if t<4.6 then
            local x=t<2.31 and -9 or 9
            view(s,x+.94,1.39,-3.31,1,12)
            line=x<0 and "BLUE   He can't see us when he turns." or "RED   Nobody move on the whistle."
        else
            view(s,0,5.81,-.93,-8)
            line=t<7 and "LINESMAN   I'm counting to five." or "GEORGE   Let's get you both home."
        end
    elseif h.shot=="dismissed" then
        duration=11.6
        local a=ease(t/3.91)
        official(s,0,3.31+16*a*a,-11-8*a,720*a,1)
        o.lsSpark.active=true
        pose(o.lsSpark,sin(t),4.31-.79*t,1)
        for i=1,2 do
            o["lsPage"..i].active=true
            pose(o["lsPage"..i],(i*2-3)*(9-7.36*a),.1+.24*abs(sin(8*t)),6.19,0,37*(3-2*i),7*sin(6*t))
        end
        if t<3.91 then
            view(s,0,1.26,-2.33,16+36*a,0,7*sin(a*3.14))
            line="LINESMAN   I'm taking this upstairs!"
        else
            local b=ease((t-3.91)/7.69)
            pose(o.hero,0,.08,6.19,0,-58+116*ease((t-6.61)/1.63))
            pose(o.shade,0,.061,6.19)
            o.mouseHead.active=false
            o.mouseWire.active=false
            view(s,-.54+1.08*b,1.29+.61*b,10.61+.47*b,-4-5*b,-6+12*b)
            line=t<7.43 and "BLUE   We still need to get through the gate." or "RED   Two crabs. Two keys. Mind the claws."
        end
    else
        text(s,"APPEAL DENIED","One more go?","ENTER / A   Retry")
        if act then L.start(s,h.stage) end
        return
    end
    text(s,title,line,skip)
    if act or t>=duration then
        prepare(s)
        if h.shot=="dismissed" then
            keep(s,83)
            reset(s,83)
        else
            h.lastX,h.lastZ=s.x,s.z
            play(s)
        end
    end
end
function L.update(s,dt,act)
    if s.phase=="riftShot" then movie(s,act)
    elseif s.rift.stage==272 then penalty(s,dt,act)
    else rescue(s,dt,act) end
end
return L