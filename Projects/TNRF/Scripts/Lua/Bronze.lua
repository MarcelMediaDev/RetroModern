-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Bronze.lua
--  Description: The Bronze Catacombs and the first draw.
-- =====================================================================================================================

local C={}
local pose,view,text,keep,reset,stand,music,shoot,play,move,checkpoint
function C.bind(p,v,t,k,r,a,m,f,b,w,c)
    pose,view,text,keep,reset,stand,music,shoot,play,move,checkpoint=p,v,t,k,r,a,m,f,b,w,c
end
local abs,sin,cos,floor=math.abs,math.sin,math.cos,math.floor
local spacing=9.28
-- Low four bits give N E S W sockets. Negative stations run on the blue shaft.
local upper={3,3,13,11,10,13,6,14,13}
local lower={-11,-9,14,7,3,7,-12,10,5,-13,13,13,-13,-3,-11,3,15,7,9,-14,13,-14,7,-5,-10}
local dx,dz={0,1,0,-1},{-1,0,1,0}
local spawn={[292]=7,[293]=0,[294]=22,[295]=5,[296]=9,[297]=9,[298]=5}
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function point(h,i)
    local mid=(h.n-1)/2
    return (i%h.n-mid)*spacing,(floor(i/h.n)-mid)*spacing
end
local function nearest(h,x,z)
    local a,b=floor(x/spacing+h.n*.5),floor(z/spacing+h.n*.5)
    if a<0 or a>=h.n or b<0 or b>=h.n then return nil end
    return a+b*h.n
end
local function slot(v,d,r)
    return floor(abs(v)/2^((d-r)%4))%2==1
end
local function guild(h,i) return h.plan[i+1]>0 and 1 or 2 end
local function socket(h,i,d)
    return slot(h.plan[i+1],d,h.turn[guild(h,i)])
end
local function joined(h,i,d)
    local col=i%h.n+dx[d+1]
    local j=i+dx[d+1]+dz[d+1]*h.n
    return col>=0 and col<h.n and h.plan[j+1] and socket(h,i,d) and socket(h,j,d+2)
end
function C.bounds(s,x,z)
    local h=s.rift
    local i=nearest(h,x,z)
    if not i then return false end
    local u,v=point(h,i)
    local a,b=x-u,z-v
    if a*a+b*b<=7.29 then return true end
    local d=abs(a)>abs(b) and (a>0 and 1 or 3) or (b>0 and 2 or 0)
    return math.min(abs(a),abs(b))<1.09 and joined(h,i,d)
end
local function place(s,r1,r2)
    local o,h=s.objects,s.rift
    for i=0,#h.plan-1 do
        local x,z=point(h,i)
        pose(o["bcDisc"..i],x,0,z,0,-90*(guild(h,i)==1 and r1 or r2))
    end
end
local function layout(s)
    local h,o=s.rift,s.objects
    for i=0,24 do
        local v=h.plan[i+1]
        o["bcDisc"..i].active=v~=nil
        if v then
            o["bcSun"..i].active=v>0
            o["bcMoon"..i].active=v<0
            for d=0,3 do
                local arm=o["bcArm"..(i*4+d)]
                arm.active=slot(v,d,0)
                pose(arm,0,0,0,0,180-90*d)
            end
        end
    end
    place(s,0,0)
    local x,z=point(h,2)
    pose(o.bcDoor,x,0,z)
    pose(o.bcMark,x,0,z)
    o.bcPointer.active=false
    o.bcUnder.active=h.n==3
    o.bcLift.active=h.stage==292
    o.bcMark.active=h.stage==293 or h.stage>=297
    for j=0,3 do o["bcArrow"..j].active=false end
end
local function animate(s,opening)
    local h,o,t=s.rift,s.objects,s.rift.time
    local x,z=point(h,2)
    local show=h.shot=='open' and h.n==5
    o.bcScore.active=show
    if h.shot=="open" then o.bcMark.active=false end
    o.bcRays.active=show
    if show then
        local fall=ease((s.clock-.36)/1.21)
        pose(o.bcScore,x,9.03+11*(1-fall)+.14*sin(13*s.clock)*(1-ease((s.clock-1.56)/.72)),z-4.51)
        pose(o.bcRays,x,9.03,z-4.92,0,0,t*19)
        if fall==1 and not h.bell then h.bell=true rm.audio.play(o.bcOath) end
    end
    pose(o.bcWheel,x,7.41,z-7.19,0,0,t*3)
    pose(o.bcHand,x,7.41,z-6.61,0,0,-6*(floor(t)+ease((t%1)*4))-132*opening)
    pose(o.bcWest,x-3.1*opening,0,z)
    pose(o.bcEast,x+3.1*opening,0,z)
    pose(o.bcDust,1.71*sin(t*.32),1.4*sin(t*.57),0,0,t*1.53)
    pose(o.bcFire,s.x,.34+.13*sin(3*t),s.z,0,87*t)
    for j=0,2 do
        local active=(j==0)==(h.n==3)
        local awake=h.stage>=297 or h.stage==293 or h.stage==294+j and j>0
        local tomb,crest,light=o["bcTomb"..j],o["bcCrest"..j],o["bcLight"..j]
        tomb.active=active
        light.active=active
        crest.active=active and not awake
        if active then
            local u,v=point(h,j==0 and 0 or j==1 and 5 or 9)
            local rise=awake and 1 or h.shot=="witness" and h.who==j and ease(t*.74) or 0
            pose(tomb,u,.14+.07*sin(t*3)+.39*rise,v-1.58,0,8*sin(t*2),-18+18*rise)
            pose(crest,u,.064+.056*sin(t*4),v,0,t*72)
            pose(light,u,0,v)
        end
    end
end
function C.start(s,n)
    local o=s.objects
    local h={stage=n,n=n<294 and 3 or 5,plan=n<294 and upper or lower,turn={0,0},zoom=0,time=0}
    s.rift=h
    o.rift.active=false
    o.bcWorld.active=true
    o.skyLight:setProperty("Light","intensity",2.68)
    rm.scene.setFog(Vec3(.136,.085,.19),17,65)
    music(s,n<294 and 59 or 60)
    stand(s,point(h,spawn[n]))
    layout(s)
    animate(s,0)
    if n==292 or n==294 then shoot(s,n==292 and "fall" or "gallery") else play(s) end
    view(s,s.x,17,s.z+10,-59)
end
local function nextRoom(s,n)
    keep(s,n)
    C.start(s,n)
end
local lines={
    [0]={"KEEPER   Two captains. One match.","KEEPER   The King buried the result."},
    {"RED   I took his hand at the whistle.","RED   We'd played for nine years."},
    {"BLUE   Neither side scored. We drew.","BLUE   The King ordered extra time."}
}
local skip="ENTER / A   Skip"
local function film(s,act)
    local h,o,t=s.rift,s.objects,s.clock
    local x,z=point(h,2)
    local u,v=s.x,s.z
    local k=h.shot
    if k=="fall" then
        local y=10.5*(1-ease(t/4.2))
        pose(o.bcLift,u,y,v,0,0,0)
        pose(o.hero,u,y+.11,v,0,180)
        pose(o.shade,u,y+.092,v)
        local f=ease((t-3.91)/4.03)
        view(s,u+2.72*(1-f),y+2.3+15*f,v+5+4*f,-11-47*f,23*(1-f),-4*sin(t*.79))
        text(s,"THE BRONZE CATACOMBS",t>3.3 and "GEORGE   That's a long way down for a changing room." or nil,skip)
        if act or t>=8.27 then
            o.bcLift.active=false
            stand(s,u,v)
            h.shot=nil
            play(s)
        end
    elseif k=="gallery" then
        local f=ease(t/7)
        view(s,-18.56+37.12*ease(t/4.57)*(1-ease((t-4.57)/2.43)),4+21*f,-3+30*f,-24-32*f)
        text(s,"THE FIRST DRAW",t>1.37 and "KEEPER   Wake both captains. Bring me their score." or nil,skip)
        if act or t>=7.2 then h.shot=nil play(s) end
    elseif k=="witness" then
        local w=h.who
        local f=ease(t/5.87)
        local unwind=1-ease((t-3.21)/2.44)
        place(s,h.turn[1]*unwind,h.turn[2]*unwind)
        if t<3.18 then
            view(s,u+2.16-f,1.43+f,v+2.33,1,29-14*f)
        else
            view(s,u-2.98,2.42,v+3.03,-11,-35)
        end
        text(s,({"THE KEEPER","RED CAPTAIN","BLUE CAPTAIN"})[w+1],lines[w][t<3.18 and 1 or 2],skip)
        if act or t>=6.14 then
            nextRoom(s,w==0 and 293 or h.stage==294 and 294+w or w==2 and 297 or 298)
        end
    else
        local delay=h.n==5 and 1.16 or 0
        local f=ease((t-1.44-delay)/3.86)
        local g=ease((t-3.45-delay)/2.26)
        if h.n==5 and t<3.63 then
            view(s,x,5.79+.47*f,z+8.91-t*.61,15+1.3*f,0,2*(1-ease(t/2)))
        else
            view(s,x+3.56*(1-f),3.11+.67*sin(f*3.14)-1.18*f,z+6.86-8.75*g,-11+14*f,26*(1-f))
        end
        pose(o.hero,x,.061+.093*abs(sin(g*19)),z-g*4.79,0,180)
        pose(o.shade,x,.051,z-g*4.79)
        text(s,h.n==3 and "THE LOWER VAULT" or "THE FINAL SCORE",h.n==5 and t>1.51 and "GEORGE   A draw. How hard was that to say?" or nil,skip)
        if act or t>=5.74+delay then
            if h.n==3 then nextRoom(s,294) else
                o.bcWorld.active=false
                o.rift.active=true
                o.skyLight:setProperty("Light","intensity",3.2)
                rm.scene.setFog(Vec3(.424,.299,.36),18,76)
                checkpoint(s,4,true)
                reset(s,87)
            end
        end
    end
end
local goals={
    [292]="Wake the keeper in the north-west.",
    "Reach the gold gate in the north-east.",
    "Wake the red and blue captains.",
    "Find Blue on the east side.",
    "Find Red on the west side.",
    "Reach the clock at the north gate.",
    "Reach the clock at the north gate."
}
function C.update(s,dt,act,cancel)
    local h,o=s.rift,s.objects
    h.time=h.time+dt
    animate(s,h.shot=="open" and ease((s.clock-.39)/2.96) or 0)
    if s.phase=="riftShot" then film(s,act) return end
    local n=h.stage
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        h.map=not h.map
        if h.map then rm.scene.setFog(Vec3(.136,.085,.19),68,108)
        else rm.scene.setFog(Vec3(.136,.085,.19),17,65) end
    end
    if h.spin then
        local g=h.spin
        h.elapsed=h.elapsed+dt
        local f=ease(h.elapsed/.51)
        place(s,h.turn[1]+(g==1 and f or 0),h.turn[2]+(g==2 and f or 0))
        pose(o.hero,s.x,.06+.38*sin(f*3.14159),s.z,0,180-360*f)
        if f>=1 then
            h.turn[g]=(h.turn[g]+1)%4
            h.spin=nil
        end
    else
        move(s,dt,cancel)
    end
    local i=nearest(h,s.x,s.z)
    local x,z=point(h,i)
    local d=(s.x-x)^2+(s.z-z)^2
    local w=n==292 and i==0 and 0 or (n==294 or n==296) and i==5 and 1 or
        (n==294 or n==295) and i==9 and 2
    local gate=i==2 and (n==293 or n>=297)
    local g=guild(h,i)
    if not h.spin then
        if (w or gate) and d<.18 then
            stand(s,x,z)
            rm.scene.setFog(Vec3(.136,.085,.19),17,65)
            for j=0,3 do o["bcArrow"..j].active=false end
            o.bcPointer.active=false
            h.who=w
            rm.audio.play(o.bcOath)
            shoot(s,w and "witness" or "open")
            return
        elseif act and d<=4.25 then
            stand(s,x,z)
            h.spin,h.elapsed=g,0
            rm.audio.play(o.bcTick)
        end
    end
    for j=0,3 do
        local arrow=o["bcArrow"..j]
        arrow.active=not h.spin and joined(h,i,j) or false
        if arrow.active then
            pose(arrow,x+dx[j+1]*4.57,.13+.05*sin(s.clock*5),z+dz[j+1]*4.57,0,180-90*j)
        end
    end
    h.zoom=h.zoom+((h.map and 1 or 0)-h.zoom)*(1-math.exp(-dt*7))
    local f=h.zoom
    view(s,s.x*(1-f),17+f*(h.n==3 and 24 or 51),(s.z+10)*(1-f)+f*(h.n==3 and 3.2 or 5.5),-59-30*f)
    o.bcPointer.active=f>.3
    if f>.3 then pose(o.bcPointer,s.x,2.03+.31*sin(s.clock*6),s.z,0,s.clock*74) end
    local hint=h.spin and "Turning..." or d>4.25 and "Follow green joints" or
        (g==1 and "E / A   Turn all orange" or "E / A   Turn all blue")
    text(s,nil,goals[n],hint.."     TAB / LB   "..(h.map and "Close map" or "Map"),h.n==3 and "THE ESCAPEMENT" or "THE FIRST DRAW")
end

return C