-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Glasshouse.lua
--  Description: Fin, the living stone garden and the royal greenhouse.
-- =====================================================================================================================

local Royal=require("RoyalFive")
local Pool=require("SunkenClock")
local G={}
local pose,view,text,phase,checkpoint,move,music
function G.bind(p,v,t,f,c,m,b)
    pose,view,text,phase,checkpoint,move,music=p,v,t,f,c,m,b
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.garden.shot=key
    phase(s,"gardenShot")
end
local function keep(s,n)
    s.garden.stage=n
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
local function beam(o,x,z,u,v,y)
    local dx,dz=u-x,v-z
    pose(o,x,y,z,0,math.deg(math.atan(dx,dz)))
    o:getTransform().scale=Vec3(1,1,math.max(.01,math.sqrt(dx*dx+dz*dz)))
end
local faces={{-12,0,1},{12,0,2},{12,-12,3},{0,-12,2},{0,-21}}
local direction={"SOUTH","EAST","NORTH","WEST"}
local function open(s)
    phase(s,"patio")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end
function G.clear(s)
    local o=s.objects
    o.yPool.active=false
    o.xHouse.active=false
    o.wPark.active=false
    o.nursery.active=false
    o.glass.active=false
    o.crownCourt.active=false
    o.spade.active=false
    s.garden=nil
end
-- The Long Border. Each ornament follows Fin's actual route around the beds.
local names={"Hare","Snail"}
local crossings={{18,7},{20,-7}}
local function mist()
    rm.scene.setFog(Vec3(.73,.797,.61),20,64)
end
local function beginBorder(s,stage)
    local o,g=s.objects,s.garden
    o.nursery.active=false
    o.glass.active=false
    o.wPark.active=true
    g.border=true
    g.pets={}
    g.scrape=0
    for j=1,2 do
        local home=stage==250+j or stage==253
        g.pets[j]={x=(j*2-3)*(home and 8 or 18),z=home and -14 or 15,home=home,yaw=0,stride=0}
    end
    if g.pets[2].home then g.growth={1,1} end
    g.lift=stage==253 and 1 or 0
    stand(s,0,stage==253 and -14 or 19)
    mist()
    music(s,41)
    view(s,0,10.6,s.z+7,-52)
    if stage==45 then shoot(s,"border") else open(s) end
end
local function inBorder(g,x,z)
    local u=math.abs(x)
    if u>24.67 or z>21.73 or z< -20.84 then return false end
    for j,p in ipairs(g.pets) do
        if j~=g.follow and (x-p.x)^2+(z-p.z)^2<1.85 then return false end
    end
    if u<4.52 and math.abs(z)<11.53 then return false end
    if u>8.58 and u<14.39 and math.abs(z-12.77)<1.04 then return false end
    if u>5.61 and u<22.4 and z< -18.45 then return false end
    if math.abs(u-22)<1 and math.abs(z-16)<1 then return false end
    if u>4.53 and u<12 and math.abs(z+17)<.94 then return false end
    if x<0 then
        if x< -10.61 and math.abs(z-7)<1.18 then return false end
        if x> -19.4 and x< -10.61 and math.abs(z-8.46)<.92 then return false end
        if x> -17.36 and math.abs(z+4)<1.18 then return false end
        if x> -15.86 and x< -8.14 and math.abs(z+2.54)<.92 then return false end
    else
        if x>12.61 and math.abs(z-1)<1.18 then return false end
        if x>14.1 and x<21.9 and math.abs(z-1.96)<.71 then return false end
        for j,p in ipairs(crossings) do
            if math.abs(z-p[2])<2.32 and (g.growth[j]<1 or math.abs(x-p[1])>1) then return false end
        end
    end
    return true
end
local function lead(s,dt)
    local g=s.garden
    local j=g.follow
    if not j then return end
    local p=g.pets[j]
    local trail=g.trail
    local last=trail[#trail]
    if not last or (last.x-s.x)^2+(last.z-s.z)^2>.04 then
        trail[#trail+1]={x=s.x,z=s.z}
    end
    local dx,dz=p.x-s.x,p.z-s.z
    local d=math.sqrt(dx*dx+dz*dz)
    local a=math.rad(s.yaw)
    p.frozen=dx*math.sin(a)+dz*math.cos(a)>.62*d
    local step=dt*(j==1 and 5.55 or 4.83)
    p.moving=false
    if not p.frozen and (#trail>7 or d>1.29) then
        while #trail>0 and step>0 do
            local u,v=trail[1].x-p.x,trail[1].z-p.z
            local r=math.sqrt(u*u+v*v)
            if r>.001 then
                p.yaw=math.deg(math.atan(u,v))
                p.x=p.x+u*math.min(1,step/r)
                p.z=p.z+v*math.min(1,step/r)
                p.stride=p.stride+math.min(step,r)
                p.moving=true
            end
            if r<=step then table.remove(trail,1) end
            step=step-r
        end
    end
    if p.moving then
        g.scrape=g.scrape-dt
        if g.scrape<=0 then cue(s,"wGrind") g.scrape=j==1 and .46 or .72 end
    end
    if (p.x-(j*2-3)*8)^2+(p.z+14)^2<3.42 then
        p.home,p.moving,p.frozen=true,false,false
        p.x,p.z,p.yaw=(j*2-3)*8,-14,0
        if near(s,p.x,p.z,1.62) then stand(s,p.x+(3-2*j)*1.92,p.z) end
        g.follow,g.trail=nil,nil
        keep(s,g.pets[3-j].home and 253 or 250+j)
        cue(s,"wHome")
        g.subject=j
        shoot(s,"home")
    elseif #trail>720 then
        -- A long detour can strand the pair on opposite sides of the fountain.
        p.x,p.z,p.yaw,p.moving=(j*2-3)*18,15,0,false
        g.follow,g.trail=nil,nil
    end
end
local function animateBorder(s)
    local o,g,t=s.objects,s.garden,s.time
    pose(o.wDoor,0,-7*g.lift,-21.61)
    pose(o.wFlow,0,.112*math.cos(6*t),0,0,36*t)
    pose(o.wDrift,1.66*math.sin(t*.52),math.sin(t*.78),1.49*math.cos(t*.43),0,4*math.sin(t*.24))
    for j,p in ipairs(g.pets) do
        local k="w"..names[j]
        local lively=p.home or g.follow==j and not p.frozen and (s.phase~="gardenShot" or g.shot~="wake")
        local bob=p.moving and math.abs(math.sin(p.stride*1.33)) or 0
        pose(o[k],p.x,.186+bob*(j==1 and .57 or .08),p.z,0,p.yaw,bob*(j==1 and 7 or -6))
        local blink=lively and (t+j)%3.4<.13
        pose(o[k.."Face"],0,1.701,.651)
        o[k.."Face"]:getTransform().scale=Vec3(1,blink and .08 or 1,1)
        pose(o[k.."Chin"],0,.938-(lively and (.089+.08*math.sin(t*11)) or 0),.731)
        local v=crossings[j]
        local f=g.growth[j]
        o["wLily"..j].active=f>0
        pose(o["wLily"..j],v[1],-.42*(1-f),v[2],0,90*(1-f))
        o["wLily"..j]:getTransform().scale=Vec3(math.max(f,.01),math.max(f,.01),math.max(f,.01))
    end
end
local function borderFilm(s,act)
    local o,g,t=s.objects,s.garden,s.clock
    o.bar0.active=true
    o.bar1.active=true
    local duration=4
    if g.shot=="border" then
        duration=13
        if t<5 then
            local q=ease(t/5)
            view(s,-4.3+6*q,3.91+2.12*q,9.9+3*q,-4-11*q,-30+39*q)
            text(s,"THE LONG BORDER","Blanquette Gardens",nil)
        elseif t<9 then
            local q=ease((t-5)/4)
            view(s,-14.56-q,1.83,20.52,-1,32-10*q)
            text(s,nil,"FIN    Mum had one of those.",nil)
        else
            local q=ease((t-9)/4)
            view(s,16.1+q,1.17,18.7-q,5,-26+9*q)
            text(s,nil,"FIN    Hers didn't have a dentist.",nil)
        end
    elseif g.shot=="grow" then
        duration=2
        local v=crossings[g.subject]
        local q=ease(t/1.46)
        g.growth[g.subject]=q
        view(s,v[1]-3+q*2,3.44+q,v[2]+4.51,-32,-33+21*q)
        text(s,nil,"",nil)
    elseif g.shot=="wake" then
        duration=3.67
        local p=g.pets[g.subject]
        local a=math.rad(p.yaw+61)
        local r=5.6-.32*t
        view(s,p.x+math.sin(a)*r,1.88,p.z+math.cos(a)*r,-3,math.deg(a))
        text(s,nil,g.pets[3-g.subject].home and "FIN    You too?  Mind the flowers." or "FIN    All right.  I won't look.",nil)
    else
        duration=g.stage==253 and 5.61 or 2.93
        local p=g.pets[g.subject]
        if t<2.93 then
            view(s,p.x-2+t*.54,1.88,p.z+6.44,-2,-17+t*5)
            text(s,nil,names[g.subject].."   /   Home for tea",nil)
        else
            g.lift=ease((t-2.93)/2.15)
            view(s,0,2.64,-6-t*.48,6)
            text(s,nil,"The Clipping Lawns",nil)
        end
    end
    if act or t>=duration then
        if g.shot=="grow" then g.growth[g.subject]=1 end
        if g.stage==253 then g.lift=1 end
        open(s)
    end
end
local function borderPlay(s,dt,act,cancel)
    local g=s.garden
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        g.map=not g.map
        if g.map then rm.scene.clearFog() else mist() end
    end
    if g.map then
        view(s,0,67,1,-89.8)
        text(s,nil,"Hare west   /   Snail east","TAB / LB   Return","THE LONG BORDER")
        return
    end
    move(s,dt,cancel)
    view(s,s.x*.98,10.6,s.z+7,-52)
    lead(s,dt)
    if s.phase=="gardenShot" then return end
    local task=g.stage==253 and "Go through the north gate" or "Wake the stone pair in the south"
    local hint="TAB / LB   Plan    SHIFT / B   Roll"
    if g.follow then
        local p=g.pets[g.follow]
        task=p.frozen and "Look away so it can move" or (g.follow==1 and "Lead Hare to the NW bronze ring" or "Lead Snail to the NE blue ring")
        hint="TAB / LB   Plan    Face away to lead"
    elseif g.stage==251 then task="Wake Snail in the southeast"
    elseif g.stage==252 then task="Wake Hare in the southwest" end
    for j,v in ipairs(crossings) do
        if g.growth[j]==0 and math.abs(s.x-v[1])<2 and math.abs(s.z-v[2])<4.4 then
            hint="E / A   Plant the spade"
            if act then
                g.subject=j
                cue(s,"wGrow")
                shoot(s,"grow")
                return
            end
        end
    end
    for j,p in ipairs(g.pets) do
        if not p.home and (near(s,p.x,p.z,2.72) or g.follow==j and near(s,(j*2-3)*18,15,2.12)) then
            if not g.follow then
                hint="E / A   Wake "..names[j]
                if act then
                    p.yaw=math.deg(math.atan(s.x-p.x,s.z-p.z))
                    g.follow,g.subject,g.trail=j,j,{}
                    cue(s,"wGrind")
                    shoot(s,"wake")
                    return
                end
            elseif g.follow==j then
                hint="E / A   Send "..names[j].." back"
                if act then
                    g.follow,g.trail=nil,nil
                    p.x,p.z,p.yaw,p.moving=(j*2-3)*18,15,0,false
                    return
                end
            end
        end
    end
    if g.stage==253 and near(s,0,-20.61,2.65) then
        hint="E / A   Enter the lawns"
        if act then
            s.objects.wPark.active=false
            checkpoint(s,254,false)
            G.start(s,254)
            return
        end
    end
    text(s,nil,task,hint,s.saved>0 and "SAVED" or "THE LONG BORDER")
end
-- Seed houses. Each row is nine tiles wide, with the gardener at the north wall.
local houses={
    {"....#....",".A..#..B.",".#.....#.","...a.b...","..#...#..",".........","....@...."},
    {"....#....",".a....#..",".....AB..",".##.#....",".......#.",".b#......","....@...."},
}
local function enterHouse(s,j,resume)
    local o,g=s.objects,s.garden
    g.which=j
    local h={undo={},beds={},buds={},dx=0,dz=-1,wet=j==2}
    g.house=h
    for row,line in ipairs(houses[j]) do
        for column=1,#line do
            local c=line:sub(column,column)
            local v={x=column-5,z=row-4}
            if c=="a" or c=="b" then h.buds[c=="a" and 1 or 2]=v end
            if c=="A" or c=="B" then h.beds[c=="A" and 1 or 2]=v end
            if c=="@" then h.x,h.z=v.x,v.z end
        end
    end
    o.nursery.active=false
    o.glass.active=false
    o.xHouse.active=true
    o.xWet.active=h.wet
    o.xDry.active=not h.wet
    stand(s,h.x*2,h.z*2)
    g.map=false
    music(s,42)
    rm.scene.setFog(Vec3(.32,.178,.267),19,49)
    o.skyLight:setProperty("Light","intensity",2.46)
    view(s,0,23,9.47,-71)
    if resume then open(s) else shoot(s,"hush") end
end
local function leaveHouse(s,won)
    local g,o=s.garden,s.objects
    o.xHouse.active=false
    o.nursery.active=true
    o.glass.active=true
    g.house=nil
    stand(s,(2*g.which-3)*15.08,53.11)
    rm.scene.setFog(Vec3(.794,.684,.513),21,65)
    o.skyLight:setProperty("Light","intensity",3.14)
    music(s,13)
    view(s,s.x*.98,9.66,s.z+6.12,-53)
    if won then
        keep(s,g.stage==45 and 45+g.which or 48)
        cue(s,"heartTune")
        shoot(s,"seed")
    else
        checkpoint(s,g.stage==45 and 254 or g.stage,false)
        open(s)
    end
end
local function cell(g,x,z)
    if math.abs(x)>4 or math.abs(z)>3 or houses[g.which][z+4]:sub(x+5,x+5)=="#" then return -1 end
    for i,b in ipairs(g.house.buds) do
        if b.x==x and b.z==z then return i end
    end
    return 0
end
local function tucked(h,i)
    return h.buds[i].x==h.beds[i].x and h.buds[i].z==h.beds[i].z
end
local function houseSet(s)
    local o,g,t=s.objects,s.garden,s.time
    local h=g.house
    local a=h.motion
    local f=a and ease(a.time/a.span) or 1
    local speaking=s.phase=="gardenShot" and s.clock>2.35
    pose(o.xMaster,0,2.23,-8.47,0,-s.x*2.6)
    pose(o.xBeard,0,1.25+(speaking and .084*math.sin(t*22) or 0),.734)
    pose(o.xLids,0,1.94,.898)
    o.xLids.active=not speaking and (t%3.3<.17 or g.shot=="lullaby" and s.phase=="gardenShot")
    pose(o.xMotes,1.09*math.sin(t*.56),.31*math.cos(t*1.6),math.cos(t*.62))
    for i,b in ipairs(h.buds) do
        local active=a and i==a.i
        local home=tucked(h,i) and not active
        local x,z=b.x*2,b.z*2
        if active then x,z=x+(a.bx*2-x)*(1-f),z+(a.bz*2-z)*(1-f) end
        local hop=active and math.sin(math.pi*f) or 0
        pose(o["xBud"..i],x,.072+hop*(h.wet and .08 or .47),z,0,active and h.wet and 360*f or 0,hop*11)
        local eyes=o["xEyes"..i]
        pose(eyes,0,1.053,.676)
        eyes:getTransform().scale=Vec3(1,(home or (t+i)%4.6<.154) and .089 or 1,1)
        o["xSpark"..i].active=home
        pose(o["xSpark"..i],x,.33+.105*math.sin(3*t),z,0,t*62)
    end
    local x,z=h.x*2,h.z*2
    if a then x,z=x+(a.x*2-x)*(1-f),z+(a.z*2-z)*(1-f) end
    local step=a and math.sin(f*math.pi) or 0
    local yaw=math.deg(math.atan(h.dx,h.dz))
    s.x,s.z,s.yaw=x,z,yaw
    pose(o.hero,x,.071+.14*step,z,a and a.i and -13*step or 0,yaw)
    pose(o.shade,x,.046,z)
    pose(o.leg1,-.121,.957,0,step*35)
    pose(o.leg3,.121,.957,0,-step*35)
    pose(o.arm1,-.297,1.49,0,-step*31)
    pose(o.arm3,.297,1.49,0,step*(a and a.i and -104 or 31))
    o.xAim.active=not a and s.phase~="gardenShot"
    pose(o.xAim,x+h.dx*.974,.229+.049*math.sin(t*6),z+h.dz*.974,0,yaw)
end
local function houseFilm(s,act)
    local g,t,o=s.garden,s.clock,s.objects
    local h=g.house
    o.bar0.active=true
    o.bar1.active=true
    local won=g.shot=="lullaby"
    local duration=won and 4.49 or 8.54
    if t<2.35 then
        local p=h.buds[won and 2 or h.wet and 2 or 1]
        local u=ease(t/2.35)
        if won and h.wet then
            view(s,3.28-.56*u,3.98-.6*u,1.83-u*.53,-36,-1)
        elseif won then
            view(s,p.x*2+.94-u,5.21-u,p.z*2+2.41-u*.63,-61+2*u,21-18*u)
        elseif h.wet then
            view(s,-4.8-u,2.14+u,p.z*2+3.48,-16-u*13,18-u*15)
        else
            view(s,p.x*2+1.41-u,2.72-u,p.z*2+4.37-u,-22+9*u,17-11*u)
        end
        text(s,won and "" or h.wet and "THE SLIPWAY" or "THE ROCKERY",won and "Shhhhh..." or nil,nil)
    else
        local u=ease((t-2.35)/4.6)
        view(s,1.71-2.1*u,3.56+.63*u,-2.87-.82*u,4-6*u,17-21*u)
        if not h.told then h.told=true cue(s,"xBell") end
        local line
        if won then line=h.wet and "BELL    That's the last of the bathwater." or "BELL    You can have the bean. Quietly."
        elseif h.wet then
            line=t<5.52 and "BELL    I've waxed the floor." or "BELL    They'll slide till they hit\nsomething.  Or someone."
        else
            line=t<5.52 and "BELL    I'm on my third bedtime story." or "BELL    Nudge them onto their own beds.\nMind the pots."
        end
        text(s,nil,line,"ENTER / A   Skip")
    end
    if act or t>=duration then
        h.told=false
        if won then leaveHouse(s,true) else open(s) end
    end
end
local function houseAxis()
    local x,z=rm.input.leftStick()
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then x=-1 end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then x=1 end
    if rm.input.isKeyDown("W") or rm.input.isKeyDown("Up") or rm.input.isGamepadDown("DpadUp") then z=-1 end
    if rm.input.isKeyDown("S") or rm.input.isKeyDown("Down") or rm.input.isGamepadDown("DpadDown") then z=1 end
    if math.max(math.abs(x),math.abs(z))<.42 then return 0,0 end
    if math.abs(x)>math.abs(z) then return x>0 and 1 or -1,0 end
    return 0,z>0 and 1 or -1
end
local function houseStep(s,h,dx,dz,act)
    local g=s.garden
    local x,z=h.x+dx,h.z+dz
    local i=cell(g,x,z)
    if i<0 or i>0 and not act then return end
    local a={time=0,span=.25,x=h.x,z=h.z,dx=dx,dz=dz}
    if i>0 then
        local u,v=x+dx,z+dz
        if cell(g,u,v)~=0 then cue(s,"xNo") h.notice=1.23 return end
        while h.wet and cell(g,u+dx,v+dz)==0 do u,v=u+dx,v+dz end
        a.i,a.bx,a.bz=i,x,z
        a.span=.46+.069*(math.abs(u-x)+math.abs(v-z))
        h.buds[i]={x=u,z=v}
        h.undo[#h.undo+1]=a
        if #h.undo>128 then table.remove(h.undo,1) end
        cue(s,"xHup")
    end
    h.x,h.z,h.motion=x,z,a
    h.notice=nil
end
local function housePlay(s,dt,act,cancel)
    local g=s.garden
    local h=g.house
    view(s,0,23,9.47,-71)
    if h.notice then h.notice=h.notice-dt end
    if h.motion then
        local a=h.motion
        a.time=a.time+dt
        if a.time+.00001<a.span then
            h.press=h.press or act
            h.back=h.back or cancel or rm.input.wasKeyPressed("LeftShift")
            return
        end
        h.motion=nil
        if a.i and tucked(h,a.i) then
            cue(s,"xYes")
            if tucked(h,1) and tucked(h,2) then shoot(s,"lullaby") return end
        end
    end
    act=act or h.press
    cancel=cancel or h.back or rm.input.wasKeyPressed("LeftShift")
    h.press,h.back=nil,nil
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        h.clue=not h.clue
        if h.clue then cue(s,"xBell") end
    end
    local dx,dz=houseAxis()
    local walking=dx~=0 or dz~=0
    if walking then h.dx,h.dz=dx,dz end
    local front=cell(g,h.x+h.dx,h.z+h.dz)
    local exit=h.x==0 and h.z==3 and not walking
    if cancel and #h.undo>0 then
        local a=table.remove(h.undo)
        h.buds[a.i]={x=a.bx,z=a.bz}
        h.x,h.z,h.dx,h.dz=a.x,a.z,a.dx,a.dz
        h.notice=nil
        cue(s,"wGrind")
    elseif act and exit and front<=0 then leaveHouse(s,false) return
    elseif walking or act and front>0 then houseStep(s,h,h.dx,h.dz,act) end
    local label=h.wet and "THE SLIPWAY" or "THE ROCKERY"
    local task=h.wet and "Slide each stone to its own bed" or "Match the triangle and the ring"
    if h.notice and h.notice>0 then task="Blocked. Try another side." end
    local hint=front>0 and "E / A   Push" or exit and "E / A   Leave" or "Face stone   E / A   Push"
    if h.clue then
        task=h.wet and "BELL    Ring first. It'll stop the triangle." or "BELL    Up, out, up, out. Both of them."
    end
    text(s,nil,task,hint.."   SHIFT / B   Undo",label..(h.clue and "   TAB / LB   Hide" or "   TAB / LB   Ask Bell"))
end
function G.start(s,stage)
    Royal.bind(pose,view,text,move,music,stand,shoot,open,phase,checkpoint,beam)
    Pool.bind(pose,view,text,move,music,stand,shoot,open,keep,Royal.start,checkpoint)
    local house=stage>=255 and stage<=258 and (stage-255)%2+1 or nil
    if house then stage=stage<=256 and 45 or 48-house end
    local border=stage==45 or stage>=250 and stage<=253
    if stage==254 then stage=45 end
    local o=s.objects
    for _,key in ipairs({"zone2","foe","tool2","gate","pad0","pad1","pad2","body0"}) do o[key].active=false end
    o.body2.active=true
    o.spade.active=true
    o.nursery.active=stage<49
    o.canopy.active=true
    o.glass.active=true
    o.friend.active=false
    o.hero.active=true
    o.shade.active=true
    o.skyLight:setProperty("Light","intensity",3.14)
    rm.scene.setFog(Vec3(.794,.684,.513),21,65)
    local g={stage=stage,turns={},flowering={},angles={3,0,2,0},growth={0,0},lift=0,unlocked=0}
    s.garden=g
    if stage>=259 and stage<=262 then Pool.start(s,stage,false) return end
    if house then g.elapsed=0 enterHouse(s,house,true) return end
    if border then beginBorder(s,stage) return end
    if stage==59 or stage==263 or stage==264 then Royal.start(s,stage==59 and 1 or stage-261) return end
    music(s,stage<53 and 13 or 14)
    if stage<49 then
        g.elapsed=0
        stand(s,0,65)
        view(s,0,9.66,71.12,-53)
        if stage==45 then shoot(s,"arrival") else open(s) end
        return
    end
    if stage==51 or stage>=53 then g.growth[1]=1 end
    if stage>=52 then g.growth[2]=1 end
    if stage>=53 then g.lift=1 end
    if stage>=57 then g.unlocked=1 end
    for j=1,4 do if stage>=53+j then g.angles[j]=faces[j][3] end end
    stand(s,0,stage==50 and 24 or stage<53 and 15 or stage==53 and 13 or stage==57 and -16 or 4)
    view(s,0,6.53,s.z+7.9,-32)
    open(s)
end
local function garden(s)
    local o,g,t=s.objects,s.garden,s.time
    pose(o.sunwheel,-18,1.55,0,66,0,t*31)
    pose(o.portico,0,-5.33*g.unlocked,-21)
    pose(o.fanlight,0,2.05+7*g.unlocked,-20.47,0,0,t*72)
    pose(o.petals,.74*math.sin(t),.98*math.cos(t*.53),.89*math.sin(t*.45))
    pose(o.roses,0,-4.5*g.lift,9)
    o.gaze.active=g.growth[1]<.56
    o.eastGaze.active=g.growth[2]<.56
    pose(o.gaze,-17,0,13)
    pose(o.eastGaze,0,0,13)
    for j=1,2 do
        local sign=j*2-3
        local yaw=math.deg(math.atan(s.x-sign*17,s.z-13))
        pose(o["watcher"..(j-1)],sign*17,0,13,0,yaw)
        local plant=o["shoot"..(j-1)]
        plant.active=g.growth[j]>0
        pose(plant,sign*12,0,13,0,0,3*math.sin(t*2+j))
        plant:getTransform().scale=Vec3(1,math.max(.01,g.growth[j]),1)
    end
    for j=1,4 do
        local x,z=faces[j][1],faces[j][2]
        local a=g.angles[j]
        local yaw=90*a
        local angle=g.turns[j]
        if angle then
            local f=ease((s.time-angle.time)/.36)
            yaw=yaw-90*(1-f)
            if f>=1 then g.turns[j]=nil end
        end
        local crown=o["yCrown"..j]
        crown.active=g.stage>=53+j
        if crown.active then
            local f=g.flowering[j] and ease((s.time-g.flowering[j]-.13)/.62) or 1
            pose(crown,x,2.85,z,0,t*27)
            crown:getTransform().scale=Vec3(1,math.max(.02,f),1)
        end
        local u=math.rad(yaw)
        local follow=math.sin(math.atan(s.x-x,s.z-z)-u)
        pose(o["jaw"..(j-1)],x,0,z,0,yaw)
        pose(o["iris"..(j-1)],follow*.152,.045*math.sin(t*2),-.044)
        local light=o["ray"..(j-1)]
        light.active=g.stage>=52+j
        local spore=o["yBeam"..j]
        spore.active=light.active
        if light.active then
            local dx,dz=x+math.sin(u)*5,z+math.cos(u)*5
            if not g.turns[j] and a==faces[j][3] then dx,dz=faces[j+1][1],faces[j+1][2] end
            beam(light,x,z,dx,dz,1.55+.024*math.sin(6*t))
            local f=(t*.61+j*.116)%1
            pose(spore,x+(dx-x)*f,1.55,z+(dz-z)*f,0,t*92,t*91)
        end
    end
end
local walls={
    {-11.8,60,12,1},{11.8,60,12,1},{-6,55,1,11},{6,55,1,11},
    {0,54,6,1},{-12,53,1,6},{12,53,1,6},{-15,44,6,1},{15,44,6,1},
    {-1.65,46,9.7,1},{-6,41,1,11},{6,41,1,11},{-12,38,1,4},{12,38,1,4},
    {0,32,24,1}
}
local function lawnBounds(s,x,z)
    if math.abs(x)>16.84 or z>66.84 or z<24.74 then return false end
    if z<27.16 and (s.garden.stage~=48 or math.abs(x)>1.5) then return false end
    for _,w in ipairs(walls) do
        if math.abs(x-w[1])<w[3]*.5+.46 and math.abs(z-w[2])<w[4]*.5+.46 then return false end
    end
    if (x-2.44)^2+(z-63.97)^2<.55 then return false end
    if (x+2.44)^2+(z-62.56)^2<1.82 or x*x+(z-38)^2<2.11 then return false end
    return (math.abs(x)-15)^2+(z-55)^2>1.16
end
local function mow(s,dt)
    local g,o=s.garden,s.objects
    local t=g.elapsed
    pose(o.riddle,-2.44,0,62.56,0,math.deg(math.atan(s.x+2.44,s.z-62.56)))
    pose(o.gardenGuest,2.44,.019,63.97,0,-52+9*math.sin(s.time*2))
    pose(o.sundial,0,0,62)
    pose(o.initials,0,0,38)
    o.boughs.active=math.abs(s.x)>6.4 or s.z>39.2
    pose(o.bars,0,g.stage==48 and -4 or 0,26)
    o.westSeed.active=g.stage==45 or g.stage==47
    o.eastSeed.active=g.stage==45 or g.stage==46
    pose(o.westSeed,-15,2.4+.21*math.sin(t*3),55,0,t*67)
    pose(o.eastSeed,15,2.4+.21*math.cos(t*3),55,0,t*67)
    for i=1,2 do
        local disk=o["xClock"..i]
        disk.active=g.stage~=45+i and g.stage~=48
        pose(disk,30*i-45,2.48,55,0,0,t*29)
    end
    if g.map then return end
    local live=s.phase=="patio"
    if live then g.elapsed=t+dt end
    for j=0,2 do
        local m=o["mower"..j]
        local u=t*(j==0 and .57 or 1.11)+j*1.5
        local x,z=14.8*math.sin(u),48
        if j>0 then x,z=(j*2-3)*9,43+11*math.sin(u) end
        local yaw=(j==0 and 90 or 0)+(math.cos(u)<0 and 180 or 0)
        pose(m,x,.032*math.sin(t*43),z,0,yaw)
        if live and near(s,x,z,1.18) and s.inv<=0 then
            s.hearts=s.hearts-1
            s.stun,s.inv=.27,1.8
            s:sound("thunder")
            if s.hearts<=0 then
                s.hearts=s.bonus and 6 or 5
                stand(s,0,64)
                shoot(s,"clipped")
                return
            end
        end
    end
end
local function lawn(s,dt,act,cancel)
    local g,o=s.garden,s.objects
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        g.map=not g.map
        if g.map then rm.scene.clearFog() else rm.scene.setFog(Vec3(.794,.684,.513),21,65) end
    end
    if g.map then
        view(s,0,48,46.21,-89.7)
        text(s,nil,"The seeds rest on the two plinths","TAB / LB   Return","THE CLIPPING LAWNS")
        return
    end
    move(s,dt,cancel)
    view(s,s.x*.98,9.66,s.z+6.12,-53)
    local task="Find two beans beyond the hedges"
    local hint="TAB / LB   Plan   SHIFT / B   Roll"
    if near(s,2.44,63.97,2.12) then
        hint="E / A   Marcel"
        if act then shoot(s,"marcel") return end
    end
    if g.stage==46 then task="Find the east bean" end
    if g.stage==47 then task="Find the west bean" end
    if g.stage==48 then task="Take the outer path to the north gate" end
    if near(s,-2.44,62.56,3.62) then
        hint="E / A   Mr Dibble"
        if act then shoot(s,"dibble") return end
    elseif near(s,0,38,3.1) then
        hint="E / A   Read the bark"
        if act then shoot(s,"oak") return end
    end
    for j=1,2 do
        if near(s,j*30-45,55,2.81) and g.stage~=45+j and g.stage~=48 then
            hint=j==1 and "E / A   Enter the Rockery" or "E / A   Enter the Slipway"
            if act then
                g.which=j
                checkpoint(s,254+j+(g.stage==45 and 0 or 2),false)
                cue(s,"wGrow")
                shoot(s,"shrink")
                return
            end
        end
    end
    if g.stage==48 and s.z<25.92 then
        o.nursery.active=false
        o.glass.active=true
        stand(s,0,24)
        keep(s,50)
        shoot(s,"patio")
        return
    end
    text(s,nil,task,hint,"HP "..s.hearts..(s.bonus and "/6" or "/5").."   CLIPPING LAWNS",s.saved>0 and "CHECKPOINT" or nil)
end
function G.bounds(s,x,z)
    local g=s.garden
    if g.pool then return Pool.bounds(s,x,z) end
    if g.border then return inBorder(g,x,z) end
    if g.stage<49 then return lawnBounds(s,x,z) end
    if g.stage==59 then return math.abs(x)<5.78 and z<2 and z> -8 end
    if math.abs(x)>18.33 or z>24.65 or z< -20.12 then return false end
    if g.stage<53 and z<13.63 then return false end
    if (math.abs(x)-12)^2+(z-13)^2<1.21 then return false end
    if math.abs(z-9)<1.37 and math.abs(x)>1.48 then return false end
    if math.abs(math.abs(x)-17)^2+(z-13)^2<3.9 then return false end
    for j=1,4 do
        local p=faces[j]
        if (x-p[1])^2+(z-p[2])^2<2.19 then return false end
    end
    return true
end
local function explore(s,dt,act,cancel)
    local o,g=s.objects,s.garden
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        g.map=not g.map
        if g.map then rm.scene.clearFog() else rm.scene.setFog(Vec3(.794,.684,.513),21,65) end
    end
    o.canopy.active=not g.map
    if g.map then
        view(s,0,47,2.1,-89.8)
        text(s,nil,"Trace the sun from the west","TAB / LB   Return","THE PALM HOUSE")
        return
    end
    move(s,dt,cancel)
    local inside=ease((9.2-s.z)/4.2)*ease((s.z+1.2)/3)
    local dz=7.9-5.56*inside
    view(s,s.x*.96,6.53,s.z+dz,-math.deg(math.atan(4.94,dz)))
    local task=g.stage<53 and "Grow screens in both golden beds" or "Follow the sun from the west"
    if g.stage>=54 and g.stage<=56 then task="Follow the light   "..(g.stage-53).." / 4" end
    local hint="TAB / LB   Garden plan"
    if g.stage>=57 then task="Enter the north door" end
    for j=1,2 do
        if near(s,j*24-36,13,2.7) and g.growth[j]==0 then
            hint="E / A   Plant runner beans"
            if act then
                g.which=j
                keep(s,g.stage==50 and 50+j or 53)
                if g.stage==53 then music(s,14) end
                cue(s,"sprout")
                shoot(s,"beans")
                return
            end
        end
    end
    if g.stage>=53 then
        for j=1,4 do
            local p=faces[j]
            if near(s,p[1],p[2],3.3) then
                local solved=j<=g.stage-53
                task=solved and "The sun has taken root" or "Turn the smile to the next stone"
                hint=solved and hint or "E / A   Turn   "..direction[g.angles[j]+1]
                if act and not solved then
                    g.turns[j]={time=s.time}
                    g.angles[j]=(g.angles[j]+1)%4
                    cue(s,"ratchet")
                    while g.stage<57 and g.angles[g.stage-52]==faces[g.stage-52][3] do
                        g.flowering[g.stage-52]=s.time
                        keep(s,g.stage+1)
                        cue(s,"eastChime")
                    end
                    if g.stage==57 then cue(s,"ovation") shoot(s,"gate") return end
                end
            end
        end
    end
    if s.z< -17.7 and math.abs(s.x)<2.32 and g.stage==57 then
        hint="E / A   The Sunken Clock"
        if act then Pool.start(s,259,true) return end
    end
    text(s,nil,task,hint,"BLANQUETTE GARDENS",s.saved>0 and "CHECKPOINT" or nil)
end
local function cinema(s,act)
    local g,o,t=s.garden,s.objects,s.clock
    local hint="ENTER / A   Skip"
    if g.shot=="shrink" then
        local u=ease(t/1.83)
        local x=g.which*30-45
        local v=1-u
        local bean=g.which==1 and o.westSeed or o.eastSeed
        pose(bean,x,2.46,55,0,t*83)
        pose(o["xClock"..g.which],x,2.46,55,0,0,t*96+186*u)
        view(s,x+v,2.46+1.17*v,55.34+5.13*v,-12*v,10*v,26*u)
        text(s,nil,nil,hint)
        if act or t>=1.83 then enterHouse(s,g.which,act) end
    elseif g.shot=="arrival" then
        o.spade.active=false
        local a=ease(t/4.42)
        view(s,-12.8*(1-a),16.6-8.5*a,50+21*a,-38+3*a,-15*(1-a))
        local line=nil
        if t>=4.42 and t<7.12 then
            local b=ease((t-4.42)/2.7)
            view(s,.81+.57*b,1.91,66.97-.81*b,-8,-26)
            line="MARCEL   How long have you been here?"
            if not g.greeted then cue(s,"voice0") g.greeted=true end
        elseif t>=7.12 and t<9.86 then
            pose(o.hero,0,.05,65,0,87)
            view(s,3.3,1.74,65.63,-5,77)
            line="FIN A   About ten minutes. Why?"
            if not g.replied then cue(s,"voice2") g.replied=true end
        elseif t>=9.86 then
            view(s,-.72,2.01,66.37,-6,25)
            pose(o.hero,0,.05,65,0,232)
            line="FIN A   Hang on. He's wearing my hat."
        end
        text(s,t<4.42 and "BLANQUETTE GARDENS" or nil,line,hint)
        if act or t>=12.44 then
            o.spade.active=true
            stand(s,0,65)
            open(s)
        end
    elseif g.shot=="marcel" then
        view(s,1.07,2.11,67.38,-11,-22)
        text(s,nil,"MARCEL   That oak was a sapling\nwhen I came through here.","ENTER / A   Next")
        if act then open(s) end
    elseif g.shot=="dibble" then
        view(s,-.74,2.32,65.98,-9,26)
        text(s,nil,"MR DIBBLE   Two beans. One on each side.\nAnd mind the staff. They've had a trim.","ENTER / A   Next")
        if act then open(s) end
    elseif g.shot=="seed" then
        local sign=g.which*2-3
        local bean=g.which==1 and o.westSeed or o.eastSeed
        o.spade.active=false
        bean.active=true
        local a=ease(t/1.16)
        pose(bean,15*sign+(s.x-15*sign)*a,2.32+.92*a+.15*math.sin(t*4),55+(s.z-55)*a,0,t*151)
        pose(o.hero,s.x,.046,s.z,0,0)
        pose(o.arm1,-.297,1.49,0,-136*a)
        pose(o.arm3,.297,1.49,0,-135*a)
        view(s,15*sign-1.37*sign,3.44,60.57,-14,-14*sign)
        text(s,g.which==1 and "SCARLET EMPEROR" or "PAINTED LADY",g.stage==48 and "The gate to the patio opens." or "One more to find.",hint)
        if act or t>=2.27 then o.spade.active=true open(s) end
    elseif g.shot=="oak" then
        view(s,.54,1.7,41.31,-2.5,9)
        text(s,nil,"FIN A   My initials.\nThat's my handwriting.","ENTER / A   Next")
        if act then open(s) end
    elseif g.shot=="clipped" then
        text(s,"CLOSE SHAVE","Your beans are safe.","ENTER / A   Retry")
        if act then open(s) end
    elseif g.shot=="patio" then
        local a=ease(t/4.9)
        view(s,9-9*a,5.3+7*math.sin(a*math.pi),13+18*a,3-29*math.sin(a*math.pi)-21*a,31*(1-a))
        text(s,"BLANQUETTE GARDENS",t>2.3 and "FIN A   Don't smile back." or nil,hint)
        if act or t>=4.9 then
            o.body0.active=false
            o.body2.active=true
            o.spade.active=true
            open(s)
        end
    elseif g.shot=="beans" then
        local a=ease((t-.41)/1.25)
        g.growth[g.which]=a
        local x=g.which*24-36
        pose(o.arm3,.297,1.49,0,-114*math.sin(math.min(t/.58,1)*math.pi))
        view(s,x+3.31-1.3*a,3.33+1.78*a,19.16,-17-9*a,29-9*a)
        local line=g.stage==53 and "FIN A   Right.  Stand well back." or "FIN A   That was quick."
        if g.stage==53 and t>1.8 then
            g.lift=ease((t-1.81)/1.49)
            view(s,0,2.38,17,-5)
            line="The statues blink."
        end
        text(s,nil,line,hint)
        if act or t>=(g.stage==53 and 3.7 or 1.86) then
            g.growth[g.which]=1
            if g.stage==53 then g.lift=1 end
            cue(s,"westChime")
            open(s)
        end
    elseif g.shot=="gate" then
        g.unlocked=ease(t/2.46)
        view(s,-3+3*g.unlocked,1.4+3*g.unlocked,-12,19-7*g.unlocked,-18*(1-g.unlocked))
        text(s,nil,"From beyond the door, polite applause.",hint)
        if act or t>=3.11 then g.unlocked=1 open(s) end
    end
end
function G.update(s,dt,act,cancel)
    local g=s.garden
    if g.royal then Royal.update(s,dt,act,cancel) return end
    if g.pool then Pool.update(s,dt,act,cancel) return end
    if g.house then
        houseSet(s)
        if s.phase=="gardenShot" then houseFilm(s,act) return end
    elseif g.border then
        animateBorder(s)
        if s.phase=="gardenShot" then borderFilm(s,act) return end
    elseif g.stage<49 then garden(s) mow(s,math.min(.075,dt))
    elseif g.stage~=59 then garden(s) end
    if s.phase=="gardenShot" then cinema(s,act) return end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    s.saved=math.max(0,s.saved-dt)
    dt=math.min(.075,dt)
    if g.house then housePlay(s,dt,act,cancel)
    elseif g.border then borderPlay(s,dt,act,cancel)

    elseif g.stage<49 then lawn(s,dt,act,cancel)
    else explore(s,dt,act,cancel) end
end
return G
