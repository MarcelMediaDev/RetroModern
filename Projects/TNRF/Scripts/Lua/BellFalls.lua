-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/BellFalls.lua
--  Description: George calls a temporary truce at the river bells.
-- =====================================================================================================================

local B={}
local pose,view,text,checkpoint,move,music,stand,shoot,play,reset
function B.bind(a,b,c,d,e,f,g,h,i,j)
    pose,view,text,checkpoint,move,music,stand,shoot,play,reset=a,b,c,d,e,f,g,h,i,j
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function close(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function snap(x,z)
    return math.floor(x/9+.5)*9,math.floor((z+4)/8+.5)*8-4
end
function B.bounds(x,z)
    local u,v=snap(x,z)
    if abs(z)>12.82 or abs(x)>18.84 or abs(u)>18 or abs(v)>12 then return false end
    if (u-x)^2+(v-z)^2<4.12 then return true end
    return (abs(x-u)<.97 and abs(z)<=12) or (abs(z-v)<.97 and abs(x)<=18)
end
local notes={{-18,4},{-9,-4},{9,4},{18,-4}}
local function canCall(p,x,z)
    return not p.done and not p.go and x*p.side>0 and
        ((abs(x-p.x)==9 and z==p.z) or (abs(z-p.z)==8 and x==p.x))
end
local function draw(s)
    local conducting=s.rift.conduct or false
    for _,key in ipairs({"bfAim","bfPulse","bfBaton"}) do s.objects[key].active=conducting end
    for i=1,3 do
        local pad=s.objects["bfBeat"..i]
        pad.active=conducting
        if conducting then pose(pad,(i-2)*3.19,.03,-12) end
    end
    local o,h,t=s.objects,s.rift,s.time
    pose(o.bfSpray,0,-(t*6%1.5),0)
    pose(o.bfLeaf,1.18*sin(t),.39*cos(t*1.6),1.37*cos(t*.48))
    pose(o.bfTide,.39*cos(t),.023*sin(t*3),.37*sin(t))
    pose(o.bfGate,0,h.open or 0,-14)
    for j,n in ipairs(notes) do
        local k=o["bfNote"..j]
        k.active=not h.found[j]
        pose(k,n[1],.81+.151*sin(t*4+j),n[2],0,37*sin(t*2+j))
    end
    for i,p in ipairs(h.runners) do
        local u=p.go and ease(p.go/.88) or 0
        local x=p.x+((p.tx or p.x)-p.x)*u
        local z=p.z+((p.tz or p.z)-p.z)*u
        if conducting or h.shot=="together" then
            x=5.91*p.side
            z=-12
            p.yaw=-41*p.side
            if h.shot=="together" then x=x-4.34*p.side*ease(s.clock/2.13) end
        end
        local hop=abs(sin(t*12))*(p.go and .41 or .096)
        if h.when and (h.ping==0 or h.ping==p.side) then
            hop=hop+.81*sin(math.pi*ease((s.time-h.when)/.41))
        end
        if h.shot=="together" then hop=.27*abs(sin(t*12))*(1-ease(s.clock/2.13)) end
        pose(o["bfPage"..i],x+.63*p.side,.06+hop,z,0,p.yaw or -18*p.side,9*sin(t*5))
        pose(o["bfHalo"..i],x,.093,z,0,t*39)
        local ring=h.ring==i and sin(s.clock*8)*36*math.exp(-s.clock*.54) or 0
        pose(o["bfBell"..i],18*p.side,3.89,-13,0,0,ring)
        local a=h.t*1.26+i*2.34
        local gx=p.side*(13.5+6.39*sin(a))
        local gy=math.max(-1.67,1.06-abs(cos(a))*2.82)
        pose(o["bfGator"..i],gx,gy,0,0,cos(a)*p.side>0 and 90 or -90,-12*cos(a))
        pose(o["bfWake"..i],gx,-1.78,0,0,82*t)
        p.gx,p.gy=gx,gy
    end
    local j=0
    for x=-18,18,9 do
        for z=-12,12,8 do
            j=j+1
            local obj=o["bfMark"..j]
            obj.active=canCall(h.runners[x<0 and 1 or 2],x,z)
            if obj.active then pose(obj,x,.24+.074*sin(5*t),z,0,t*67) end
        end
    end
    o.bfChime.active=h.ring~=nil
    if h.ring then pose(o.bfChime,h.ring==1 and -18 or 18,1+s.clock*.87,-12.61,0,t*149) end
end
function B.start(s,n)
    local o=s.objects
    o.rift.active=false
    o.bf.active=true
    rm.scene.setFog(Vec3(.149,.324,.321),14,58)
    o.skyLight:setProperty("Light","intensity",2.67)
    local h={stage=n,t=0,runners={},found={},map=0,open=0}
    s.rift=h
    for i=1,2 do
        local done=n==267+i or n>=270
        local side=2*i-3
        h.runners[i]={side=side,x=(done and 18 or 9)*side,z=done and -12 or 12,done=done}
        if done then h.found[2*i-1],h.found[2*i]=true,true end
    end
    s.hearts=s.bonus and 6 or 5
    stand(s,0,n>=270 and -12 or 12)
    music(s,52)
    draw(s)
    view(s,0,12,s.z+9,-52)
    if n==267 then shoot(s,"falls") else play(s) end
end
local function arrive(s,i,p)
    local h=s.rift
    p.x,p.z,p.go,p.yaw=p.tx,p.tz,nil,nil
    for j,n in ipairs(notes) do
        if n[1]==p.x and n[2]==p.z and not h.found[j] then
            h.found[j]=true
            cue(s,i==1 and "bfLow" or "bfHigh")
        end
    end
    if p.z==-12 and abs(p.x)==18 and h.found[i*2-1] and h.found[i*2] then
        p.done=true
        h.ring=i
        h.stage=h.runners[3-i].done and 270 or 267+i
        checkpoint(s,h.stage,false)
        cue(s,i==1 and "bfLow" or "bfHigh")
        shoot(s,"bell")
    end
end
local bars={{-1,0,1,0,1,-1,0,-1},{1,0,-1,-1,0,1,1,0}}
local function begin(s)
    local h=s.rift
    stand(s,0,-12)
    h.conduct=true
    h.beat,h.tick=1,0
    h.rest=h.stage==271 and 1.464 or 0
    music(s,53)
    play(s)
end
local function band(s,dt)
    local h,o=s.rift,s.objects
    local bar=h.stage==270 and 1 or 2
    local step=bar==1 and 1.464 or .732
    local target=bars[bar][h.beat]
    local nextStep=bars[bar][h.beat+1]
    local mark=target*3.19
    local title=bar==1 and "COUNT IN" or "DOUBLE TIME"
    local line="Stand in the gold circle as it closes."
    local hint="A / D or stick     Next step = diamond"
    if h.rest>0 then
        h.rest=h.rest-dt
        line=h.miss and "GEORGE   Back to the top of that bar." or "GEORGE   Twice as quick!"
    else h.tick=h.tick+dt end
    local a=math.min(1,h.tick/step)
    local r=1+1.07*(1-a)
    view(s,0,7.71,-3.12,-37)
    pose(o.bfPulse,mark,.18,-12)
    o.bfPulse:getTransform().scale=Vec3(r,1,r)
    pose(o.bfAim,mark,0,-12,0,s.time*81)
    o.bfBaton.active=nextStep~=nil
    if nextStep then pose(o.bfBaton,nextStep*3.19,2.59+.29*sin(a*math.pi),-12,0,0,19*sin(s.time*6)) end
    local names={"BLUE","BOTH","RED"}
    local nextLabel=nextStep and ("    NEXT "..names[nextStep+2]) or ""
    text(s,nil,line,hint,title.."    "..h.beat.." / 8    "..names[target+2]..nextLabel)
    if h.tick<step then return end
    if abs(s.x-mark)>1.23 then
        cue(s,"bfWrong")
        h.miss=true
        h.beat,h.rest,h.tick=1,1.464,0
        return
    end
    cue(s,({"bfLow","bfBoth","bfHigh"})[target+2])
    h.ping,h.when=target,s.time
    h.tick=h.tick-step
    h.beat=h.beat+1
    if h.beat>8 then
        if bar==1 then
            h.stage=271
            checkpoint(s,271,false)
            h.miss=false
            h.rest,h.beat=1.464,1
        else
            h.conduct=false
            music(s,52)
            stand(s,0,-12)
            shoot(s,"together")
        end
    end
end
local function film(s,act)
    local h,t=s.rift,s.clock
    local skip="ENTER / A   Skip"
    if h.shot=="falls" then
        local line
        if t<4.61 then
            local a=ease(t/4.61)
            view(s,-18+18*a,1.38+10.71*a,-8+21*a,4-28*a,-16+16*a,7*sin(a*3.14))
        elseif t<8.19 then
            view(s,-10.71,1.43,15.41,-7,-17)
            line="BLUE   I can't ring without his bell."
        elseif t<11.48 then
            view(s,10.71,1.43,15.41,-7,17)
            line="RED   Don't tell him. I can't read music."
        else
            local a=ease((t-11.48)/4.1)
            view(s,0,6+12*a,21.81,-31-23*a)
            line="GEORGE   Watch my feet. I'll count you in."
        end
        text(s,t<4.61 and "BELL FALLS" or nil,line,skip)
        if act or t>=15.61 then play(s) end
    elseif h.shot=="bell" then
        local side=h.ring==1 and -1 or 1
        local both=h.stage==270
        if t<3.6 then
            local k=ease(t/3.6)
            view(s,side*(15.61+2*k),1.72+1.72*k,-6.74-k,7-13*k,-side*(24-19*k))
            text(s,nil,both and "RED   Was that us?" or "GEORGE   Hold that note.",skip)
        elseif both then
            view(s,0,2.71,-4.6-.41*(t-3.6),1)
            text(s,nil,"GEORGE   One more thing. A bit of harmony.",skip)
        else
            view(s,0,21,7,-62)
            text(s,nil,"Now lead the other runner.",skip)
        end
        if act or t>=(both and 7.36 or 5.67) then
            h.ring=nil
            play(s)
        end
    elseif h.shot=="together" then
        local a=ease(t/3.26)
        h.open=4.71*ease((t-2.11)/2.61)
        view(s,0,3.71-2.42*a,-1.56-4.7*a,-12+14*a)
        local o=s.objects
        local turn=ease((t-.4)/1.64)
        local look=ease((t-4.41)/1.01)
        pose(o.hero,0,.068+.021*abs(sin(4*t)),-12,0,180-236*turn+117*look)
        local wave=sin(math.pi*ease((t-5.4)/2.53))
        pose(o.arm3,.297,1.49,0,-121*wave,0,wave*(21+16*sin(13*t)))
        if t>2.1 and not h.sung then h.sung=true cue(s,"bfBoth") end
        text(s,nil,t>=2.1 and (t<5.13 and "BLUE   Best thing we've done in years." or "RED   Same time tomorrow?") or nil,skip)
        if act or t>=8.16 then
            checkpoint(s,81,false)
            s.objects.bf.active=false
            s.objects.rift.active=true
            rm.scene.setFog(Vec3(.424,.299,.36),18,76)
            s.objects.skyLight:setProperty("Light","intensity",3.2)
            reset(s,81)
        end
    elseif h.shot=="lost" then
        text(s,"WASHED OUT","The bells remember.","ENTER / A   Retry")
        if act then B.start(s,h.stage) end
    end
end
function B.update(s,dt,act,cancel)
    local h=s.rift
    if s.phase=="riftShot" then
        film(s,act)
        if s.rift==h then draw(s) end
        return
    end
    h.t=h.t+dt
    move(s,dt,cancel and not h.conduct)
    if h.conduct then
        draw(s)
        band(s,dt)
        return
    end
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then h.wide=not h.wide end
    h.map=h.map+((h.wide and 1 or 0)-h.map)*(1-math.exp(-dt*7))
    local a=h.map
    view(s,s.x*(.86-.86*a),14.8+a*16.2,(s.z*.962+9.6)*(1-a)+3.91*a,-56-27*a)
    local x,z=snap(s.x,s.z)
    local p=h.runners[x<0 and 1 or 2]
    local line="Lead each runner to two notes, then a bell."
    local hint="E / A   Call on gold dots     TAB / LB   Map"
    if h.stage>=270 then
        line="Return to the gate between the bells."
        if close(s,0,-12,2.07) then
            line="E / A   Conduct the two bells"
            if act then
                begin(s)
                return
            end
        end
    elseif x~=0 then
        local i=x<0 and 1 or 2
        local count=(h.found[i*2-1] and 1 or 0)+(h.found[i*2] and 1 or 0)
        local msg=i==1 and "BLUE   " or "RED   "
        if p.done then line=i==1 and "Cross east to Red." or "Cross west to Blue."
        elseif p.go then line=msg.."On my way!"
        elseif canCall(p,x,z) and close(s,x,z,1.87) then
            line=msg.."E / A   Call here      Notes "..count.." / 2"
            if act then
                p.go,p.tx,p.tz=0,x,z
                p.yaw=math.deg(math.atan(x-p.x,z-p.z))
                cue(s,"bfStep")
            end
        elseif count==2 then line=msg.."Lead me to my bell."
        else line=msg.."Call from the next gold circle.   "..count.." / 2" end
    end
    draw(s)
    for i,v in ipairs(h.runners) do
        if v.go then
            v.go=v.go+dt
            if v.go>=.88 then
                arrive(s,i,v)
                if h.ring then return end
            end
        end
        if abs(s.z)<3 and abs(s.x)>6 then
            hint="SHIFT / B   Roll past the snappers"
            if s.inv<=0 and v.gy>-.38 and close(s,v.gx,0,1.61) then
                s.hearts=s.hearts-1
                s.inv,s.stun=1.24,.17
                cue(s,"breach")
                if s.hearts==0 then shoot(s,"lost") return end
            end
        end
    end
    text(s,nil,line,hint,"HP "..s.hearts.."     BELL FALLS     BELLS "..(h.stage>=270 and 2 or h.stage==267 and 0 or 1).." / 2")
end
return B