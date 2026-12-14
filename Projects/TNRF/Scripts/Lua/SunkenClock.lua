-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/SunkenClock.lua
--  Description: The radial bridge, pitcher plant and saffron run in Blanquette Gardens.
-- =====================================================================================================================

local Pool={}
local pose,view,text,move,music,stand,shoot,open,keep,court,checkpoint
function Pool.bind(p,v,t,m,b,a,f,r,k,c,w)
    pose,view,text,move,music,stand,shoot,open,keep,court,checkpoint=p,v,t,m,b,a,f,r,k,c,w
end
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function cue(s,k) rm.audio.play(s.objects[k]) end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function mist() rm.scene.setFog(Vec3(.169,.347,.386),17,56) end
local pads={0,-4,4}
local points={"South landing","West   /   Pitcher","North   /   Orangery","East   /   Saffron"}
local function ready(h) return h.west and h.east end
function Pool.start(s,stage,intro)
    local o,g=s.objects,s.garden
    local h={west=stage==260 or stage==262,east=stage>=261,hand=0,angle=0,beat=0,round=1,shotTime=0}
    g.pool=h
    g.map=false
    o.glass.active=false
    o.nursery.active=false
    o.yPool.active=true
    o.skyLight:setProperty("Light","intensity",2.64)
    mist()
    music(s,43)
    if intro then
        stand(s,0,18)
        keep(s,259)
        shoot(s,"clock")
    else
        stand(s,0,0)
        h.hand=ready(h) and 2 or h.west and 3 or 1
        h.angle=-h.hand*90
        open(s)
    end
    view(s,0,12,s.z+8,-52)
end
function Pool.bounds(s,x,z)
    local h=s.garden.pool
    local ax,az=math.abs(x),math.abs(z)
    if x*x+z*z<4.72^2 then return true end
    if ax<1.19 and ((h.hand==0 and z>0) or (h.hand==2 and z<0)) and az<15 then return true end
    if az<1.19 and ((h.hand==1 and x<0) or (h.hand==3 and x>0)) and ax<15 then return true end
    if ax<3.63 and az>=14.32 and az<21.18 then return true end
    if az>6.58 or ax<14.31 or ax>27.58 then return false end
    if x<0 then return (x+25.7)^2+z*z>4.66 end
    if math.abs(x-19)<1.09 and z<3.21 then return false end
    if math.abs(x-23)<1.09 and z> -3.21 then return false end
    return true
end
local briars={{19,4.84},{23,-4.84}}
local function thorn(h,j)
    local phase=(h.beat+(j==1 and 0 or 1.9))%4
    return ease(phase/.32)*(1-ease((phase-1.48)/.41)),phase
end
local function display(s)
    local h,o,t=s.garden.pool,s.objects,s.time
    local r=math.rad(h.angle)
    pose(o.yHand,0,0,0,0,h.angle)
    pose(o.yWheel,0,0,0,0,-h.angle*2)
    pose(o.yPetal,3.33*math.sin(r),-.55,3.33*math.cos(r),0,42*t)
    pose(o.yDust,.63*math.cos(t*.81),.69*math.sin(t),.87*math.sin(t*.67))
    pose(o.yRipple,.34*math.sin(t),0,.51*math.cos(t*.74))
    local gate=ready(h) and 1 or 0
    if s.phase=="gardenShot" and s.garden.shot=="flower" and ready(h) then gate=ease((s.clock-2.7)/1.96) end
    pose(o.yCage,0,-7*gate,-21.57)
    pose(o.yBloom,0,-1.38+1.4*gate,-18,0,t*12)
    pose(o.ySun,h.west and -1.1 or -19,h.west and 3.18 or 2.42+.14*math.sin(t*4),h.west and -20.94 or pads[h.round],h.west and 0 or 54,0,32*t)
    pose(o.yMoon,h.east and 1.1 or 16,h.east and 3.18 or 1.44+.21*math.cos(t*4),h.east and -20.94 or 4.5,h.east and 0 or -58,0,-33*t)
    for j=1,2 do
        local a=thorn(h,j)
        pose(o["yThorn"..j],briars[j][1],-2.08*(h.east and 1 or 1-a),briars[j][2])
    end
    local bx,bz=26,-5
    if h.east then bx,bz=16,4.5 elseif h.carry then bx,bz=s.x,s.z end
    local by=(h.carry and 2.22 or .14)+.12*math.sin(t*3)
    if h.carry and s.phase=="gardenShot" and s.garden.shot=="cut" then
        by=by-2.08*(1-ease(s.clock/.72))
    end
    pose(o.yBud,bx,by,bz,0,t*47)
    pose(o.yGlow,bx,by+.61,bz,0,-t*90)
    local bite=h.west and 0 or h.attack=="wind" and ease(h.shotTime) or h.attack=="back" and .73 or .12
    local y=h.west and 1.12 or 2.85+.229*math.sin(t*2)
    if h.west and s.garden.shot=="flower" and h.last=="west" and s.phase=="gardenShot" then
        y=y+1.72*(1-ease(s.clock/.82))
    end
    local yaw=math.deg(math.atan(s.x+25.7,s.z))
    local bob=h.attack=="back" and 11*math.sin(t*23) or 0
    pose(o.yStem,-25.7,h.west and y-2.85 or 0,0)
    pose(o.yHead,-25.7,y+.21+bite*.53,0,-19*bite,yaw,bob)
    pose(o.yLower,-25.7,y-.21-bite*.53,0,19*bite,yaw)
    pose(o.yEyes,-25.7,y+1.49+bite*.57,0,0,yaw,bob)
    o.yEyes:getTransform().scale=Vec3(1,(h.west or t%4<.142) and .09 or 1,1)
    local z=pads[h.round]
    o.yFlash.active=h.attack=="back" or h.attack=="flight"
    pose(o.yFlash,-19,.32,z,87,135*t,0)
    o.ySeed.active=o.yFlash.active
    if o.ySeed.active then
        local u=h.attack=="flight" and math.min(1,h.shotTime/.92) or 1-ease(h.shotTime/.69)
        pose(o.ySeed,-24.56+5.56*u,2.82-1.41*u+.83*math.sin(u*math.pi),z*u,t*130,t*90)
    end
end
local function done(s,side)
    local h=s.garden.pool
    h[side]=true
    h.carry=false
    h.attack=nil
    h.last=side
    keep(s,ready(h) and 262 or h.west and 260 or 261)
    cue(s,"yPair")
    shoot(s,"flower")
end
local function damage(s)
    if s.inv>0 then return end
    s.hearts=s.hearts-1
    s.inv,s.stun=1.37,.18
    s:sound("thunder")
    if s.hearts<=0 then shoot(s,"wilt") end
end
local function volley(s,h,dt,act)
    if not h.attack then
        h.attack,h.shotTime="wind",0
        if not h.met then
            h.met=true
            shoot(s,"pitcher")
            return
        end
    end
    h.shotTime=h.shotTime+dt
    local z=pads[h.round]
    local here=near(s,-19,z,1.56)
    local task=here and "Wait for the seed" or "Find the rose under the sun"
    if h.attack=="wind" then
        if h.shotTime>=1.54 then
            h.attack,h.shotTime="flight",0
            cue(s,"ySpit")
        end
    elseif h.attack=="flight" then
        if here then task="E / A   Bat it back!" end
        if here and act and s.roll<=0 then h.brace=true end
        if h.brace then
            pose(s.objects.hero,s.x,.071,s.z,0,-90)
            pose(s.objects.arm3,.297,1.49,0,-108)
            task="Steady..."
        end
        if h.brace and h.shotTime>=.85 then
            h.brace=false
            h.attack,h.shotTime="back",0
            cue(s,"yCatch")
        elseif h.shotTime>1.12 then
            h.attack,h.shotTime="wind",0
            damage(s)
        end
    else
        task="A mouthful of its own medicine"
        pose(s.objects.hero,s.x,.071,s.z,0,-90)
        pose(s.objects.arm3,.297,1.49,0,-126+51*h.shotTime)
        if h.shotTime>=.73 then
            if h.round==3 then
                pose(s.objects.arm3,.297,1.49,0)
                done(s,"west") return end
            h.round=h.round+1
            h.attack,h.shotTime="wind",0
        end
    end
    return task,"Return seed   "..h.round.." / 3"
end
local function nextHand(h)
    if ready(h) then return 2 end
    if h.west then return 3 end
    if h.east then return 1 end
    if h.hand==1 then return 3 end
    return 1
end
local function turn(s,h)
    local next=nextHand(h)
    h.startAngle=h.angle
    h.arc=-90*((next-h.hand)%4)
    if h.arc< -180 then h.arc=h.arc+360 end
    h.hand=next
    stand(s,0,0)
    cue(s,"yWind")
    shoot(s,"turn")
end
local function film(s,act)
    local o,g,t=s.objects,s.garden,s.clock
    local h=g.pool
    local duration=4.65
    local hint="ENTER / A   Skip"
    o.bar0.active=true
    o.bar1.active=true
    if g.shot=="clock" then
        duration=11.68
        if t<4.67 then
            local u=ease(t/4.67)
            view(s,-7+10*u,3.21+13*u,13.6+6*u,-9-29*u,-26+35*u)
            text(s,"THE SUNKEN CLOCK",nil,hint)
        elseif t<8.12 then
            view(s,3.56-.31*(t-4.67),2.09,20.31,-7,57)
            text(s,nil,"FIN A   That's the clock from the hall.",hint)
        else
            view(s,1.41,3.72,6.13,-28,12,6*math.sin(t*2))
            text(s,nil,"FIN A   It was a bit smaller.",hint)
        end
    elseif g.shot=="turn" then
        duration=2.35
        local f=ease(t/duration)
        h.angle=h.startAngle+h.arc*f
        view(s,0,24.3+5*math.sin(math.pi*f),7.84,-72)
        text(s,nil,points[h.hand+1],hint)
    elseif g.shot=="pitcher" then
        local u=ease(t/3.24)
        view(s,-17.83-2.16*u,2.79,3.68-u,5,65)
        text(s,nil,t<2.1 and "FIN A   You want a game?" or "Stand under the sun. Return the seed\nwhen the ring flashes.",hint)
    elseif g.shot=="cut" then
        duration=3.1
        local u=ease(t/duration)
        pose(o.arm1,-.297,1.49,0,-147*ease(t/.61),0,9)
        view(s,22.6+u,4.21+u,1.02,-24,-29+4*u)
        text(s,nil,"Take the saffron to the blue star.\nRoll through the briars.",hint)
    elseif g.shot=="flower" then
        duration=ready(h) and 5.51 or 2.81
        if h.last=="east" then pose(o.arm1,-.297,1.49,0,-147*(1-ease(t/.51))) end
        if t<2.72 then
            if h.last=="west" then
                view(s,-18.34-t*.77,3.04,2.41,-11,70)
                text(s,nil,"FIN A   Good game.",hint)
            else
                view(s,13.38+t*.38,2.13,8.49,-14,-28)
                text(s,nil,"The saffron takes root.",hint)
            end
        else
            view(s,-1.57+t*.29,2.35,-5.86-t*.51,5,0)
            text(s,nil,"The Orangery",hint)
        end
    else
        view(s,s.x,5.6,s.z+5.4,-37)
        text(s,"WILTED","The clock winds back.","E / A   Retry")
        if act then
            s.hearts=s.bonus and 6 or 5
            Pool.start(s,g.stage,false)
        end
        return
    end
    if act or t>=duration then
        h.angle=-90*h.hand
        open(s)
    end
end
local function play(s,dt,act,cancel)
    local g=s.garden
    local h=g.pool
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        g.map=not g.map
        if g.map then rm.scene.clearFog() else mist() end
    end
    if g.map then
        view(s,0,62,1,-89.7)
        text(s,nil,"West   /   Sun     East   /   Saffron","TAB / LB   Return","THE SUNKEN CLOCK")
        return
    end
    if not h.brace then move(s,dt,cancel) end
    h.beat=h.beat+dt
    local west=ease((-s.x-11)/6)
    local east=ease((s.x-11)/6)
    local rally=west*(h.west and 0 or 1)
    local impact=h.attack=="back" and math.sin(math.pi*math.min(h.shotTime/.73,1)) or 0
    view(s,s.x+(s.x+22)*(-west*.76),12.8+east*5.81+.89*rally-1.88*impact,s.z*(1-.77*west-.93*east)+8.65+1.48*rally,-53-east*12+3*impact)
    local task="Turn the clock at its centre"
    local hint="TAB / LB   Plan    SHIFT / B   Roll"
    if near(s,0,0,2.13) then
        if nextHand(h)==h.hand then task=ready(h) and "Go north to the Orangery" or h.east and "Cross west to the pitcher" or "Cross east to the saffron"
        else
            hint="E / A   "..points[nextHand(h)+1]
            if act then turn(s,h) return end
        end
    elseif h.hand==1 then task=h.west and "Return to the clock" or "Cross west to the pitcher"
    elseif h.hand==3 then task=h.east and "Return to the clock" or "Find the saffron in the east"
    elseif h.hand==2 then task="Enter the Orangery" end
    if s.x< -14.43 and not h.west then
        task,hint=volley(s,h,dt,act)
        if s.phase=="gardenShot" then return end
    else
        h.attack=nil
    end
    if s.x>14 and not h.east then
        if h.carry and s.roll<=0 then pose(s.objects.arm1,-.297,1.49,0,-147,0,9) end
        task=h.carry and "Plant at the blue star" or "Find the saffron in the northeast"
        for j=1,2 do
            local a,phase=thorn(h,j)
            local dx=math.abs(s.x-briars[j][1])
            local dz=math.abs(s.z-briars[j][2])
            if dx<.94 and dz<2.05 and a>.44 and s.roll<=0 then damage(s) end
            if dx<2.41 and dz<2.5 then
                hint=a>.44 and "SHIFT / B   Roll through" or phase>3.33 and "Briars rising!" or "Cross now!"
            end
        end
        if s.phase=="gardenShot" then return end
        if not h.carry and near(s,26,-5,1.97) then
            hint="E / A   Lift the flower"
            if act then
                h.carry=true
                cue(s,"wGrow")
                shoot(s,"cut")
                return
            end
        elseif h.carry and near(s,16,4.5,1.93) then
            hint="E / A   Plant the saffron"
            if act then done(s,"east") return end
        end
    end
    if ready(h) and near(s,0,-18.59,2.4) then
        hint="E / A   The Orangery"
        if act then
            s.objects.yPool.active=false
            g.pool=nil
            checkpoint(s,2,true)
            court(s)
            return
        end
    end
    text(s,nil,task,hint,"HP "..s.hearts.."   THE SUNKEN CLOCK",s.saved>0 and "CHECKPOINT" or nil)
end
function Pool.update(s,dt,act,cancel)
    local g=s.garden
    if s.phase=="gardenShot" then
        film(s,act)
    elseif rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
    else
        s.saved=math.max(0,s.saved-dt)
        play(s,math.min(dt,.075),act,cancel)
    end
    if g.pool then display(s) end
end
return Pool
