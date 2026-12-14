-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Incognito.lua
--  Description: Velvet Quay, the twin stacks and the Algorithm.
-- =====================================================================================================================

local Feed=require("LastFeed")
local Post=require("NightPost")
local N={}
local pose,view,text,phase,checkpoint,move,music
function N.bind(p,v,t,f,c,m,b)
    pose,view,text,phase,checkpoint,move,music=p,v,t,f,c,m,b
end
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function shoot(s,key)
    s.night.shot=key
    phase(s,"nightShot")
end
local function keep(s,n)
    s.night.stage=n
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
    phase(s,"nightWalk")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end
local function note(s,words)
    s.night.words=words
    cue(s,"voice3")
    shoot(s,"words")
end
function N.clear(s)
    s.objects.fdPier.active=false
    Post.clear(s)
    local o=s.objects
    for _,key in ipairs({"canal","stacks","engineRoom","ice","vpn","pinkWand","maskHat"}) do o[key].active=false end
    s.night=nil
end
local routes={{0,24,-8,24,0},{-8,24,-16,24,1},{-16,24,-16,16,1},{-16,16,-16,8,0},{-8,24,-8,16,0},{-8,16,0,16,1},{0,16,8,16,1},{8,16,8,24,0},{8,24,16,24,1},{16,24,16,16,0},{16,16,16,8,1},{0,16,0,8,0},{0,8,0,0,2}}
local floors={{"....#..",".......",".#..##.","...#...","..#...#",".#.....","#......"},{"###..#.","..#....","...#...","#.#....","#...#..","...##.#","......."}}
local function hub(s)
    Post.clear(s)
    local o,h=s.objects,s.night
    o.vpn.active=true
    o.stacks.active=false
    h.lane=0
    stand(s,0,h.stage==69 and 24 or 16)
    rm.scene.setFog(Vec3(.063,.027,.142),11,41)
    music(s,48)
end
local function frozen(s)
    local o,h=s.objects,s.night
    o.ice.active=true
    o.vpn.active=false
    o.stacks.active=false
    o.ice0.active=h.stage==73
    o.ice1.active=h.stage==74
    h.col,h.row=4,7
    if h.stampRoom~=h.stage then
        h.stampRoom=h.stage
        h.stamps=h.stage==73 and {{x=8,z=4},{x=12,z=0},{x=-12,z=-8}} or {{x=-8,z=-8},{x=12,z=-12},{x=8,z=4}}
        h.postage=0
    end
    h.slide=nil
    h.ready=true
    stand(s,0,12)
    pose(o.mail,0,0,12)
    rm.scene.clearFog()
    music(s,49)
end
local function crossing(h,x,z)
    for _,r in ipairs(routes) do
        local a,b,u,v,k=r[1],r[2],r[3],r[4],r[5]
        if math.abs(x-a)<=1.88 and math.abs(z-b)<=1.88 or math.abs(x-u)<=1.88 and math.abs(z-v)<=1.88 then return true end
        if k==h.lane or k==2 and h.stage==72 then
            if a==u and math.abs(x-a)<1.09 and math.abs(z-(b+v)*.5)<4 then return true end
            if b==v and math.abs(z-b)<1.09 and math.abs(x-(a+u)*.5)<4 then return true end
        end
    end
    return false
end
local function circuits(s)
    Post.hall(s)
    local h,o=s.night,s.objects
    o.amberRoute.active=h.lane==0
    o.aquaRoute.active=h.lane==1
    o.goldRoute.active=h.stage==72
    o.relay0.active=h.stage==69 or h.stage==71
    o.relay1.active=h.stage==69 or h.stage==70
    pose(o.relay0,-16,.11*math.sin(s.time*4),8,0,s.time*89)
    pose(o.relay1,16,.11*math.cos(s.time*4),8,0,s.time*89)
end
local function service(s,dt,act,cancel)
    local h,o=s.night,s.objects
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        h.map=not h.map
        if h.map then rm.scene.clearFog() else rm.scene.setFog(Vec3(.063,.027,.142),11,41) end
    end
    if h.map then
        view(s,0,35,12.5,-89.4)
        text(s,nil,"Trace both circuits to the relays","TAB / LB   Return","VPN CATACOMBS")
        return
    end
    move(s,dt,cancel)
    local x=math.floor(s.x/8+.5)*8
    local z=math.floor(s.z/8+.5)*8
    local safe=math.abs(s.x-x)<1.65 and math.abs(s.z-z)<1.65
    local line=h.stage==69 and "Power both golden relays" or h.stage==70 and "Find the east relay" or h.stage==71 and "Find the west relay" or "Follow gold to the Cold Store"
    local hint=safe and "E / A   Swap bridges    TAB   Plan" or "Cross to a square to switch"
    view(s,s.x*.84,12.9,s.z+6.45,-59)
    if safe and math.abs(x)==16 and z==8 then
        local left=x<0
        local active=left and o.relay0.active or not left and o.relay1.active
        hint=active and "E / A   Connect relay" or "E / A   Return to centre"
        if act then
            if active then Post.open(s,x) return end
            h.from=x
            cue(s,"filed")
            shoot(s,"relay")
            return
        end
    elseif safe and z==0 and x==0 then
        hint="E / A   Send a parcel"
        if act then
            keep(s,73)
            frozen(s)
            shoot(s,"post")
            return
        end
    elseif safe and act then
        h.lane=1-h.lane
        cue(s,"login")
        circuits(s)
    end
    text(s,nil,line,hint,h.lane==0 and "VPN   PINK" or "VPN   BLUE",s.saved>0 and "CHECKPOINT" or nil)
end
local function ice(s,dt,act)
    local h,o=s.night,s.objects
    if h.slide then
        local m=h.slide
        m.t=math.min(1,m.t+dt*13/m.d)
        local a=m.t
        s.x,s.z=m.x+(m.u-m.x)*a,m.z+(m.v-m.z)*a
        pose(o.mail,s.x,0,s.z,0,m.yaw)
        pose(o.hero,s.x,.69,s.z,0,m.yaw,7*math.sin(a*6.28))
        pose(o.shade,s.x,.71,s.z)
        for j=1,3,2 do pose(o["arm"..j],(j-2)*.297,1.49,0,-23,0,(j-2)*52) end
        if m.t>=1 then
            h.slide=nil
            for _,k in ipairs(h.stamps) do
                if not k.taken and s.x==k.x and s.z==k.z then
                    k.taken=true
                    h.postage=h.postage+1
                    cue(s,"poPaid")
                end
            end
            if h.col==4 and h.row==1 and h.postage==3 then
                cue(s,"filed")
                if h.stage==73 then
                    keep(s,74)
                    frozen(s)
                    shoot(s,"nextPost")
                else
                    checkpoint(s,3,true)
                    o.ice.active=false
                    Feed.start(s)
                end
                return
            end
            cue(s,"clickStep")
        end
    else
        pose(o.hero,s.x,.69,s.z,0,s.yaw)
        pose(o.shade,s.x,.71,s.z)
        if act then frozen(s) return end
        local dx,dz=rm.input.leftStick()
        if rm.input.isKeyDown("W") or rm.input.isKeyDown("Up") or rm.input.isGamepadDown("DpadUp") then dz=-1 end
        if rm.input.isKeyDown("S") or rm.input.isKeyDown("Down") or rm.input.isGamepadDown("DpadDown") then dz=1 end
        if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then dx=-1 end
        if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then dx=1 end
        if math.max(math.abs(dx),math.abs(dz))<.38 then h.ready=true
        elseif h.ready then
            h.ready=false
            if math.abs(dx)>math.abs(dz) then dx,dz=dx>0 and 1 or -1,0
            else dx,dz=0,dz>0 and 1 or -1 end
            local grid=floors[h.stage-72]
            local u,v=h.col,h.row
            while grid[v+dz] and u+dx>=1 and grid[v+dz]:sub(u+dx,u+dx)=="." do
                u,v=u+dx,v+dz
            end
            if u~=h.col or v~=h.row then
                s.yaw=math.deg(math.atan(dx,dz))
                h.slide={t=0,x=s.x,z=s.z,u=(u-4)*4,v=(v-4)*4,yaw=s.yaw,d=(math.abs(u-h.col)+math.abs(v-h.row))*4}
                h.col,h.row=u,v
                s:sound("turn")
            else cue(s,"denied") end
        end
    end
    view(s,0,43.52,4.82,-87)
    text(s,nil,h.postage==3 and "Stop inside the pink ring" or "Stop on the letters    "..h.postage.." / 3","WASD   Slide     E / A   Return to start","COLD STORE    "..(h.stage-72).." / 2")
end
local function archive(s,fromDoor)
    local o,h=s.objects,s.night
    o.canal.active=false
    o.maskHat.active=false
    o.stacks.active=true
    o.twin.active=h.stage<67
    h.link=true
    local n=h.stage-64
    stand(s,-6,20-n*10)
    h.tx,h.tz=-s.x,s.z
    music(s,47)
    pose(o.reader,-9,0,18)
    pose(o.doorSeal,0,0,-21.1)
    rm.scene.setFog(Vec3(.096,.043,.155),11,44)
    if fromDoor then shoot(s,"file") else play(s) end
end
function N.start(s,stage)
    local o=s.objects
    for _,key in ipairs({"zone3","foe","tool3","gate","pad0","pad1","pad2","body0","friend"}) do o[key].active=false end
    s.night={stage=stage}
    Feed.bind(pose,view,text,phase,checkpoint,move,music,stand,play,shoot)
    Post.bind(pose,view,text,move,music,stand,shoot,play,keep)
    o.hero.active=true
    o.body3.active=true
    o.pinkWand.active=true
    o.shade.active=true
    o.skyLight:setProperty("Light","intensity",2.38)
    if stage==68 or stage==265 or stage==266 then Feed.start(s,stage==68 and 1 or stage-263) return end
    if stage>=73 then frozen(s) play(s) return end
    if stage>=69 then hub(s) play(s) return end
    if stage>=64 then archive(s,false) return end
    o.canal.active=true
    o.maskHat.active=stage>=61
    stand(s,stage==63 and 4 or 0,stage==63 and -13 or stage==62 and 11 or stage==61 and 16 or 29)
    rm.scene.setFog(Vec3(.102,.029,.173),14,76)
    view(s,0,4.18,s.z+7.46,-19)
    music(s,46)
    o.vCabinet.active=false
    if stage==60 then shoot(s,"quay") else play(s) end
end
local tiles={{0,8},{0,4},{-4,4},{-4,0},{-4,-4},{0,-4},{4,-4},{4,-8},{4,4},{8,4}}
local books={{3,14,-9,10},{10,4,-3,0},{6,-6,-10,-10}}
local function onGlass(h,x,z)
    for i,p in ipairs(tiles) do
        local visible=i==2 or i==5 or (i==3 or i==4)==(h.dark==true)
        if visible and math.abs(x-p[1])<=2 and math.abs(z-p[2])<=2 then return true end
    end
    return false
end
local function tide(s,dt,act)
    local h=s.night
    local island=near(s,0,4,1.8) or near(s,-4,-4,1.8)
    if not h.key and near(s,8,4,1.51) then
        h.key=true
        cue(s,"vChime")
    end
    if island and act and h.key and (h.dusk==0 or h.dusk==1) then
        h.dark=not h.dark
        cue(s,"vSwap")
    end
    h.dusk=math.min(1,math.max(0,(h.dusk or 0)+dt*(h.dark and 2.5 or -2.5)))
    if not h.key then return "Take the key on the east branch","Follow gold to the right" end
    if island then return "Raise the sunken path","E / A   Swap gold and blue" end
    if h.dark then return "Reach the far pink ring","Follow the blue glass" end
    if s.z< -2 then return "Reach the far bank","Follow gold to the right" end
    return "Return to the pink ring","E / A   Turn the key"
end
-- The mirror follows the reader until the last aisle breaks the link.
local cases={{-6,12,5.77},{7.88,6.5,4.18},{-4.46,2,4.18},{-6,-4.5,5.77},{6,-4.5,5.77}}
local calls={{-2.4,9},{-10,4},{-3,-7},{9,-2}}
local function room(s)
    local h=s.night
    h.aisle=h.stage
    h.link=h.stage<66
    h.open={}
    h.gap={}
    h.focus=false
    h.tx,h.tz=-s.x,s.z
    h.tyaw=180
    h.read=false
    h.stride=0
end
local function blocked(h,x,z)
    for i,b in ipairs(cases) do
        if (h.gap[i] or 0)<.97 and math.abs(z-b[2])<1.06 and math.abs(x-b[1])<b[3]+.32 then return true end
    end
    return false
end
local function libraryBounds(s,x,z)
    local h=s.night
    if z>21.39-10*(math.min(h.stage,67)-64) or z< -20.42 or x< -11.36 then return false end
    if h.stage<67 and z<8.68-10*(h.stage-64) then return false end
    if h.stage==67 then return x<1.96 and (x<-.79 or z<=-13) end
    if (x+9)^2+(z-18)^2<1 then return false end
    if h.focus then
        if x<.88 or x>11.36 then return false end
    elseif x>-.87 then return false end
    if blocked(h,x,z) or (h.link and blocked(h,-x,z)) then return false end
    return true
end
function N.bounds(s,x,z)
    local h=s.night
    if h.post then return Post.bounds(s,x,z) end
    if h.stage>=69 then return crossing(h,x,z) end
    if h.stage==68 then return math.abs(x)<8.42 and z>= -7.8 and z<=5.4 end
    if h.stage>=64 then return libraryBounds(s,x,z) end
    if math.abs(x)>14.5 or z>31 or z< -28.2 then return false end
    if h.stage<62 and z<10.69 or h.stage==63 and z> -10.39 then return false end
    if z<10 and z> -10 and (x< -7.46 or x>9.86) then return false end
    if z>=10 and math.abs(math.abs(x)-11)<3.34 and z>=14.39 and z<19.71 then return false end
    if z<=-10 and math.abs(math.abs(x)-10)<3.34 and z>=-26.61 and z< -21.45 then return false end
    if (x-2.44)^2+(z-27.19)^2<.48 or (x-8.12)^2+(z-22.07)^2<.52 then return false end
    if h.stage==60 and (x+11)^2+(z-21.56)^2<.79 or (x+2.34)^2+(z+26.22)^2<.57 then return false end
    return true
end
local function quayLife(s)
    local o,t,h=s.objects,s.time,s.night
    local intro=s.phase=="nightShot" and h.shot=="quay"
    local a=intro and s.clock or 99
    local w=math.sin(t*1.61)
    pose(o.vCat,0,14.83,-28.51)
    pose(o.vEyes,0,15.61,-26.91)
    local blink=math.min(1,.05+math.abs(t%4.32-1.33)*8)
    o.vEyes:getTransform().scale=Vec3(1,blink,1)
    pose(o.vPaw,5.91,11.38,-25.66,-29-26*w,0,-15+6*w)
    pose(o.vLights,.66*w,math.sin(t*.62),0)
    pose(o.vRipple,.22*w,.01*w,math.sin(t*.59)*.18)
    local x=-12.74+1.36*math.sin(t*.61)
    if intro then x=-21.2+8.46*ease((a-3.27)/4.26) end
    local y=-1.29+.093*math.sin(t*2.66)
    pose(o.gondola,x,y,1.47,0,0,2*w)
    local speaking=a>10.83 and a<13.61
    local lip=speaking and .27*math.abs(math.sin(a*14)) or .027
    pose(o.vCaptain,x+.66,y+.62,1.83,0,0,4*w)
    pose(o.vJaw,x+.66-.1*w,y+2.22-lip,2.67,0,0,4*w)
    o.vBanner.active=a>=11.09
    pose(o.vBanner,0,9.23+2.91*(1-ease((a-11.09)/.6)),-25.8,0,0,1.31*w)
    o.vCabinet.active=h.faces~=nil
    local open=h.stage>=62
    local splash=h.shot=="water" and s.phase=="nightShot"
    o.vSpray.active=splash and s.clock>.29
    if splash then
        local b=ease((s.clock-.28)/.81)
        pose(o.vSpray,s.x,-1.28+math.sin(b*3.14)*.51,s.z,0,231*b)
        o.vSpray:getTransform().scale=Vec3(.31+1.6*b,.09+1.21*math.sin(b*3.14),.31+1.6*b)
    end
    o.vDay.active=open
    o.vNight.active=open
    o.vPool.active=true
    local night=h.dark and 1 or 0
    h.dusk=h.dusk or night
    local y=ease(h.dusk)
    local fall=h.shot=="flip" and s.phase=="nightShot" and 1-ease(s.clock/1.92) or 0
    pose(o.vDay,0,-1.84*(y+fall),0)
    pose(o.vNight,0,-1.84*(1-y),0)
    o.vKey.active=open and not h.key and h.stage==62
    pose(o.vKey,8,.87+.171*math.sin(t*3),4,-76,0,27+13*math.sin(t*2))
    for j=1,2 do
        local fish=o["vFin"..j]
        local u=(t*.31+j*.58)%1
        pose(fish,j==1 and -8 or 8,-1.71+2.73*math.sin(u*6.283),-7+8*u,-86+345*u)
        local chime=j==1 and o.vEast or o.vWest
        chime.active=h.key==true and h.stage==62
        pose(chime,j==1 and 0 or -4,.1,j==1 and 4 or -4,0,t*96)
    end
end

local function arrival(s,t,act,skip)
    local h,o=s.night,s.objects
    if t<4.18 then
        local u=ease(t/4.18)
        view(s,-3.7+7*u,15.64-8.81*u,-10+14*u,-4-8*u,-18+24*u,4-7*u)
        text(s,nil,nil,skip,"III    VELVET QUAY")
    elseif t<7.13 then
        local u=ease((t-4.18)/2.95)
        view(s,-11.6+4.32*u,.09+1.24*u,6.91+2.87*u,4+7*u,40-11*u,-4+4*u)
        text(s,nil,nil,skip,"INCOGNITO DISTRICT")
    elseif t<9.69 then
        view(s,1.16,1.79,30.54-.25*(t-7),-6,-24)
        text(s,nil,"MARCEL   You've been here before?",skip)
        if not h.spoken then h.spoken=true cue(s,"voice0") end
    elseif t<10.98 then
        pose(o.hero,0,.05,29,0,51+12*math.sin(t*4))
        pose(o.arm1,-.297,1.49,0,-52*math.sin((t-9.69)*1.02),0,-19)
        view(s,2.29,1.83,31.1,-7,47)
        text(s,nil,"SOGGY   Never.",skip)
        if not h.reply then h.reply=true cue(s,"voice3") end
    elseif t<13.91 then
        local u=ease((t-10.98)/2.93)
        view(s,-12.59+.67*u,1.33,7.76-1.2*u,-5,0)
        text(s,nil,"PORTER   Evening, Joe! The usual?",skip)
        if not h.call then h.call=true cue(s,"vCall") end
    elseif t<15.46 then
        local u=ease((t-13.91)/1.55)
        view(s,.3,9.19,-15.41-2.35*u,0)
        text(s,nil,nil,skip)
    else
        local u=ease((t-15.46)/3.01)
        view(s,-.63+u,1.43+.51*u,32.47+u,-3+9*u,-22+10*u)
        pose(o.hero,0,.05,29,0,51+123*ease((t-15.46)/.71))
        pose(o.arm1,-.297,1.49,0,-142*math.sin(math.pi*ease((t-15.71)/1.92)),0,-12)
        text(s,nil,"SOGGY   They've changed the sign.",skip)
    end
    if act or t>=18.47 then stand(s,0,29) play(s) end
end

-- Reflections occupy fixed hooks. Swaps move the upper row only.
local function cabinet(s,dt,act,cancel)
    local h,o=s.night,s.objects
    local f=h.faces
    local axis=rm.input.leftStick()
    local dir=0
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") or axis<-.46 then dir=-1
    elseif rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") or axis>.46 then dir=1 end
    f.delay=math.max(0,f.delay-dt)
    if not f.won then
        if dir~=0 and (dir~=f.dir or f.delay<=0) then
            f.cursor=(f.cursor-1+dir)%5+1
            f.delay=dir==f.dir and .16 or .34
            cue(s,"clickStep")
        end
        f.dir=dir
        if cancel then
            if f.held then f.held=nil
            else
                h.faces=nil
                o.vCabinet.active=false
                music(s,46)
                return
            end
        elseif act then
            if f.held==nil then
                f.held=f.cursor
                cue(s,"login")
            else
                local i,j=f.held,f.cursor
                f.order[i],f.order[j]=f.order[j],f.order[i]
                f.held=nil
                cue(s,"vSwap")
            end
        end
    end
    view(s,80,4,11.32,0)
    local pairs=0
    for j,id in ipairs(f.order) do
        local x=(j-3)*2.41
        local obj=o["vFace"..id]
        local goal=x+(f.held==j and .1*math.sin(s.time*7) or 0)
        f.at[id]=f.at[id] and f.at[id]+(goal-f.at[id])*math.min(1,dt*13) or goal
        local arc=math.min(1,math.abs(f.at[id]-goal))
        pose(obj,f.at[id],1.44+.21*arc,.11+arc*.61,0,0,f.held==j and 13 or 0)
        pose(o["vGhost"..j],x,-1.44,0,0,0,180)
        o["vPin"..j].active=id==j
        pose(o["vPin"..j],x,0,.37)
        if id==j then pairs=pairs+1 end
    end
    o.vHold.active=f.held~=nil
    pose(o.vHold,((f.held or 3)-3)*2.41,1.44,.37,0,0,s.time*57)
    pose(o.vPick,(f.cursor-3)*2.41,1.44,.36,0,0,-s.time*31)
    if pairs==5 then
        if not f.won then cue(s,"vChime") f.won=0 end
        f.won=f.won+dt
        text(s,nil,"One face on the house.",nil,"FALSE FACES    5 / 5")
        if f.won>=1 then
            h.faces=nil
            o.vCabinet.active=false
            keep(s,61)
            o.maskHat.active=true
            music(s,46)
            shoot(s,"mask")
        end
    else
        text(s,nil,"Match each mask to the reflection below",f.held and "A D   Move   E / A   Swap   ESC / B   Drop" or "A D   Move   E / A   Pick   ESC / B   Leave","FALSE FACES    "..pairs.." / 5")
    end
end

local function canal(s)
    local o,h,t=s.objects,s.night,s.time
    pose(o.tideLight,.64*math.sin(t*2),.023*math.sin(t*4.5),.031*math.sin(t))
    pose(o.glitter,1.1*math.cos(t*.5),.7*math.sin(t),1.7*math.sin(t*.35))
    quayLife(s)
    pose(o.glassGate,0,.05,11.66,0,9*math.sin(t*2))
    o.glassGate.active=h.stage<62
    o.northGate.active=h.stage>=62
    pose(o.northGate,0,.04,-27.69,0,8*math.sin(t*2))
    o.secretWalk.active=false
    o.dayWalk.active=h.stage<62
    o.bellJar.active=h.stage==60
    pose(o.bellJar,-11,0,21.56,0,9*math.sin(t*3))
    pose(o.neonFriend,2.44,.04,27.19,0,-49+6*math.sin(t*1.57))
    pose(o.nightClerk,8.12,.05,22.07,0,-29+6*math.sin(t*2.4))
    pose(o.admit,-2.34,.05,-26.22,0,29+6*math.sin(t*1.74))
    for j=0,2 do
        local x=9.6*math.sin(t*(.71+j*.076)+j*2)
        local z=-14-j*3.7
        pose(o["ad"..j],x,1.29+.27*math.sin(t*3+j),z,0,0,13*math.cos(t*5+j))
        if h.stage==63 and s.phase=="nightWalk" and near(s,x,z,1.38) and s.inv<=0 then
            s.inv,s.stun=1.22,.31
            s.hearts=s.hearts-1
            cue(s,"upsell")
            if s.hearts<=0 then
                s.hearts=s.bonus and 6 or 5
                stand(s,4,-12)
                note(s,"Five free trials. Five charges.\nSOGGY   Right. Roll through the ads.")
            end
        end
    end
end
local function market(s,dt,act,cancel)
    local o,h=s.objects,s.night
    move(s,dt,cancel)
    local x,z=s.x,s.z
    local hint="TAB / LB   Look down"
    local task="Find a disguise at False Faces"
    if h.stage==61 then task="Take the mask to the pink mirror"
    elseif h.stage==62 then task,hint=tide(s,dt,act)
    elseif h.stage==63 then task="Pass the ads and reach the Archives" hint="SHIFT / B   Roll" end
    local overhead=rm.input.isKeyDown("Tab") or rm.input.isGamepadDown("LeftShoulder")
    if overhead or math.abs(z)<11.68 then
        view(s,x*.71,16.41,z+3.71,-76)
    else
        local a=ease((math.abs(z)-11.68)/4)
        view(s,x*(.71+.24*a),16.41-12.23*a,z+3.71+3.75*a,-76+57*a)
    end
    if z<10 and z> -10 and not onGlass(h,x,z) then
        cue(s,"denied")
        shoot(s,"water")
        return
    end
    if z<=-10.59 and h.stage==62 then
        keep(s,63)
        cue(s,"login")
        task="Roll past the pop-ups"
    end
    if near(s,-11,21.56,2.88) then
        hint=h.stage==60 and "E / A   Borrow a face" or "E / A   Check the price"
        if act then
            if h.stage==60 then
                h.faces={cursor=1,delay=0,order={3,5,1,2,4},at={}}
                pose(o.vCabinet,80,4,0)
                cue(s,"login")
                music(s,16)
            else note(s,"ONE FACE   No deposit.\nTerms subject to change of face.") end
            return
        end
    elseif near(s,8.12,22.07,2.64) then
        hint="E / A   Ask about singles"
        if act then note(s,"VENDOR   Two hot singles, sir?\nSOGGY   Cheese and onion, please.") return end
    elseif near(s,2.44,27.19,2.46) then
        hint="E / A   Marcel"
        if act then note(s,"MARCEL   Why does that building\nhave your face on it?") return end
    elseif h.stage<62 and near(s,0,11.66,2.67) then
        hint="E / A   Touch the mirror"
        if act then
            if h.stage==60 then note(s,"ADMISSION BY MASK ONLY\nTry the west stall.")
            else
                keep(s,62)
                cue(s,"filed")
                shoot(s,"flip")
            end
            return
        end
    elseif near(s,-2.34,-26.22,2.1) and x< -1.4 then
        hint="E / A   Archivist"
        if act then note(s,"ARCHIVIST   No food, no drink.\nNo deleting yourself this time.") return end
    elseif z< -25 and math.abs(x)<2.1 then
        hint="E / A   Read your history"
        if act then
            keep(s,64)
            archive(s,true)
            return
        end
    end
    text(s,nil,task,hint,"HP "..s.hearts..(s.bonus and "/6" or "/5").."   INCOGNITO",s.saved>0 and "CHECKPOINT" or nil)
end
local function fly(s,x,y,z,yaw,flap)
    local o,t=s.objects,s.time
    pose(o.arBook,x,y+.113*math.sin(t*3),z,0,yaw,4*math.sin(t*2))
    local a=11+flap*math.sin(t*7.31)
    pose(o.arWingL,-1.38,0,0,0,21,-a)
    pose(o.arWingR,1.38,0,0,0,-21,a)
end
local function shelves(s,dt)
    local h,o,t=s.night,s.objects,s.time
    local n=h.stage-64
    local shot=s.phase=="nightShot" and h.shot or ""
    if h.aisle~=h.stage and shot~="page" then room(s) end
    if h.link then h.tx,h.tz,h.tyaw=-s.x,s.z,-s.yaw end
    o.twin.active=n<3 or shot=="page"
    pose(o.twin,h.tx,.067+.092*math.abs(math.sin(h.stride)),h.tz,0,h.tyaw,3*math.sin(h.stride))
    o.doorSeal.active=n<3
    o.aisleWalls.active=n<3
    pose(o.aisleWalls,0,0,8-10*n)
    for j,p in ipairs(books) do
        local book=o["folio"..(j-1)]
        local seal=o["ticket"..(j-1)]
        book.active=j==n+1 and shot~="page"
        seal.active=book.active
        pose(book,p[1],0,p[2],0,6*math.sin(t*3))
        pose(seal,p[3],0,p[4],0,4*math.sin(t*4))
    end
    for j,b in ipairs(cases) do
        local stage=j==1 and 64 or j<=3 and 65 or 66
        local obj=o["arStack"..j]
        local lifted=h.stage>stage or h.stage==stage and h.open[j]
        local goal=lifted and 1 or 0
        local r=h.gap[j] or goal
        r=r+math.min(math.abs(goal-r),dt*1.74)*(goal>r and 1 or -1)
        h.gap[j]=r
        obj.active=r<1
        pose(obj,b[1]+(b[1]<0 and -1 or 1)*ease(r)*12.1,0,b[2])
    end
    for j,p in ipairs(calls) do
        local bell,pin=o["arBell"..j],o["arPin"..j]
        bell.active=(j<3 and h.stage==65 or j>=3 and h.stage==66) and shot~="page"
        pin.active=bell.active and not h.open[j+1]
        pose(bell,p[1],0,p[2])
        pose(pin,p[1],.076,p[2],0,t*63)
    end
    o.reader.active=false
    o.arLamp.active=n<3 and shot==""
    pose(o.arLamp,h.focus and h.tx or s.x,.051,h.focus and h.tz or s.z,0,0,0)
    o.arRug.active=shot=="file" or shot=="page"
    o.arBook.active=n==0 or shot=="page" or shot=="file"
    fly(s,-9,2.19,18,32,22)
    pose(o.arMotes,math.sin(t),.51*math.cos(t*.43),math.cos(t))
    for _,k in ipairs({"arLeft","arRight","arDrop","arSeal","arFeather","arParcel","arTear"}) do o[k].active=false end
end
local function unlatch(s,i)
    local h=s.night
    h.open[i]=true
    cue(s,"arRoll")
    cue(s,"arNote")
end
local function stacks(s,dt,act,cancel)
    local h,o=s.night,s.objects
    local n=h.stage-64
    if h.aisle~=h.stage then room(s) end
    if n==2 and (rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder")) then
        h.focus=not h.focus
        s.roll=0
        cue(s,"login")
    end
    local lastX,lastZ=h.tx,h.tz
    if h.focus then
        local x,z,yaw=s.x,s.z,s.yaw
        s.x,s.z,s.yaw=h.tx,h.tz,h.tyaw
        move(s,dt,false)
        h.tx,h.tz,h.tyaw=s.x,s.z,s.yaw
        stand(s,x,z)
        s.yaw=yaw
        pose(o.hero,x,.058,z,0,yaw)
    else move(s,dt,cancel) end
    local tx,tz=h.link and -s.x or h.tx,h.link and s.z or h.tz
    local d=math.sqrt((lastX-tx)^2+(lastZ-tz)^2)
    h.stride=d>.001 and h.stride+d*1.87 or 0
    shelves(s,dt)
    local task="Guide your double to the blue seal"
    local hint="E / A   Pin your double"
    local status="ROYAL ARCHIVES    "..n.." / 3"
    local p=books[n+1]
    if n==3 then
        task="Reach the forbidden catalogue"
        hint=""
        local a=ease((-s.z-11)/5)
        view(s,s.x*(.44+.41*a),15.95-10.95*a,s.z+8.2,-62+40*a)
        if s.z< -18 and math.abs(s.x)<2.31 then
            hint="E / A   VPN Catacombs"
            if act then
                keep(s,69)
                hub(s)
                shoot(s,"vpn")
                return
            end
        end
    else
        local there=(h.tx-p[1])^2+(h.tz-p[2])^2<1.71
        local ready=near(s,p[3],p[4],1.31)
        if there and not h.link then
            o.arSeal.active=true
            o.arSeal:getTransform().scale=Vec3(1.14,1.14,1.14)
            pose(o.arSeal,h.tx,.212,h.tz,-90,s.time*87)
        end
        local centre=math.max(14-10*n,math.min(18-10*n,(s.z+h.tz)*.5))
        view(s,0,18.36,centre+6.51,-70)
        if n==2 then
            status=h.focus and "BLUE    DOUBLE" or "PINK    SOGGY"
            hint="TAB / LB   Swap control"
            if not h.open[4] then
                task="Stand your double on the blue diamond"
                if (h.tx-9)^2+(h.tz+2)^2<1.35 then unlatch(s,4) end
            elseif not h.open[5] then
                task="Step on the pink diamond with Soggy"
                if near(s,-3,-7,1.22) then unlatch(s,5) end
            elseif not there then task="Leave your double on the blue book"
            elseif not ready then task="Bring Soggy to the pink seal"
            else hint="E / A   File the last page" task="Both seals lit" end
        elseif n==1 and not h.open[2] then
            task="Ring the brass bell to move the blue stack"
            hint="Look near the centre rail"
            if near(s,-2.4,9,1.66) then
                hint="E / A   Ring"
                if act then unlatch(s,2) end
            end
        elseif h.link then
            if n==0 and near(s,-9,18,1.79) then
                hint="E / A   Registrar"
                if act then note(s,"REGISTRAR   Blue holds the door.\nPink files the page.") return end
            elseif there then
                task="Leave the double here"
                if act then
                    h.link=false
                    if n==0 then unlatch(s,1) else cue(s,"login") end
                    act=false
                end
            elseif act then cue(s,"denied") end
        elseif n==1 and not h.open[3] then
            task="Ring the bell on the pink carpet"
            hint="Walk up to the brass bell"
            if near(s,-10,4,1.71) then
                hint="E / A   Ring"
                if act then unlatch(s,3) act=false end
            end
        else
            task="Stand on the pink seal"
            hint=ready and "E / A   File the page" or "E / A   Recall your double"
            if act and not ready then
                h.link=true
                cue(s,"login")
            end
        end
        if act and not h.link and there and ready and (n~=1 or h.open[3]) then
            h.page=n+1
            keep(s,h.stage+1)
            cue(s,"filed")
            shoot(s,"page")
            return
        end
    end
    text(s,nil,task,hint,status,s.saved>0 and "CHECKPOINT" or nil)
end
local function movie(s,dt,act)
    local o,h,t=s.objects,s.night,s.clock
    local skip="ENTER / A   Skip"
    if h.shot=="quay" then
        arrival(s,t,act,skip)
    elseif h.shot=="mask" then
        local a=ease(t/2.19)
        pose(o.hero,s.x,.062+.21*math.sin(a*math.pi),s.z,0,360*a)
        pose(o.arm1,-.297,1.49,0,-125*math.sin(a*math.pi))
        view(s,s.x+1.9*(1-a),1.63,s.z+4.1-.61*a,0,24*(1-a))
        text(s,"INCOGNITO","SOGGY   There. Practically invisible.",skip)
        if act or t>3.15 then play(s) end
    elseif h.shot=="flip" then
        local a=ease(t/3.3)
        view(s,7*(1-a),4+13*a,12-3*a,-15-43*a,31*(1-a),-12*math.sin(math.pi*a))
        text(s,nil,"SOGGY   See the blue under the gold?",skip)
        if act or t>=3.47 then play(s) end
    elseif h.shot=="water" then
        pose(o.hero,s.x,-3.62*ease(t/.69),s.z,0,s.yaw,t*117)
        o.shade.active=false
        text(s,nil,"SOGGY   That's the free trial.",skip)
        if act or t>1.24 then
            h.dark,h.dusk=false,0
            stand(s,0,11)
            o.shade.active=true
            play(s)
        end
    elseif h.shot=="words" then
        text(s,nil,h.words,"ENTER / A   Next")
        if act then play(s) end
    elseif h.shot=="file" then
        local u=ease(t/4.32)
        if t<4.32 then
            view(s,-.12-3.6*u,4.62+1.7*u,-11.67+32*u,2-12*u,-1-9*u,3-5*u)
            fly(s,-1.42-4.86*u,4.93-.82*u,-17.68+31.36*u,11,56)
            text(s,nil,nil,skip,"ROYAL ARCHIVES OF DELETED HISTORY")
            if not h.rustle then h.rustle=true cue(s,"arShush") end
        elseif t<7.89 then
            u=ease((t-4.32)/3.57)
            fly(s,-9,2.19,18,21-18*u,27)
            view(s,-7.26-1.39*u,2.38,24.38-.81*u,-2,17-13*u)
            text(s,nil,"REGISTRAR   Keep your voice down.\nBoth of you.",skip)
            if not h.told then h.told=true cue(s,"arCall") end
        elseif t<10.91 then
            pose(o.hero,-6,.058,20,0,-48)
            view(s,-7.6,1.59,22.32,-4,-33)
            text(s,nil,"SOGGY   There's only one of me.",skip)
        else
            u=ease((t-10.91)/3.51)
            view(s,5.23+.79*u,1.72+.53*u,23.48+.79*u,-6-7*u,-13+13*u)
            pose(o.twin,6,.063,20,0,9*math.sin(t*4))
            text(s,nil,"DOUBLE   There's only one of me.",skip)
            if not h.echoed then cue(s,"arNote") h.echoed=true end
        end
        if act or t>=14.46 then stand(s,-6,20) play(s) end
    elseif h.shot=="page" then
        local j=h.page
        local p=books[j]
        local x,z=p[3],p[4]
        local u=ease(t/2.54)
        local v=ease((t-2.54)/1.78)
        local lines={"HOW TO RETURN A PARCEL","HOW TO RETURN A PARCEL WITHOUT A RECEIPT","HOW TO RETURN A FRIEND"}
        o.arParcel.active=j<3
        pose(o.arParcel,x+1.73,3.38-2.67*u,z-.64,0,360*u)
        o.arFeather.active=t<3.76
        o.arFeather:getTransform().scale=Vec3(.53,.53,.53)
        o.arDrop:getTransform().scale=Vec3(.57,.57,.57)
        pose(o.arFeather,x+.72+.28*math.sin(t*9),1.16,z+.56,0,0,9*math.sin(t*16))
        o.arDrop.active=t<3.76
        pose(o.arDrop,x+.81,1.03,z+.37,21,0,0)
        o.arSeal.active=j==3 and t<3.76
        o.arSeal:getTransform().scale=Vec3(.52,.52,.52)
        o.arTear:getTransform().scale=Vec3(.57,.57,.57)
        pose(o.arSeal,x+1.15,2.11,z-.26,0,0,54*t)
        o.arTear.active=j==3 and t<3.76
        pose(o.arTear,x+1.15,2.11,z-.27,0,0,-61*t)
        o.arLeft.active=t<3.76
        o.arRight.active=t<3.76
        for i=-1,1,2 do
            pose(i<0 and o.arLeft or o.arRight,x+.92+i*(1.33+2.31*u),1.72+u*2.34,z-.52,17+t*64,0,i*t*65)
        end
        pose(o.hero,x,.058,z,0,31)
        pose(o.arm3,.297,1.49,0,-12*v)
        fly(s,x+2.89,2.34,z-1.61,-26,18)
        if t>3.76 and not h.read then h.read=true cue(s,j==3 and 'voice3' or 'arCall') end
        if t<3.76 then
            view(s,x+1.51,1.68+.61*u,z+7.61-.91*u,-2-4*u,0)
            text(s,nil,lines[j],skip,"SEARCH HISTORY    "..j.." / 3")
        elseif j<3 then
            view(s,x+1.96,2.53,z+4.12,-3,-9)
            text(s,nil,j==1 and "REGISTRAR   Two bells. Ring them in order." or "REGISTRAR   Your other half wants a turn.",skip)
        elseif t<7 then
            view(s,x+1.63,1.71,z+2.51,-3,33)
            text(s,nil,"SOGGY   I didn't type that.",skip)
        else
            pose(o.twin,h.tx,.071,h.tz,0,0)
            view(s,h.tx-.72,1.62,h.tz+3.42-.113*(t-7),-5,-14)
            text(s,nil,"DOUBLE   I did.",skip)
        end
        if act or t>=(j==3 and 10.39 or 6.94) then
            stand(s,x,z)
            room(s)
            play(s)
        end
    elseif h.stage>=69 then
        Post.film(s,act,skip)
    elseif h.stage==68 then Feed.film(s,act,skip) end
end
function N.update(s,dt,act,cancel)
    local h=s.night
    if h.stage<64 then canal(s)
    elseif h.stage<68 and s.phase=="nightShot" then shelves(s,dt)
    elseif h.stage>=73 then Post.frost(s)
    elseif h.stage>=69 then circuits(s) end
    if s.phase=="nightShot" then movie(s,dt,act) return end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or (not h.faces and not h.post and rm.input.wasKeyPressed("Backspace")) then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    s.saved=math.max(0,s.saved-dt)
    dt=math.min(dt,.075)
    if h.post then Post.update(s,dt,act,cancel)
    elseif h.faces then cabinet(s,dt,act,cancel)
    elseif h.stage<64 then market(s,dt,act,cancel)
    elseif h.stage<68 then stacks(s,dt,act,cancel)
    elseif h.stage==68 then Feed.update(s,dt,act,cancel)
    elseif h.stage<=72 then service(s,dt,act,cancel)
    else ice(s,dt,act) end
end
return N