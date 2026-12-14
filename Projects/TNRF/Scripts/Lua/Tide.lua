-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Tide.lua
--  Description: The Tide Gardens, three current puzzles on the way to the monastery.
-- =====================================================================================================================

local T={}
local pose,view,text,keep,music,stand,shoot,play,shore
local cos,sin,abs,pi=math.cos,math.sin,math.abs,math.pi
local pools={
    "..#......"..
    "....2.#.."..
    ".....3..."..
    "...#.#..."..
    "###.1...."..
    "###......"..
    "####.....",
    "..#.....#"..
    "#.#+.#+.."..
    "#...1##.#"..
    "#......2#"..
    "#.....#.."..
    "..3....#."..
    ".........",
    "...#.+..1"..
    "3#.#....."..
    ".+..+.###"..
    "..##....."..
    "......#.#"..
    "...#..2.."..
    "#..#.#..."
}
local delta={-1,-9,1,9}
local yaw={90,0,-90,180}
local names={"LEFT","UP","RIGHT","DOWN"}
local titles={"THE TIDE GARDENS","LOTUS REACH","THE LAST WEIR"}
local function ease(f)
    f=math.min(1,math.max(0,f))
    return f*f*(3-2*f)
end
local function point(i) return (i%9-4)*4.4,(math.floor(i/9)-3)*4.4 end
local function sound(s,k) rm.audio.play(s.objects[k]) end
local function size(obj,k) obj:getTransform().scale=Vec3(k,k,k) end
local function direction()
    local dx,dz=rm.input.leftStick()
    if rm.input.isKeyDown("W") or rm.input.isKeyDown("Up") or rm.input.isGamepadDown("DpadUp") then return 2 end
    if rm.input.isKeyDown("S") or rm.input.isKeyDown("Down") or rm.input.isGamepadDown("DpadDown") then return 4 end
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then return 1 end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then return 3 end
    if abs(dx)>.52 and abs(dx)>abs(dz) then return dx>0 and 3 or 1 end
    if abs(dz)>.52 then return dz>0 and 4 or 2 end
end
local function pearl(b,p)
    local n=tonumber(b:sub(p+1,p+1))
    if n then return 1<<(n-1) end
    return 0
end

-- Movement and the koi's hint both stop at the same rocks, lotuses and gate.
local function glide(b,p,m,d)
    local length=0
    while true do
        local q=p+delta[d]
        if q<0 or q>62 or abs(q%9-p%9)>1 or b:sub(q+1,q+1)=="#" then break end
        p=q
        m=m|pearl(b,p)
        length=length+1
        if p==4 or b:sub(p+1,p+1)=="+" then break end
    end
    return p,m,length
end
local function guide(h)
    local list={{h.p,h.mask}}
    local seen={[h.p+64*h.mask]=true}
    local i=1
    while i<=#list do
        local a=list[i]
        for d=1,4 do
            local p,m=glide(h.board,a[1],a[2],d)
            local key=p+64*m
            local first=a[3] or d
            if p==4 and m==7 then return first end
            if not seen[key] then
                seen[key]=true
                list[#list+1]={p,m,first}
            end
        end
        i=i+1
    end
end
function T.bind(p,v,t,k,m,a,f,b,r)
    pose,view,text,keep,music,stand,shoot,play,shore=p,v,t,k,m,a,f,b,r
end
local function paddle(s,x,z,a,t,speed)
    local o=s.objects
    local w=math.rad(a)
    local lift=.066*sin(t*2.57)
    local pull=sin(t*9)*speed
    pose(o.tgmoonBoat,x,lift,z,2.1*pull,a,3*sin(t*2))
    pose(o.hero,x,lift,z,0,a+180,6*pull)
    pose(o.arm1,-.297,1.49,0,-33-27*pull)
    pose(o.arm3,.297,1.49,0,-69+19*pull)
    pose(o.tgpunter,x-.74*cos(w),.84+lift,z+.74*sin(w),36*pull,a,-21)
    o.tgArrow.active=s.phase~="quietShot"
    pose(o.tgArrow,x,0,z,0,t*34)
    o.tgWake.active=speed>.09
    pose(o.tgWake,x,0,z,0,a)
end
local function fish(o,x,y,z,a,t)
    local w=math.rad(a)
    pose(o.tgKoi,x,y,z,0,a,9*sin(t*4))
    pose(o.tgFin,x+2.54*sin(w),y,z+2.54*cos(w),0,a+32*sin(t*7))
    pose(o.tgRipple,x,0,z)
    size(o.tgRipple,1.8+.59*sin(t*4))
end
local function garden(s,dt)
    local h,o=s.quiet,s.objects
    local t=h.time
    pose(o.tghorizon,0,0,-14)
    pose(o.tgWind,.41*sin(t*1.4),.013*sin(t*1.74),.29*cos(t*2))
    pose(o.tgGlow,1.3*sin(t*.41),.44*sin(t*1.24),cos(t*.61))
    h.lift=math.min(1,h.lift+(h.mask==7 and dt*.91 or -h.lift))
    pose(o.tgWall,0,4.91*ease(h.lift),-17)
    o.tgStar.active=h.mask==7
    pose(o.tgStar,0,0,-13.2)
    local count=0
    for i=0,2 do
        local got=(h.mask & (1<<i))~=0
        if got then count=count+1 end
        local x,z=point(h.pearls[i])
        local y=.11*sin(3*t+i)
        o["tgPearl"..i].active=not got
        o["tgBloom"..i].active=got
        pose(o["tgPearl"..i],x,y,z,0,31*t)
        local fly=got and ease((t-(h.collect[i] or -2))/.84) or 0
        local rise=h.shot=="stream" and ease(s.clock/.91)*4 or 0
        local u=x+((i-1)*1.58-x)*fly
        local v=z+(-16.47-z)*fly
        local height=.74+2.94*fly+sin(fly*pi)*3.5+y+rise
        pose(o["tgBloom"..i],u,height,v,0,32*sin(t))
        pose(o["tgLight"..i],u,got and height or 1.17,v)
    end
    h.count=count
    local show=h.hint and h.message and h.time<h.untilTime
    if show then
        local a=yaw[h.hint]
        local r=3.5+.61*sin(t*3)
        fish(o,s.x-r*sin(math.rad(a)),.55+.26*sin(t*3),s.z-r*cos(math.rad(a)),a,t)
    else
        fish(o,6.1*sin(t*.54),-.42+.17*sin(t*3),-19.9+.54*cos(t*2),-90*cos(t*.54),t)
    end
end
function T.start(s,n,soft)
    local o=s.objects
    local j=n-312
    local h={stage=n,soft=soft,time=0,board=pools[j],j=j,mask=0,p=58,undo={},collect={},pearls={},angle=0,lift=0}
    s.quiet=h
    rm.scene.setFog(Vec3(.068,.104,.234),48,169)
    o.hush.active=false
    o.tgWorld.active=true
    o.hero.active=true
    o.shade.active=false
    for i=0,2 do
        o["tgGarden"..i].active=i==j-1
        h.pearls[i]=h.board:find(tostring(i+1))-1
    end
    stand(s,0,13.2)
    garden(s,0)
    paddle(s,0,13.2,0,0,0)
    music(s,68)
    shoot(s,"carp")
end
local function overhead(s)
    view(s,0,55.5,16.42,-76)
end
local function film(s,act)
    local h,t,o=s.quiet,s.clock,s.objects
    local skip="ENTER / A   Skip"
    if h.shot=="carp" then
        local duration=h.j==1 and 9.8 or 4.2
        local u=t/duration
        local f=ease((u-.39)/.61)
        local v=ease(u*1.51)
        local leap=math.max(0,sin(v*pi))
        local x,z=-5.1+10*v,9.72-25*v
        fish(o,x,-.57+2.97*leap,z,-22,t)
        paddle(s,0,13.2,0,t,0)
        view(s,-3.33*(1-f),2.18+53.32*f+leap*1.74,17.6-1.18*f,-2-74*f,-13*(1-f),4*sin(f*pi))
        if h.j>1 then
            local rise=ease(u)
            local side=h.j==2 and 1 or -1
            view(s,(h.j==2 and 8.8 or -17.6)*(1-rise),6.39+49.11*rise,-5.53+21.95*rise,-41-35*rise,0,side*6*sin(rise*pi))
        end
        if u>.24 and not h.splash then h.splash=true sound(s,"phDrop") end
        text(s,u<.84 and titles[h.j] or nil,u>.35 and (h.j==1 and "Three pearls will lift the veil." or h.j==2 and "Pink blossoms stop the boat." or "One last crossing.") or nil,skip)
        if act or u>=1 then
            h.shot=nil
            h.held=direction()
            play(s)
            overhead(s)
        end
        return
    end
    local last=h.j==3
    local u=t/(last and 8.48 or 3.91)
    local f=ease(u)
    local z=-13.2-f*22
    paddle(s,0,z,0,t,1)
    fish(o,1.86,.17+.92*sin(t*3),z-2.3,0,t)
    if last and u>.46 then
        pose(o.tghorizon,0,0,0,0,180)
        view(s,-.19+2*f,2.73,z-10.87,-11,180+4*f)
    else
        view(s,1.86-1.63*f,3.19-.38*f,z+8.42,-13,12-10*f)
    end
    text(s,nil,last and u>.49 and "A bell beyond the water." or nil,skip)
    if act or u>=1 then
        if not last then
            keep(s,h.stage+1)
            T.start(s,h.stage,h.soft)
        else
            o.tgWorld.active=false
            o.hush.active=true
            rm.scene.setFog(Vec3(.068,.104,.234),16,172)
            keep(s,98)
            h.echo,h.signal,h.sequence,h.stroke,h.map=0,0,0,0,0
            shore(s,98)
            sound(s,"qBell")
            shoot(s,"monastery")
        end
    end
end
local function slide(s,d)
    local h=s.quiet
    local p,_,n=glide(h.board,h.p,h.mask,d)
    if n==0 then
        h.hint=nil
        h.message="A rock. Try another heading."
        h.untilTime=h.time+1.38
        sound(s,"phBrush")
        return
    end
    h.message=nil
    h.undo[#h.undo+1]={h.p,h.mask,h.angle}
    if #h.undo>96 then table.remove(h.undo,1) end
    h.slide={from=h.p,to=p,d=d,n=n,time=0,angle=h.angle,turn=(yaw[d]-h.angle+180)%360-180}
    sound(s,"qPaddle")
end
local function drift(s,dt)
    local h=s.quiet
    local a=h.slide
    a.time=a.time+dt
    local turn=ease(a.time/.24)
    h.angle=a.angle+turn*a.turn
    local f=ease((a.time-.16)/(.39+a.n*.184))
    local x,z=point(a.from)
    local u,v=point(a.to)
    s.x,s.z=x+(u-x)*f,z+(v-z)*f
    local step=math.floor(f*a.n+.5)
    for i=(a.passed or 0)+1,step do
        local bit=pearl(h.board,a.from+delta[a.d]*i)
        if bit~=0 and (h.mask & bit)==0 then
            h.mask=h.mask|bit
            h.collect[bit==1 and 0 or bit==2 and 1 or 2]=h.time
            sound(s,bit==1 and "qLow" or bit==2 and "qMid" or "qHigh")
            if h.mask==7 then sound(s,"qYes") end
        end
    end
    a.passed=step
    if f==1 then
        h.slide=nil
        h.angle=yaw[a.d]
        h.p=a.to
        sound(s,"phDrop")
        if h.mask==7 and h.p==4 then
            sound(s,"qBell")
            shoot(s,"stream")
        end
    end
    return sin(f*pi)
end
function T.update(s,dt,act,cancel)
    local h=s.quiet
    h.time=h.time+dt
    if s.phase=="quietShot" then
        garden(s,dt)
        film(s,act)
        return
    end
    local d=direction()
    local fresh=d and h.held~=d
    h.held=d
    local speed=0
    if h.slide then speed=drift(s,dt)
    elseif cancel or rm.input.wasKeyPressed("LeftShift") then
        local prev=table.remove(h.undo)
        if prev then
            h.p,h.mask,h.angle=prev[1],prev[2],prev[3]
            s.x,s.z=point(h.p)
            sound(s,"phBrush")
            h.message=nil
        end
    elseif act then
        local nextMove=guide(h)
        h.hint=nextMove
        h.message=nextMove and "The carp points "..names[nextMove].."." or "Undo a stroke."
        h.untilTime=h.time+4
        sound(s,"phNote3")
    elseif fresh then slide(s,d) end
    garden(s,dt)
    paddle(s,s.x,s.z,h.angle,h.time,speed)
    overhead(s)
    local tip=h.mask==7 and "Reach the gold ring at the north gate." or
        h.j==1 and "Ride the current. Pass through all three pearls." or "Pink blossoms stop the boat."
    if h.message and h.time<h.untilTime then tip=h.message end
    text(s,nil,tip,"WASD   Paddle    SHIFT / B   Undo    E / A   Hint",titles[h.j].."    "..h.count.." / 3")
end
return T