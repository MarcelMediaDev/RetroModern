-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/NightPost.lua
--  Description: The Postmaster, both relay houses and the frozen parcel run.
-- =====================================================================================================================

local Post={}
local pose,view,text,move,music,stand,shoot,play,keep
function Post.bind(a,b,c,d,e,f,g,h,i)
    pose,view,text,move,music,stand,shoot,play,keep=a,b,c,d,e,f,g,h,i
end
local function ease(x)
    x=math.min(1,math.max(0,x))
    return x*x*(3-2*x)
end
local function cue(s,k) rm.audio.play(s.objects[k]) end
local function scale(object,x,y,z)
    object:getTransform().scale=Vec3(x,y,z)
end
function Post.clear(s)
    local o=s.objects
    o.poWest.active=false
    o.poEast.active=false
    o.poRide.active=false
    o.poDesk.active=false
end
function Post.hall(s)
    local o,t=s.objects,s.time
    for i=1,4 do
        local side=i%2==0 and 1 or -1
        pose(o["poWheel"..i],side*(i<=2 and 14 or 6),-4.23,6,0,0,t*27*side)
    end
    pose(o.poSteam,0,.61*math.sin(t*2),0)
    pose(o.poFlow,0,.24*math.sin(t),2*math.sin(t*.68))
    pose(o.poStars,.37*math.sin(t),.38*math.cos(t),.79*math.sin(t))
end
local function clerk(s,x,y,z,a,speak)
    local o,t=s.objects,s.time
    o.poDesk.active=true
    pose(o.poDesk,x,y,z,0,a)
    local bob=.131*math.sin(t*3)
    pose(o.poHead,0,bob,0)
    pose(o.poCap,0,3.29+bob,0,0,0,4*math.sin(t*3))
    pose(o.poEye,0,2.52+bob,.69)
    local blink=math.min(1,.07+math.abs(t%3.51-1.26)*9)
    scale(o.poEye,1,blink,1)
    pose(o.poMouth,0,1.83+bob,1.36)
    scale(o.poMouth,1,speak and .48+.81*math.abs(math.sin(t*14)) or .41,1)
    pose(o.poPaper,1.86,.452,1.87,0,-9)
    pose(o.poHand,1.86,.497+1.19*math.abs(math.sin(t*2)),1.87,0,0,7*math.sin(t*2))
end
local function back(s,paid)
    local h,o=s.night,s.objects
    h.post=nil
    Post.clear(s)
    o.vpn.active=true
    stand(s,h.from,8)
    music(s,48)
    rm.scene.setFog(Vec3(.063,.027,.142),11,41)
    if paid then
        keep(s,h.stage~=69 and 72 or h.from<0 and 70 or 71)
        cue(s,"poWhizz")
        shoot(s,"relay")
    else
        cue(s,"clickStep")
        play(s)
    end
end
local mirrors={{-5,0},{-5,-5},{0,-5},{0,4},{6,4},{6,-2}}
function Post.open(s,x)
    local o,h=s.objects,s.night
    h.from=x
    h.post={west=x<0,t=0,slash={false,true,true,false,false,false},count=0,burst=0,lap=0,at=0}
    o.vpn.active=false
    o.poWest.active=x<0
    o.poEast.active=x>0
    stand(s,x<0 and -5 or 0,x<0 and 6 or 6.17)
    rm.scene.clearFog()
    cue(s,"poToot")
    shoot(s,x<0 and "prism" or "sort")
end
function Post.bounds(s,x,z)
    if s.night.post.west then return math.abs(x)<9.69 and math.abs(z)<7.34 end
    return math.abs(x)<7.41 and z>=5.81 and z<=6.82
end
local function ray(o,j,x,z,a,b)
    local obj=o["poRay"..j]
    obj.active=true
    pose(obj,(x+a)*.5,.84,(z+b)*.5,0,x==a and 90 or 0)
    scale(obj,math.abs(a-x)+math.abs(b-z),1,1)
end
local function shine(s)
    local o,p=s.objects,s.night.post
    for j,k in ipairs(mirrors) do
        pose(o["poPrism"..j],k[1],0,k[2],0,p.slash[j] and 45 or -45)
        o["poRay"..j].active=false
    end
    o.poRay7.active=false
    local x,z,dx,dz=-9.14,0,1,0
    local hit={}
    for j=1,7 do
        local best,id=100,nil
        for i,k in ipairs(mirrors) do
            local a,b=k[1]-x,k[2]-z
            local d=a*dx+b*dz
            if d>0 and d<best and a*dz==b*dx then best,id=d,i end
        end
        if not id then
            ray(o,j,x,z,dx==0 and x or dx*9.13,dz==0 and z or dz*7.6)
            return j-1,dx==1 and z==-2 and j==7
        end
        local m=mirrors[id]
        ray(o,j,x,z,m[1],m[2])
        if hit[id] then return j-1,false end
        hit[id]=true
        x,z=m[1],m[2]
        local turn=p.slash[id] and -1 or 1
        dx,dz=dz*turn,dx*turn
    end
    return 6,false
end
local function west(s,p,act)
    local selected
    for i,k in ipairs(mirrors) do
        if (s.x-k[1])^2+(s.z-k[2])^2<2.13^2 then selected=i end
    end
    if selected and act then
        p.slash[selected]=not p.slash[selected]
        cue(s,"poChink")
    end
    local n,done=shine(s)
    if done and not p.won then p.won=0 cue(s,"poPaid") end
    view(s,0,20.41,4.25,-78)
    text(s,nil,done and "The west line is live" or "Reflect the signal to the blue crystal",selected and "E / A   Turn mirror" or "Walk to a mirror    ESC / B   Leave","DEAD LETTERS    "..n.." / 6")
end
-- A missed letter returns to the back of the queue. The seal survives the next wave.
local lanes={1,3,2,1,2,3,1,2,3,2}
local function belts(s,p,progress)
    local o=s.objects
    local lane=lanes[p.lap%#lanes+1]
    for i=1,3 do
        local x=(i-2)*5
        local letter=o["poBag"..i]
        local spam=o["poSpam"..i]
        local live=progress<.92 and not p.used and not p.won
        letter.active=live and i==lane
        spam.active=live and i~=lane
        local z=-6+12.4*math.min(1,progress/.92)
        pose(i==lane and letter or spam,x,.231,z,0,0,2*math.sin(s.time*9))
        pose(o["poRoll"..i],x,.17,-6.4+(s.time*4)%1.21)
        local ring=o["poStamp"..i]
        ring.active=math.abs(s.x-x)<2
        pose(ring,x,.241,4.07)
    end
    o.poBurst.active=p.burst>0
    pose(o.poBurst,p.mark or 0,1.76-p.burst*2,4.07,0,s.time*141)
    return lane
end
local function east(s,p,dt,act)
    p.burst=math.max(0,p.burst-dt)
    p.notice=math.max(0,(p.notice or 0)-dt)
    local period=2.81-math.min(4,p.count)*.151
    p.at=p.at+dt/period
    if p.at>=1 then
        if not p.used and not p.won then p.notice=.83 p.words="Missed it! Another is on the way." end
        p.at=p.at-1
        p.lap=p.lap+1
        p.used=false
    end
    local lane=belts(s,p,p.at)
    local ready=p.at>=.61 and p.at<.91 and not p.used
    local slot=math.floor(s.x/5+.5)+2
    if act and not p.won then
        p.notice=.74
        if not ready then
            p.words=p.used and "Next delivery..." or "Wait for the letter to reach the ring"
            cue(s,"clickStep")
        elseif math.abs(s.x-(slot-2)*5)>=2 then
            p.words="Stand behind a ring"
        elseif slot~=lane then
            p.used=true
            p.words="Junk mail! Look for a white envelope."
            cue(s,"poHiss")
        else
            p.used=true
            p.count=p.count+1
            p.mark=(lane-2)*5
            p.burst=.68
            p.words="Stamped!"
            cue(s,"poPaid")
            if p.count>=5 then p.won=0 end
        end
    end
    view(s,0,20.71,9.11,-69)
    text(s,nil,p.won and "The east line is live" or p.notice>0 and p.words or "Stamp the white envelope inside the ring",ready and "E / A   Stamp!" or "Move along the line    ESC / B   Leave","PRIORITY    "..p.count.." / 5")
end
function Post.update(s,dt,act,cancel)
    local p=s.night.post
    if p.won then
        p.won=p.won+dt
        if p.won>=1.16 then back(s,true) return end
    elseif cancel then back(s,false) return
    else move(s,dt,false) end
    if p.west then west(s,p,act and not p.won) else east(s,p,dt,act) end
end
function Post.frost(s)
    local o,h,t=s.objects,s.night,s.time
    for j,k in ipairs(h.stamps) do
        local obj=o["poSeal"..(j-1)]
        obj.active=not k.taken
        pose(obj,k.x,.047+.043*math.sin(t*4+j),k.z,0,11*math.sin(t*2+j))
    end
    pose(o.poSnow,.49*math.sin(t),-.65+.84*math.sin(t*.89),math.cos(t*.81))
    o.poTail.active=h.slide~=nil
    pose(o.poTail,s.x,.046,s.z,0,s.yaw)
    pose(o.poBell,0,1.34,-12,90,0,87*t)
    o.poTicket.active=s.phase=="nightShot" and s.clock<2.51
    pose(o.poTicket,-.29,1.95+.16*math.sin(t*3),10.56,84,101,9*math.sin(t*2))
    scale(o.poTicket,.61,.61,.61)
end
function Post.film(s,act,skip)
    local o,h,t=s.objects,s.night,s.clock
    if h.shot=="vpn" then
        if t<4.86 then
            local u=ease(t/4.86)
            view(s,-4.12+.28*u,-4.26+13*u,10.21+18*u,3-21*u,14-19*u,-4+7*u)
            text(s,nil,nil,skip,"VPN CATACOMBS")
        elseif t<10.18 then
            local u=ease((t-4.86)/5.32)
            clerk(s,0,.04,16,-11+21*u,t<7.56)
            if not h.toot then cue(s,"poToot") h.toot=true end
            view(s,-2.28+4.1*u,2.41,24.16-1.27*u,-2,-16+31*u)
            if t>=7.56 then
                pose(o.hero,0,.061,24,0,26)
                view(s,1.32,1.74,27.21,-5,22)
            end
            text(s,nil,t<7.56 and "POSTMASTER   Name?" or "SOGGY   I was told this was private.",skip)
        else
            clerk(s,0,.04,16,0,true)
            pose(o.hero,0,.061,24,0,180)
            local u=ease((t-10.18)/3.78)
            view(s,1.14-.97*u,2.37,22.78-.71*u,1,10-8*u)
            text(s,nil,"POSTMASTER   Quite right, Mr Stevenson.\nWest for mirrors. East for parcels.",skip)
        end
        if act or t>=14 then
            Post.clear(s)
            stand(s,0,24)
            play(s)
        end
    elseif h.shot=="prism" or h.shot=="sort" then
        local west=h.post.west
        if west then shine(s) else belts(s,h.post,0) end
        local u=ease(t/4.87)
        clerk(s,0,3.74,-8.61,-6+9*u,true)
        view(s,1.17-1.17*u,6.21+12.36*u,-1.73+7.34*u,-4-66*u,10-10*u)
        local line=west and "POSTMASTER   Six mirrors. One address." or "POSTMASTER   Stamp five letters. Leave the junk."
        local hint=west and "Turn the mirrors with E or A." or "Line up with the letter. Press E or A on arrival."
        text(s,nil,t<2.61 and line or hint,skip,west and "DEAD LETTERS" or "PRIORITY")
        if act or t>=5.24 then o.poDesk.active=false play(s) end
    elseif h.shot=="relay" then
        local u=ease((t-.71)/3.69)
        local x=h.from*(1-u)
        local y=6.7*math.sin(u*math.pi)
        local z=8+8*u
        local bank=math.sin(6.28*u)*13
        o.pinkWand.active=false
        o.poRide.active=true
        o.shade.active=false
        pose(o.poRide,x,y+.033,z,0,0,bank)
        pose(o.hero,x,y+.51,z,0,0,bank)
        pose(o.arm1,-.297,1.49,0,0,0,-74)
        pose(o.arm3,.297,1.49,0,0,0,74)
        view(s,x+2.24*(1-u),y+1.91+3*u,z+7.63,-3-21*u,16-16*u,-bank*.36)
        text(s,nil,h.stage==72 and "POSTMASTER   Gold line to the Cold Store!" or "SOGGY   I haven't paid for express!",skip)
        if act or t>=4.81 then
            stand(s,0,16)
            o.shade.active=true
            o.poRide.active=false
            o.pinkWand.active=true
            h.lane=0
            play(s)
        end
    else
        local u=ease((t-2.45)/3.57)
        pose(o.hero,0,.69,12,0,180+180*(1-u))
        if t<2.45 then
            view(s,3.89-.23*t,2.32,10.54-.21*t,-8,102-1.72*t)
            pose(o.hero,0,.69,12,0,111)
        else
            view(s,0,7+36.52*u,13.12-8.3*u,-43-44*u)
        end
        text(s,nil,h.stage==73 and "SOGGY   Next day delivery. No brakes." or "One last parcel. Return to sender.",skip,"THE COLD STORE")
        if act or t>6.21 then o.poTicket.active=false play(s) end
    end
end
return Post