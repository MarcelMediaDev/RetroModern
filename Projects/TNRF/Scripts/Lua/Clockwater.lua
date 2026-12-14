-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Clockwater.lua
--  Description: The two banks, toll mechanism and Kingfisher crossing.
-- =====================================================================================================================

local C={}
local pose,view,text,phase,checkpoint,move,enter,music,startBoss
function C.bind(p,v,t,f,c,m,e,b,g)
    pose,view,text,phase,checkpoint,move,enter,music,startBoss=p,v,t,f,c,m,e,b,g
end
local function clamp(v,a,b) return math.max(a,math.min(b,v)) end
local function ease(t)
    t=clamp(t,0,1)
    return t*t*(3-2*t)
end
local function height(z)
    return ease((math.abs(z)-58)/17)*6
end
local function cue(s,name)
    rm.audio.play(s.objects[name])
end
local function near(s,x,z,r)
    return (s.x-x)^2+(s.z-z)^2<r*r
end
local function standing(s,x,z,yaw)
    local o=s.objects
    s.x,s.z,s.yaw=x,z,yaw or 180
    s.walk,s.roll,s.stun,s.wave,s.swing=0,0,0,0,0
    pose(o.hero,x,height(z)+.065,z,0,s.yaw)
    pose(o.shade,x,height(z)+.079,z)
    pose(o.leg1,-.121,.957,0)
    pose(o.leg3,.121,.957,0)
    pose(o.arm1,-.297,1.49,0)
    pose(o.arm3,.297,1.49,0)
end
local function keep(s,n)
    s.vale.stage=n
    checkpoint(s,n,false)
end
local function resume(s)
    phase(s,"downs")
end
local function line(s,cast,words)
    local v=s.vale
    v.cast,v.words,v.page=cast,words,1
    cue(s,cast=="EDIE" and "voice2" or "voice6")
    phase(s,"quay")
end
local function shot(s,name)
    s.vale.shot=name
    phase(s,"reachShot")
end
local function yawTo(x,z,u,w)
    return math.deg(math.atan(x-u,z-w))
end
local function travel(s,dt)
    local v=s.vale
    local turn=0
    if rm.input.isKeyDown("J") or rm.input.isGamepadDown("LeftShoulder") then turn=turn+1 end
    if rm.input.isKeyDown("L") or rm.input.isGamepadDown("RightShoulder") then turn=turn-1 end
    local mx,my=rm.input.mouseDelta()
    local rx,ry=rm.input.rightStick()
    v.target=(v.target or v.pan)-.16*mx+turn*120*dt-(math.abs(rx)>.16 and rx*145*dt or 0)
    v.pitch=clamp((v.pitch or 0)+my*.14+(math.abs(ry)>.16 and ry*70*dt or 0),-12,25)
    if rm.input.wasKeyPressed("Tab") or rm.input.wasKeyPressed("C") or rm.input.wasGamepadPressed("North") then
        v.target,v.pitch=0,0
    end
    v.pan=v.pan+((v.target-v.pan+180)%360-180)*(1-math.exp(-dt*22))
    local a=math.rad(v.pan)
    local distance=7.24
    local x=s.x+math.sin(a)*distance
    local z=s.z+math.cos(a)*distance
    local y=height(s.z)+3.73
    if s.z>0 then
        local col=math.abs(s.x)>8.7 and s.z<64
        if col and z>60 then
            local f=clamp((60.5-s.z)/math.max(.01,z-s.z),.37,1)
            x=s.x+(x-s.x)*f
            z=s.z+(z-s.z)*f
            y=height(s.z)+2.6+1.13*f
        end
        if col and z>60 then y=y+1.65 end
        s.objects.cottages1.active=not(col and s.x<0 and z>60)
        s.objects.cottages3.active=not(col and s.x>0 and z>60)
    end
    y=y+v.pitch*.13
    local range=math.sqrt((s.x-x)^2+(s.z-z)^2)
    local pitch=-math.deg(math.atan(y-height(s.z)-1.36,range))
    view(s,x,y,z,pitch,v.pan)
end
function C.bounds(s,x,z)
    local v=s.vale
    if v.stage<44 then
        if math.abs(x)>29.1 or z>79.2 then return false end
        if math.abs(x)>9 and z>57.59 then return false end
        if z<52.55 and (math.abs(x)>2.13 or z<44.52) then return false end
        if (x-2.09)^2+(z-53.8)^2<.44 or (x+4)^2+(z-59)^2<.44 then return false end
        if math.abs(x+24)<1.02 and z<53.54 or math.abs(x-23)<1.02 and z<53.54 then return false end
        return true
    end
    if z> -51.2 and (math.abs(x)>2.15 or z> -44.51) then return false end
    if z< -57.57 and math.abs(x)>4.58 then return false end
    if (x-2.45)^2+(z+73.86)^2<.5 then return false end
    if math.abs(x)>27.2 then return false end
    return z> -75
end
local chimes={0,-6,-6,0,6,6,0,0}
local function setupBoat(s)
    local v,o=s.vale,s.objects
    v.x,v.z,v.speed,v.rings,v.rung,v.crash,v.lean=0,42,0,0,0,0,0
    if v.stage==44 then v.z=-42 end
    pose(o.boat,0,0,v.z)
    for i,x in ipairs(chimes) do
        local z=45-10*i
        local buoy=o["buoy"..(i-1)]
        buoy.active=v.stage<44
        pose(buoy,x,0,z)
        pose(o["boom"..(i-1)],x<0 and 0 or x>0 and 0 or (i%2==1 and 7 or -7),0,z-2)
    end
end
local function scenery(s,t)
    local o,v=s.objects,s.vale
    o.wake.active=s.phase=="river"
    local lit=v.stage==43 or v.stage==44
    local west=v.stage==41 or lit
    local east=v.stage==42 or lit
    pose(o.blades,-24,9.85,51.73,0,0,west and t*30 or -11)
    pose(o.ratchetWheel,-19.25,2.87,47,0,90,lit and t*48 or 0)
    pose(o.ringCog,west and 23 or -24,1.41,53.29,0,0,t*42)
    o.ringCog.active=not lit
    pose(o.armCog,-24,1.42,53.19,0,0,-v.left*90)
    pose(o.eastCog,23,1.42,53.19,0,0,-v.right*90)
    pose(o.current,0,.018*math.sin(t),2.74*math.sin(t*.37))
    pose(o.flight,18*math.sin(t*.21),9+1.7*math.sin(t*1.65),33*math.cos(t*.21),0,-t*12)
    pose(o.returnGlow,math.sin(t*.91),.54*math.sin(t),0)
    pose(o.pilot,2.09,.03,53.8,0,-21+7*math.sin(t*2))
    pose(o.post,-4,.123,59,0,23+6*math.sin(t*2))
    pose(o.lockman,2.45,6,-73.86,0,-22)
    pose(o.bankToll,0,6,-76.37)
    if s.phase~="river" then pose(o.boat,v.x,.061*math.sin(t*3),v.z,0,0,1.8*math.sin(t*2)) end
end
function C.clear(s)
    s.objects.reach.active=false
    if s.vale then rm.audio.stop(s.objects.horn) end
    s.vale=nil
end
function C.start(s,code)
    local o=s.objects
    for _,key in ipairs({"sky","friend","tool0","foe","zone0","pulse","stars","warning"}) do o[key].active=false end
    o.reach.active=true
    o.hero.active=true
    o.shade.active=true
    o.cottages1.active=true
    o.cottages3.active=true
    o.skyLight:setProperty("Light","intensity",2.75)
    rm.scene.setFog(Vec3(.28,.408,.54),31,203)
    s.vale={stage=code,pan=0,left=(code==41 or code>=43) and 1 or 3,right=code>=42 and 3 or 0}
    local v=s.vale
    setupBoat(s)
    scenery(s,0)
    standing(s,0,code==40 and 76 or code==44 and -46 or 56)
    if code==40 then
        shot(s,"reach")
    else resume(s) end
    music(s,12)
end
local function aim(s,west)
    local v=s.vale
    if west then v.left=(v.left+1)%4 else v.right=(v.right+1)%4 end
    cue(s,"ratchet")
    local hit=west and v.left==1 or not west and v.right==3
    if hit then
        local both=v.stage~=40
        keep(s,both and 43 or west and 41 or 42)
        cue(s,west and "westChime" or "eastChime")
        shot(s,both and "ready" or west and "mill" or "clock")
    end
end
local function explore(s,dt,act,cancel)
    local o,v=s.objects,s.vale
    s.saved=math.max(0,s.saved-dt)
    move(s,dt,cancel)
    travel(s,dt)
    local task="Find the river pilot"
    local hint="Mouse   Look    C   Centre"
    if v.stage==40 and s.z<60 then task="Windmill west   Clock tower east" end
    if v.stage==41 then task="Clock tower   East" end
    if v.stage==42 then task="Windmill   West" end
    if v.stage==43 then task="Board the ferry at the middle pier" end
    if v.stage==44 then task="Follow the road to the pass" end
    if near(s,2.09,53.8,2.96) then
        hint="E / A   River pilot"
        if act then
            if v.stage==43 then line(s,"PILOT",{"Give her a little left and right.\nRing five buoys. She knows the rest."})
            else line(s,"PILOT",{"I had a passenger just like you.\nHe walked straight into the river.",
                "Kept saying there was a pavement.\nFunny thing is, I remember one.",
                "You want across? Turn the hands\non the two towers towards each other."}) end
            return
        end
    elseif near(s,-4,59,2.53) then
        hint="E / A   Post runner"
        if act then
            line(s,"EDIE",{"Letter for Marcel.\nOh. You're actually here.",
                "The envelope's soaking wet.\nIt says 'Top deck. Hurry.'",
                "One other thing. It was posted\nthree days from now."}) return
        end
    elseif near(s,-24,52.64,2.76) or near(s,23,52.64,2.76) then
        local west=s.x<0
        local ok=west and v.stage==41 or not west and v.stage==42 or v.stage>=43
        local hands={"UP","RIGHT","DOWN","LEFT"}
        hint=ok and "Wound" or "E / A   Turn    "..hands[(west and v.left or v.right)+1]
        task=ok and task or "The hands face each other"
        if act and not ok then aim(s,west) return end
    elseif s.z<49 and s.z>0 then
        hint=v.stage==43 and "E / A   Cast off" or "E / A   Examine the chain"
        if act then
            if v.stage<43 then line(s,"THE FERRY",{"Both hands must face the water.\nThe pilot knows how to set them."})
            else
                setupBoat(s)
                standing(s,0,42,180)
                shot(s,"course")
            end
            return
        end
    elseif v.stage==44 and s.z< -71 then
        hint="E / A   Look through the pass"
        if act then shot(s,"pass") return end
    end
    text(s,nil,task,hint,"CLOCKWATER",s.saved>0 and "CHECKPOINT" or nil)
end

local function helm(s,dt)
    local o,v=s.objects,s.vale
    local dir=rm.input.leftStick()
    if math.abs(dir)<.14 then dir=0 end
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then dir=-1 end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then dir=1 end
    v.crash=math.max(0,v.crash-dt)
    v.speed=v.speed+(dir*7.8-v.speed)*(1-math.exp(-6*dt))
    v.x=clamp(v.x+v.speed*dt,-10.8,10.8)
    v.z=v.z-dt*4.6
    v.lean=v.lean+(dir*9-v.lean)*(1-math.exp(-dt*7))
    local y=.082*math.sin(s.clock*5)+.14*v.crash*math.sin(s.clock*27)
    pose(o.boat,v.x,y,v.z,0,v.lean,-v.lean)
    pose(o.wake,v.x,.048*math.sin(s.clock*12),v.z+.36*math.sin(s.clock*17),0,v.lean)
    pose(o.hero,v.x,y+.064,v.z,0,180+v.lean,-v.lean)
    pose(o.shade,v.x,y+.049,v.z,0,v.lean)
    pose(o.arm1,-.297,1.49,0,-14,0,-19+v.lean)
    pose(o.arm3,.297,1.49,0,-14,0,19+v.lean)
    local nextGate=v.rung+1
    if nextGate<=8 and v.z<=45-10*nextGate then
        v.rung=nextGate
        if math.abs(v.x-chimes[nextGate])<2.5 then
            v.rings=v.rings+1
            o["buoy"..(nextGate-1)].active=false
            cue(s,nextGate%2==1 and "westChime" or "eastChime")
        else
            s:sound("click")
        end
    end
    if v.rung>0 and v.z<43-v.rung*10 and v.last~=v.rung then
        v.last=v.rung
        local p=o["boom"..(v.rung-1)]:getTransform().position
        if math.abs(v.x-p.x)<2.29 then
            s:sound("thunder")
            v.speed=v.x>0 and -9 or 9
            v.crash=.83
        end
    end
    view(s,v.x*.84,4.42+.09*v.crash*math.sin(s.clock*61),v.z+8.7,-17,-v.lean*.24,v.lean*.137)
    text(s,nil,v.rings>=5 and "The far bell answers!" or "Sail through five bells","A / D    Steer","KINGFISHER    "..v.rings.." / 8")
    if v.z<= -42 then
        if v.rings<5 then
            setupBoat(s)
            standing(s,0,46)
            line(s,"PILOT",{"She turned round on her own, eh?\nFive bells. The tide'll do the rest."})
        else
            keep(s,44)
            v.pan=0
            v.x,v.z=0,-42
            standing(s,0,-46)
            cue(s,"heartTune")
            shot(s,"landing")
        end
    end
end
local function movie(s,act)
    local o,v,t=s.objects,s.vale,s.clock
    local hint="ENTER / A   Skip"
    if v.shot=="reach" then
        local a=ease(t/6.2)
        view(s,-8+8*a,9+13*math.sin(a*math.pi)+1.32*a,32+51*a,-12-22*math.sin(a*math.pi)-7*a,-14*(1-a))
        text(s,"CLOCKWATER",t>3 and "On the far bank, a bus horn." or nil,hint)
        if t>=2.75 and not v.called then
            cue(s,"horn")
            v.called=true
        end
        if act or t>=6.2 then resume(s) end
    elseif v.shot=="course" then
        local a=ease(t/3.66)
        view(s,4*(1-a),11-6.56*a,26+24.7*a,-16,-4*(1-a))
        text(s,nil,"Steer through five of eight bells.\nKeep clear of floating timber.",hint)
        if act or t>=3.66 then
            phase(s,"river")
            v.last=0
            s:sound("rush")
        end
    elseif v.shot=="landing" then
        local a=ease(t/3.77)
        view(s,4*(1-a),1.12+3*a,-38,-1+5*math.sin(a*math.pi)-16*a,28*(1-a))
        text(s,"THE FAR BANK","A voice carries over the ridge.",hint)
        if act or t>=3.77 then resume(s) end
    elseif v.shot=="pass" then
        local a=ease(t/3.1)
        view(s,1.33*(1-a),7.27+3.94*a,-69-5*a,6-18*a,9*(1-a))
        if t>=2.35 then
            if not v.wharf then
                v.wharf=true
                o.reach.active=false
                o.zone1.active=true
                o.foe.active=true
                o.enemy0.active=true
                o.raft.active=true
                pose(o.raft,0,-.34,0)
                pose(o.foe,0,.05,-8.12)
                o.hero.active=false
                o.shade.active=false
                rm.scene.setFog(Vec3(.052,.124,.146),7,47)
                music(s,nil)
                cue(s,"horn")
            end
            o.friend.active=true
            o.guest0.active=false
            o.guest1.active=true
            local jump=math.max(0,math.sin((t-3.41)*7))
            pose(o.friend,6.73,3.34+.38*jump,-4.62,5*jump,-49+9*jump,4*jump)
            if t<4.1 then
                local u=ease((t-2.35)/1.75)
                view(s,7-3*u,10.7-2.3*u,10.6-4*u,-26,21-12*u,-4*(1-u))
            elseif t<6.1 then
                local u=ease((t-4.1)/2)
                view(s,3.16+.77*u,4.63+.27*u,-1.18-.82*u,-3-4*u,-46)
            else
                local u=ease((t-6.1)/1.3)
                view(s,0,1.97-u*.96,-2.72-1.76*u,-11+8*u)
            end
            text(s,nil,t>=3.5 and t<6.1 and "JOSH PB   Top deck! Over here!" or nil,hint)
        else text(s,nil,nil,hint) end
        if act or t>=7.4 then
            enter(s,0,true,true)
            o.friend.active=false
            checkpoint(s,0,true)
            startBoss(s)
        end
    elseif v.shot=="ready" then
        local a=ease(t/3.45)
        view(s,-14+13*a,3.16+2.9*a,49+2*a,-8-19*a,-41*(1-a))
        text(s,nil,"The ferry chain slips free.",hint)
        if act or t>=3.45 then resume(s) end
    else
        local left=v.shot=="mill"
        local a=ease(t/2.52)
        view(s,left and -17 or 16,5.15+a*3,62,21-11*a,left and 33 or -33)
        o.cottages1.active=false
        o.cottages3.active=false
        text(s,nil,left and "The sails catch the breeze." or "The tower strikes the hour.",hint)
        if act or t>=2.52 then o.cottages1.active=true o.cottages3.active=true resume(s) end
    end
end
function C.update(s,dt,act,cancel)
    local o,v=s.objects,s.vale
    scenery(s,s.time)
    if s.phase=="reachShot" then movie(s,act) return end
    if s.phase=="quay" then
        if v.cast=="EDIE" then view(s,-2.33,1.82,62.12,-6,29)
        elseif v.cast=="PILOT" then view(s,-.36,1.84,57.14,-7,-34)
        else view(s,4,2.71,49,-15,25) end
        text(s,nil,v.cast.."\n"..v.words[v.page],"ENTER / A   Next")
        if act or cancel then
            v.page=v.page+1
            if cancel or v.page>#v.words then resume(s)
            else cue(s,v.cast=="EDIE" and "voice2" or "voice6") end
        end
        return
    end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    if s.phase=="river" then helm(s,math.min(.075,dt)) else explore(s,math.min(.075,dt),act,cancel) end
end
function C.ground(s) return height(s.z)+.039 end
return C
