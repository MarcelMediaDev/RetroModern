-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/LowWater.lua
--  Description: The flooded estate and the night shift below the supermarket.
-- =====================================================================================================================

local Cut=require("LanternCut")
local W={}
local pose,view,text,phase,checkpoint,move,enter,music
function W.bind(p,v,t,f,c,m,e,b)
    pose,view,text,phase,checkpoint,move,enter,music=p,v,t,f,c,m,e,b
end
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r)
    return (s.x-x)^2+(s.z-z)^2<(r or 2.25)^2
end
local function on(x,z,a,b,u,v)
    return math.abs(x-a)<=u and math.abs(z-b)<=v
end
local function cue(s,k)
    rm.audio.play(s.objects[k])
end
local function save(s,stage)
    local h=s.water
    h.stage=stage
    checkpoint(s,10+stage+(h.cat and 20 or 0),false)
end
local function say(s,who,lines)
    local h=s.water
    h.who,h.lines,h.page=who,lines,1
    cue(s,who=="JOSH PB" and "voice1" or "voice6")
    phase(s,"waterLine")
end
local function film(s,id)
    s.water.shot=id
    phase(s,"waterFilm")
end
local function dry(s)
    phase(s,"water")
    s.objects.bar0.active=false
    s.objects.bar1.active=false
end
function W.clear(s)
    local o=s.objects
    for _,k in ipairs({"rent","mere","sight","shopFloor","works","uWell"}) do o[k].active=false end
    rm.audio.stop(o.uDrop)
    o.vTide.active=false
    o.vCourt.active=false
    s.surge=nil
    s.hasLease=nil
    s.water=nil
end
local function spot(s,x,z)
    local o=s.objects
    s.x,s.z,s.yaw=x,z,180
    s.walk,s.roll,s.swing,s.cool,s.stun,s.wave,s.inv=0,0,0,0,0,0,0
    pose(o.hero,x,.05,z,0,180)
    pose(o.shade,x,.041,z)
    pose(o.arm1,-.297,1.49,0)
    pose(o.arm3,.297,1.49,0)
    pose(o.leg1,-.121,.957,0)
    pose(o.leg3,.121,.957,0)
end
local function mapMode(s,value)
    local h=s.water
    h.map=value
    if value then rm.scene.clearFog()
    elseif h.room==1 then rm.scene.setFog(Vec3(.086,.178,.216),9,48)
    elseif h.room==2 then rm.scene.setFog(Vec3(.028,.049,.092),8,43)
    else rm.scene.setFog(Vec3(.128,.062,.035),9,39) end
end
local function where(s,room,x,z)
    local o,h=s.objects,s.water
    h.room=room
    o.mere.active=room==1
    o.shopFloor.active=room==2
    o.works.active=room==3
    music(s,8+room)
    o.sight.active=false
    spot(s,x,z)
    mapMode(s,false)
    dry(s)
end
local function updateTown(s)
    local h,o=s.water,s.objects
    local a=h.level
    for j=0,3 do
        local z=j<2 and 8 or -4
        local x=j%2==0 and -6 or 6
        local obstruction=not h.map and s.z<z+1 and s.z>z-10 and math.abs(s.x-x)<5.5
        o["loft"..j].active=not obstruction
    end
    pose(o.tide,0,-1.87+1.61*a,0)
    pose(o.high,0,-2.34*(1-a),0)
    pose(o.low,0,-1.44*a,0)
    pose(o.weather,math.sin(s.time*.57)*.73,math.cos(s.time*.95)*.3,0)
    pose(o.sluice,0,6*h.open,-19.7)
    pose(o.keeper,-13.3,.04,12.9,0,31+math.sin(s.time*2)*7)
    pose(o.kit,-11.74,0,12.92)
    o.kit.active=h.stage==0
    local crateY=-.09+.061*math.sin(s.time*3)
    pose(o.crate,21.85,crateY,2)
    if h.cat and not h.rescue then
        pose(o.cat,-12.4,0,13.61,0,23+12*math.sin(s.time*3))
    else pose(o.cat,21.85,crateY,2,0,-52+11*math.sin(s.time*3)) end
    for j=0,2 do
        pose(o["float"..j],-1.48,1.98+.31*a+.06*math.sin(s.time*4),14-12*j)
    end
    for j=0,1 do
        local lit=h.stage==4 or h.stage==j+2
        local swing=lit and 12*math.sin(s.time*4) or 0
        pose(o["bell"..j],j*24-12,3.05,-11.35,0,0,swing)
    end
end
function W.start(s,code)
    local o=s.objects
    local pumps
    if code>=220 then
        pumps=code%10
        code=code>=230 and 36 or 16
    end
    local proofs=3
    if code>=200 then
        proofs=code%10
        code=code>=210 and 35 or 15
    end
    local stage=code%10
    local cat=code>=30
    s.water={pumps=pumps,proofs=proofs,stage=stage,cat=cat,level=0,open=stage>=4 and 1 or 0}
    if cat then s.bonus=true s.hearts=6 end
    for _,k in ipairs({"friend","gate","raft","warning","foe","zone1","body0","pulse"}) do o[k].active=false end
    for j=0,2 do o["pad"..j].active=false end
    o.body1.active=true
    o.tool1.active=stage>0
    o.cat:getTransform().scale=Vec3(.69,.69,.69)
    o.hero.active=true
    o.shade.active=true
    o.skyLight:setProperty("Light","intensity",2.28)
    where(s,1,0,15)
    updateTown(s)
    if stage==0 then s.saved=0 film(s,"town") end
    if stage>=5 then W.resume(s) end
end
-- Solid surfaces are the actual landings and their current connections.
local function street(h,x,z)
    for j=-1,1 do
        local a=j*12
        if on(x,z,a,14,2.77,2.77) or on(x,z,a,2,2.77,2.77) or on(x,z,a,-10,2.77,2.77) then
            if j==0 and on(x,z,-1.48,2+12*math.floor((z+4)/12),.71,.76) then return false end
            if j~=0 and on(x,z,a,-11.34,.94,.76) then return false end
            if j==-1 and z<13.66 and z>11 and (h.stage==0 and x< -11.1 or x< -12.7) then return false end
            if on(x,z,a+2.57,2+12*math.floor((z+4)/12)-2.58,.44,.44) then return false end
            return true
        end
        if on(x,z,0,2+a,14.6,1.51) then return true end
    end
    if on(x,z,18,2,2.91,1.46) or on(x,z,15,2,.5,1.46) then return true end
    if on(x,z,0,-16,1.73,h.stage>=4 and 3.81 or 2.68) or on(x,z,0,-13,1.7,1) then return true end
    if on(x,z,-12,8,1.55,3.5) or on(x,z,12,-4,1.55,3.5) then return true end
    if h.level<.08 then return on(x,z,0,8,1.61,3.5) or on(x,z,-12,-4,1.61,3.5) end
    return on(x,z,12,8,1.61,3.5) or on(x,z,0,-4,1.61,3.5)
end
local function target(s,x,z,label,task,close)
    local o=s.objects
    o.sight.active=not close
    if not close then
        pose(o.sight,x,.09+.07*math.sin(s.time*3),z,0,s.time*94)
    end
    local hint=close and "E / A   "..close or label
    if not close then
        local dx,dz=x-s.x,z-s.z
        if math.abs(dx)>6 or math.abs(dz)>6 then
            local dir=math.abs(dx)>math.abs(dz) and (dx>0 and "EAST" or "WEST") or (dz>0 and "SOUTH" or "NORTH")
            hint=label.."   "..dir
        end
    end
    if not close and s.water.room==1 then hint=hint.."    TAB / LB   Map" end
    text(s,nil,task,hint,"JOSH PB   "..s.hearts.." HP",s.saved>0 and "CHECKPOINT" or nil)
end
local function town(s,act)
    local h,o=s.water,s.objects
    local x,z,goal,task=-12,14,"Returns desk","Find the ferryman"
    if h.stage>0 then
        local west=h.stage==2 or h.stage==4
        local east=h.stage==3 or h.stage==4
        x,z,goal,task=-12,-10,"West bell","Ring both bells   "..(h.stage==1 and "0/2" or "1/2")
        if west or (h.level>.5 and not east) then x,goal=12,"East bell" end
        if h.stage==4 then x,z,goal,task=0,-19,"Night entrance","The shutters are open" end
        if not west and z<0 and x<0 and h.level>.5 then x,z,goal=0,2,"Lower the tide" end
        if not east and x>0 and h.level<.5 and s.z>5 then x,z,goal=0,14,"Raise the tide" end
    end
    local prompt=nil
    if near(s,-12,13) then
        prompt=h.stage==0 and "Take scanner" or "Ask for directions"
        if act then
            if h.stage==0 then
                o.tool1.active=true
                save(s,1)
                cue(s,"sfx2")
                say(s,"FERRYMAN",{"The last bus? Aye, that's mine.\nI drive it when the tide's out.",
                    "Take the scanner. The two bells\nopen the shop on the north quay.",
                    "Blue boards at low tide. Gold at high.\nScan a wheel to change the water."})
            else
                say(s,"FERRYMAN",{h.cat and "Tuppence! You found her.\nShe's been on that box since Tuesday." or
                    "If you see my cat out east,\nask if she'd like to come in."})
            end
            return
        end
    elseif near(s,20.8,2,1.97) and not h.cat then
        prompt="Rescue Tuppence"
        if act then
            h.cat=true
            o.tool1.active=false
            h.rescue=true
            spot(s,20.12,2)
            pose(o.hero,20.12,.039,2,0,90)
            s.bonus=true
            s.hearts=6
            save(s,h.stage)
            cue(s,"heartTune")
            say(s,"JOSH PB",{"She's put a little paw in my hand.\nRight. You're coming with me.","TUPPENCE   +1 heart for this chapter."})
            return
        end
    elseif near(s,0,-19.4,2.15) then
        prompt=h.stage>=4 and "Launch rescue boat" or "Read shutter"
        if act then
            if h.stage>=4 then Cut.start(s) else say(s,"OPENING HOURS",{"From second bell until the water\nreaches the biscuits."}) end
            return
        end
    else
        for j=0,2 do
            if near(s,-1.48,14-12*j,2.21) then
                prompt=h.stage==0 and "Read label" or (h.level<.5 and "Raise water" or "Drain water")
                if act then
                    if h.stage==0 then say(s,"MAINTENANCE",{"Scanner missing. Try the returns\ndesk at the west end of this pier."})
                    else
                        h.to=1-h.level
                        h.wheel=14-12*j
                        cue(s,"waterfall")
                        film(s,"tide")
                    end
                    return
                end
            end
        end
        for j=0,1 do
            if near(s,-12+24*j,-11,2.61) then
                local done=h.stage==4 or h.stage==2+j
                prompt=done and "Read inscription" or "Scan bell"
                if act then
                    if h.stage==0 then say(s,"NIGHT BELL",{"Return the scanner to the ferryman\nafter closing."})
                    elseif done then say(s,"IN MEMORY",{"For those who stayed\nwhen the river moved in."})
                    elseif (h.level>.5)~=(j==1) then
                        say(s,"TIDE GAUGE",{j==1 and "East bell floats on high water.\nUse the wheel on the middle pier." or "West bell needs low water.\nDrain it at the middle pier."})
                    else
                        h.bell=j
                        save(s,h.stage==1 and j+2 or 4)
                        cue(s,j==0 and "westChime" or "eastChime")
                        film(s,"bell")
                    end
                    return
                end
            end
        end
    end
    target(s,x,z,goal,task,prompt)

end

local belt={{-12,-1},{-6,-1},{-6,-12},{6,-12},{6,-1},{12,-1},{12,-3.1}}
local required={0,1,2,1}
local headings={"NORTH","EAST","SOUTH","WEST"}
local function cell(k)
    return (k-1)%3*5-5,5-math.floor((k-1)/3)*5
end
local function ports(h,k)
    local a=h.pipe[k]
    return a,(a+((k==5 or k==7) and 2 or 1))%4
end
local function pressure(h)
    h.wet={}
    h.endCell=2
    h.connected=false
    local k,entry=2,2
    while k>0 and k<10 and not h.wet[k] do
        h.endCell=k
        local a,b=ports(h,k)
        if entry~=a and entry~=b then break end
        h.wet[k]=true
        local exit=entry==a and b or a
        if exit==0 and k==8 then h.connected=true break end
        if (exit==1 and k%3==0) or (exit==3 and k%3==1) then break end
        if exit==0 then k=k+3 elseif exit==1 then k=k+1 elseif exit==2 then k=k-3 else k=k-1 end
        entry=(exit+2)%4
    end
end
function W.floor(h,x,z)
    if h.room==2 then
        if on(math.abs(x),z,9,8,.98,.62) or on(x,z,3,-3,.98,.62) then return false end
        if math.abs(x)>13.33 or z< -13.12 or z>15.8 then return false end
        for j=0,3 do
            local a=-9+j*6
            if on(x,z,a,4.5,1.61,3.48) or on(x,z,a,-6.5,1.61,3.48) then return false end
        end
        local u=math.abs(x)
        if on(u,z,5,12,1.6,2.37) or on(u,z,10,12,1.6,2.37) then return false end
        if on(x,z,0,10,.91,.78) or on(x,z,12.25,-3.1,1.74,.67) then return false end
        return true
    end
    if math.abs(x)>7.1 or z>11.8 or z< -32.85 then return false end
    if h.stage<8 and z< -7.4 then return false end
    if math.abs(z+9)<1 and math.abs(x)>1.64 then return false end
    for k=0,2 do
        local sign=k==1 and -1 or 1
        if math.abs(z+14+7*k)<1.13 and x*sign> -3 then return false end
    end
    return true
end
-- Each stamp is punched into a different side. Keep the art's face order
-- and the ledger clues together. The route survives a trip to the library.
local displays={
    {-9,7.69,"Moon tea","Moon tea   Two stars under a moon",2,
        "MABEL   Tea was on the house.\nHe put it on the rent instead."},
    {3,-3.31,"Biscuits","Crumpet   One more paw than stars",1,
        "LEN   Dog biscuits. Charged as\na second occupant."},
    {9,7.69,"House tin","House number = stars plus paws",3,
        "JOSH PB   Number five. Mine.\nHe's charging me for the flood."}
}
local function closeTin(s)
    local o,h=s.objects,s.water
    o.sDesk.active=false
    h.inspect=nil
    o.sBeam.active=false
    o.hero.active=true
    o.shade.active=true
    for j,p in ipairs(displays) do
        pose(o["sTin"..j],p[1],1.24,p[2]+.41,0,j<=h.proofs and p[5]*90 or 0)
    end
end
local function inspect(s,dt,act,cancel)
    local o,h=s.objects,s.water
    local f=h.inspect
    local p=displays[f.index]
    f.age=f.age+dt
    local a=ease(f.age/.48)
    local x,z=p[1],p[2]+.59
    o.sight.active=false
    o.hero.active=false
    o.shade.active=false
    o.sDesk.active=true
    pose(o.sDesk,x,8.24,z)
    pose(o.sDial,0,0,0,0,0,f.age*9)
    view(s,x+.48*(1-a),8.39+.52*(1-a),z+3.45+.72*(1-a),-4-6*(1-a),8*(1-a))
    if cancel and not f.paid then closeTin(s) view(s,s.x*.94,9.7,s.z+6.5,-50) return end
    local hint="A D / D-PAD  Turn   E / A  Scan   ESC / B  Back"
    local clue=p[4]
    f.delay=math.max(0,f.delay-dt)
    if f.paid then
        clue=p[6]
        hint="E / A   Continue"
        if (act or cancel) and f.delay==0 then
            closeTin(s)
            view(s,s.x*.94,9.7,s.z+6.5,-50)
            if h.proofs==3 then
                say(s,"LEN",{"That's his signature on all three.\nI've unlocked the trolley.",
                    "Steer it into the lift shutter.\nScan the arrows. TAB / LB for a map."})
            end
            return
        end
    elseif f.scan then
        f.scan=f.scan+dt
        o.sBeam.active=true
        pose(o.sBeam,x,8.84-1.13*ease(f.scan/.51),z+.695)
        if f.scan>=.56 then
            f.scan=nil
            o.sBeam.active=false
            if f.face%4==p[5] then
                f.paid=true
                f.delay=.25
                h.proofs=f.index
                checkpoint(s,h.proofs==3 and (h.cat and 35 or 15) or (h.cat and 210 or 200)+f.index,false)
                cue(s,"sProof")
            else
                cue(s,"sWrong")
                f.wrong=1.32
            end
        end
    elseif f.delay==0 then
        local dir=0
        if rm.input.wasKeyPressed("A") or rm.input.wasKeyPressed("Left") or rm.input.wasGamepadPressed("DpadLeft") then dir=-1 end
        if rm.input.wasKeyPressed("D") or rm.input.wasKeyPressed("Right") or rm.input.wasGamepadPressed("DpadRight") then dir=1 end
        if dir~=0 then
            f.face=f.face+dir
            f.dir=dir
            f.delay=.28
            f.wrong=0
            cue(s,"sClick")
        elseif act then
            f.scan=0
            cue(s,"barcode")
        end
    end
    f.wrong=math.max(0,f.wrong-dt)
    local turn=f.paid and 0 or ease(f.delay/.28)
    pose(o["sTin"..f.index],x,8.24+.065*math.sin(turn*math.pi),z,0,90*(f.face-f.dir*turn))
    local status=({"MOON TEA","2 STARS","2 STARS    3 PAWS"})[f.index]
    text(s,nil,clue,hint,f.wrong>0 and "NO MATCH" or f.paid and "RENT BOOK   "..f.index.." / 3" or status)
end
local function audit(s,act)
    local h=s.water
    local p=displays[h.proofs+1]
    local close=near(s,p[1],p[2]+.83,1.95)
    target(s,p[1],p[2]+.88,p[3],"Rent book   "..h.proofs.." / 3   TAB / LB   Map",close and "Inspect")
    if h.map then
        view(s,0,37,1.64,-89)
        text(s,nil,nil,"TAB / LB   Back","MERE MART   "..p[3])
    elseif close and act then
        h.inspect={age=0,index=h.proofs+1,face=0,dir=0,delay=0,wrong=0}
        cue(s,"sClick")
        inspect(s,0,false,false)
    end
end
-- Number the moorings west to east from zero at the north-west corner.
local posts={[2]=true,[7]=true,[11]=true,[19]=true,[21]=true,[22]=true,
    [26]=true,[32]=true,[39]=true,[43]=true,[46]=true,[48]=true}
local berths={15,33}
local function berth(n)
    return 4*(n%7-3),4*(math.floor(n/7)-3)
end
local function primed(h,i)
    return h.pumps==3 or h.pumps==i
end
local function rideWell(s,lift)
    local o,h=s.objects,s.water
    local t=h.tide
    o.sight.active=false
    o.uRails.active=lift>0
    if lift>0 then pose(o.uArch,0,math.max(0,6-lift)*.6,0) end
    o.uArch.active=lift>0
    pose(o.uFoam,.31*math.sin(t*1.48),.021*math.sin(t*3.1),.19*math.cos(t))
    local y=lift+.056*math.sin(t*3)
    pose(o.uFerry,s.x,y,s.z,0,0,.76*math.sin(t*3))
    pose(o.hero,s.x,y+.05,s.z,0,s.yaw,h.slide and -6 or 0)
    pose(o.shade,s.x,y+.048,s.z)
    o.uTrail.active=h.slide~=nil
    if h.slide then pose(o.uTrail,s.x,y,s.z,0,s.yaw) end
    for i,n in ipairs(berths) do
        local x,z=berth(n)
        local done=primed(h,i)
        local side=i==1 and -1 or 1
        local meter=o["uMeter"..i]
        pose(meter,side*20.24,.39,0,0,side*(done and 26*t or 0))
        pose(o["uFly"..i],side*8,4.9,-12.94,0,0,side*(done and t*61 or 0))
        o["uOn"..i].active=done
        pose(o["uOn"..i],x,0,z)
        o["uHalo"..i].active=not done
        pose(o["uHalo"..i],x,.08,z,0,t*29)
        o["uValve"..i].active=not done or h.wind==i
        pose(o["uValve"..i],x,1.33+.11*math.sin(t*3),z-1.49,0,0,h.wind==i and ease(s.clock/1.69)*540 or 0)
    end
    local open=h.pumps==3
    pose(o.uNorth,0,.12,-12)
    o.uNorth.active=open
    o.uGrate.active=not open or h.wind~=nil
    local rise=open and ease((s.clock-1.58)/1.4) or 0
    pose(o.uGrate,0,6.7*rise,0)
end
local function board(s,pumps)
    local o,h=s.objects,s.water
    h.pumps,h.stop,h.tide,h.zoom=pumps,45,0,0
    if pumps>0 then
        h.stop=berths[(pumps==1 or pumps==4) and 1 or 2]
        h.pumps=math.min(3,pumps)
    end
    h.sonar=0
    for i=1,4 do o['uLead'..i].active=false o['uEcho'..i].active=false end
    h.room=4
    h.slide,h.wind,h.map,h.running=nil,nil,false,false
    o.shopFloor.active=false
    o.mere.active=false
    o.uWell.active=true
    o.works.active=false
    o.pulse.active=false
    music(s,38)
    spot(s,berth(h.stop))
    rm.scene.setFog(Vec3(.049,.104,.179),12,54)
    dry(s)
    rideWell(s,0)
end
local function wellSave(s)
    local h=s.water
    local code=h.pumps==3 and h.stop==15 and 4 or h.pumps
    checkpoint(s,(h.cat and 230 or 220)+code,false)
end
local function wellFilm(s,act)
    local o,h,t=s.objects,s.water,s.clock
    if h.shot=="drop" then
        local a=ease(t/5.23)
        local pull=ease((t-4.62)/2.62)
        local y=16*(1-a)
        s.yaw=12+168*ease((t-3.54)/1.66)
        rideWell(s,y)
        view(s,1.22*(1-pull),y+1.53+1.34*a+9.83*pull,16.79+3.6*pull,-6-10*a-34*pull,14*(1-pull),-3*math.sin(t*1.21)*(1-pull))
        text(s,t>4.64 and "THE COUNTERWEIGHT" or nil,t<3.51 and "JOSH PB   Ground floor, please." or "JOSH PB   That was three floors ago.","ENTER / A   Skip")
        if act or t>=7.24 then
            rm.audio.stop(o.uDrop)
            s.yaw=180
            rideWell(s,0)
            dry(s)
            say(s,"MAINTENANCE",{"The float has no brake. Aim for a\nred piling or the far wall.",
                "E / A scans for stops. At a wheel,\npress it to prime the pump."})
        end
    elseif h.shot=="passage" then
        local a=ease(t/2.85)
        s.z=-12-20*a
        s.yaw=180
        rideWell(s,0)
        o.uTrail.active=true
        pose(o.uTrail,0,0,s.z,0,180)
        view(s,0,2.49+.13*math.sin(t*3),s.z+5.32,-8,0,2*math.sin(t*5))
        text(s,nil,nil,"ENTER / A   Skip")
        if act or t>2.85 then
            o.uWell.active=false
            save(s,7)
            W.resume(s)
            film(s,"shaft")
        end
    else
        local i=h.wind
        local x,z=berth(berths[i])
        rideWell(s,0)
        if t<1.58 then
            view(s,x+2.62,2.52,z+2.87,-16,33)
            pose(o.arm3,.297,1.49,0,-83+12*math.sin(t*8))
        elseif h.pumps==3 then
            view(s,0,1.58,-6.2-ease((t-1.58)/2.12)*2,9)
        else
            view(s,x*.81,2.42,-6-ease(t/3.29),16,i==1 and 12 or -12)
        end
        text(s,nil,t<1.58 and "JOSH PB   Come on..." or h.pumps==3 and "Two pumps running. North lock open." or "The first pump catches.","ENTER / A   Skip")
        if act or t>=3.53 then
            pose(o.arm3,.297,1.49,0)
            h.wind=nil
            dry(s)
            rideWell(s,0)
        end
    end
end
local function drift(n,dx,dz)
    while true do
        local nextCell=n+dx+7*dz
        if nextCell<0 or nextCell>48 or math.abs(nextCell%7-n%7)>1 or posts[nextCell] then break end
        n=nextCell
    end
    return n
end
local directions={{0,-1},{1,0},{0,1},{-1,0}}
local function soundings(s)
    local h,o=s.water,s.objects
    for i,d in ipairs(directions) do
        local n=drift(h.stop,d[1],d[2])
        local ray,echo=o["uLead"..i],o["uEcho"..i]
        local show=h.sonar>0 and n~=h.stop and not h.slide
        ray.active=show
        echo.active=show
        if show then
            local x,z=berth(n)
            local length=math.abs(x-s.x)+math.abs(z-s.z)
            pose(ray,(s.x+x)*.5,.19,(s.z+z)*.5,0,90*(i-1))
            ray:getTransform().scale=Vec3(1,1,length-1.59)
            pose(echo,x,.41+.09*math.sin(8*h.tide),z,0,h.tide*52)
        end
    end
end
local function launchFloat(s,dx,dz)
    local h=s.water
    local n=drift(h.stop,dx,dz)
    s.yaw=math.deg(math.atan(dx,dz))
    if n==h.stop then cue(s,"sWrong") return end
    local x,z=berth(n)
    h.slide={to=n,age=0,duration=.26+(math.abs(x-s.x)+math.abs(z-s.z))/12}
    cue(s,"uPush")
end
local function floatInput(s)
    local h=s.water
    local x,z=rm.input.leftStick()
    local tilted=math.max(math.abs(x),math.abs(z))>.53
    local edge=tilted and not h.tilted
    h.tilted=tilted
    if h.slide then return end
    local function press(k,a,b)
        return rm.input.wasKeyPressed(k) or rm.input.wasKeyPressed(a) or rm.input.wasGamepadPressed(b)
    end
    if press("W","Up","DpadUp") then launchFloat(s,0,-1)
    elseif press("S","Down","DpadDown") then launchFloat(s,0,1)
    elseif press("A","Left","DpadLeft") then launchFloat(s,-1,0)
    elseif press("D","Right","DpadRight") then launchFloat(s,1,0)
    elseif edge then
        if math.abs(x)>math.abs(z) then launchFloat(s,x<0 and -1 or 1,0)
        else launchFloat(s,0,z<0 and -1 or 1) end
    end
end
local function well(s,dt,act)
    local h,o=s.water,s.objects
    h.tide=h.tide+dt
    if s.phase=="waterFilm" then wellFilm(s,act) return end
    if s.phase=="waterLine" then
        rideWell(s,0)
        view(s,0,12.7,20.39,-50)
        text(s,nil,h.who.."\n"..h.lines[h.page],"ENTER / A   Next")
        if act then
            h.page=h.page+1
            if h.page>#h.lines then dry(s) else cue(s,"voice6") end
        end
        return
    end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        h.map=not h.map
        if h.map then rm.scene.clearFog() else rm.scene.setFog(Vec3(.049,.104,.179),12,54) end
    end
    h.zoom=math.max(0,math.min(1,h.zoom+(h.map and 1 or -1)*dt*2.6))
    local i=h.stop==15 and 1 or h.stop==33 and 2 or nil
    h.sonar=math.max(0,h.sonar-dt)
    if act and not h.slide then
        if i and not primed(h,i) then
            h.pumps=h.pumps+i
            h.wind=i
            h.sonar=0
            soundings(s)
            s.yaw=180
            wellSave(s)
            cue(s,i==1 and "westChime" or "eastChime")
            film(s,"wind")
            return
        elseif h.pumps==3 and h.stop==3 then
            h.sonar=0
            soundings(s)
            rm.scene.setFog(Vec3(.049,.104,.179),7,27)
            film(s,"passage")
            s:sound("rush")
            return
        else
            h.sonar=5
            cue(s,"rCue0")
        end
    end
    floatInput(s)
    if h.slide then h.sonar=0 end
    soundings(s)
    if h.slide then
        local f=h.slide
        local x,z=berth(h.stop)
        local u,v=berth(f.to)
        f.age=f.age+dt
        local a=ease(f.age/f.duration)
        s.x,s.z=x+(u-x)*a,z+(v-z)*a
        if f.age>=f.duration then
            h.stop=f.to
            h.slide=nil
            cue(s,"ratchet")
        end
    end
    i=h.stop==15 and 1 or h.stop==33 and 2 or nil
    rideWell(s,0)
    local a=ease(h.zoom)
    view(s,s.x*.92*(1-a),12.7+40*a,(s.z+8.39)*(1-a)+1.89*a,-50-39.81*a)
    local prompt="WASD   Glide   E / A   Scan   TAB / LB   View"
    if not h.slide then
        if i and not primed(h,i) then prompt="E / A   Prime pump"
        elseif h.pumps==3 and h.stop==3 then prompt="E / A   Enter overflow" end
    end
    local task=({"Stop on the two wheels","Stop on the blue wheel","Stop on the gold wheel","North lock   Centre of top row"})[h.pumps+1]
    text(s,nil,task,prompt,"B 3    THE COUNTERWEIGHT")
end
function W.resume(s)
    local h=s.water
    if h.stage==6 and h.pumps then board(s,h.pumps) return end
    if h.stage<=6 then
        h.dir={3,3,1,0}
        h.cart=h.stage==6 and 6 or 0
        h.running=false
        h.travel=0
        mapMode(s,false)
        where(s,2,0,14.5)
        closeTin(s)
    else
        h.pipe={3,1,2,3,0,2,1,3,0}
        if h.stage>=8 then h.pipe={0,2,2,1,1,3,1,0,2} end
        pressure(h)
        h.front=11.9
        h.running=false
        mapMode(s,false)
        h.raise=h.stage>=8 and 1 or 0
        where(s,3,0,h.stage>=8 and -6.47 or 10)

    end
    W.animate(s,0)
end
local function ride(s,dt)
    local h,o=s.water,s.objects
    if h.running then
        local a,b=belt[h.cart+1],belt[h.cart+2]
        local length=math.abs(a[1]-b[1])+math.abs(a[2]-b[2])
        h.travel=math.min(1,h.travel+dt*7/length)
        if h.travel>=1 then
            h.cart=h.cart+1
            h.travel=0
            if h.cart==6 then
                h.running=false
                mapMode(s,false)
                s:sound("thunder")
                save(s,6)
                film(s,"crash")
            elseif h.cart<5 and h.dir[h.cart]~=required[h.cart] then
                h.running=false
                s:sound("click")
            else cue(s,"sfx0") end
        end
    end
    local a,b=belt[h.cart+1],belt[math.min(7,h.cart+2)]
    local x=a[1]+(b[1]-a[1])*h.travel
    local z=a[2]+(b[2]-a[2])*h.travel
    h.cx,h.cz=x,z
    pose(o.cart,x,.1+.037*math.sin(s.time*16),z,0,math.deg(math.atan(b[1]-a[1],b[2]-a[2])))
    pose(o.socket,0,0,10)
    pose(o.sRain,0,.57*math.sin(s.time*1.47),0)
    pose(o.sFish,2.38*math.sin(s.time*.41),.22*math.cos(s.time*1.42),0)
    o.sBlast.active=false
    o.sCage.active=h.stage==6
    pose(o.sCage,12.25,1.92+.091*math.sin(s.time*5),-3.24)
    o.shutter.active=h.stage~=6
    pose(o.shutter,12.25,0,-3.12)
    o.cart.active=h.stage~=6
    for k=1,4 do
        local p=belt[k+1]
        pose(o["arrow"..(k-1)],p[1],k==h.cart and not h.running and 1.96+.076*math.sin(s.time*4) or .019,p[2],0,180-90*h.dir[k])
    end
end
function W.animate(s,dt)
    local h,o=s.water,s.objects
    if h.room==2 then
        ride(s,s.phase=="water" and dt or 0)
        return
    end
    for k=1,9 do
        local x,z=cell(k)
        local a=-90*h.pipe[k]
        pose(o["pipe"..k],x,0,z,0,a)
        pose(o["wet"..k],x,.017*math.sin(s.time*6+k),z,0,a)
        o["wet"..k].active=h.wet[k]==true
    end
    o.archworks.active=s.z> -9.4
    o.hatchworks.active=s.z> -8.2
    pose(o.hatchworks,0,5.5*h.raise,-9)
    pose(o.vWake,.21*math.sin(8*s.time),.19*math.sin(14*s.time),.36*math.cos(5*s.time))
    pose(o.vLock,0,0,-33.51)
    o.jetwash.active=h.running
    o.siren.active=h.running
    pose(o.jetwash,0,0,h.front)
    pose(o.siren,0,.04,h.front-2)
    for j=0,2 do
        local side=j==1 and 1 or -1
        pose(o["piston"..j],side*4.9+1.96*math.sin(math.max(0,2-h.front)*.7475-3.5*j),0,-13.71-7*j,0,s.time*74)
    end
end
local function cartControl(s,act)
    local h=s.water
    local x,z=0,10
    local goal,task,prompt="Starter","Release the trolley"
    if h.stage==6 then
        x,z,goal,task=12,-2,"Goods lift","The shutter is open"
        if near(s,12,-2,2.46) then
            prompt="Ride lift"
            if act then
                board(s,0)
                wellSave(s)
                film(s,"drop")
                cue(s,"uDrop")
                return
            end
        end
    else
        if h.cart>0 or h.running then
            local k=math.max(1,math.min(4,h.cart))
            x,z=belt[k+1][1],belt[k+1][2]
            goal="Belt "..k
            task=h.running and "Express delivery" or ("Belt "..k.." jammed   TAB / LB   Map")
        end
        if near(s,0,10,2.6) and not h.running then
            prompt=h.cart==0 and "Release" or "Read docket"
            if act then
                if h.cart==0 then h.running=true cue(s,"sfx0")
                else say(s,"DELIVERY",{"Follow the brass tracks.\nTurn each arrow with the scanner."}) return end
            end
        end
        for k=1,4 do
            local p=belt[k+1]
            if near(s,p[1],p[2],2.24) then
                prompt="Turn "..k.."   "..headings[h.dir[k]+1]
                if act and k>=h.cart then
                    h.dir[k]=(h.dir[k]+1)%4
                    cue(s,"barcode")
                    if k==h.cart and h.dir[k]==required[k] then h.running=true end
                end
                if k<h.cart then prompt="Delivered" end
            end
        end
    end
    target(s,x,z,goal,task,prompt)
    if h.map then
        view(s,0,37,1.64,-89)
        text(s,nil,nil,"TAB / LB   Back","MERE MART   Brass track to lift")
    elseif h.running then
        view(s,h.cx*.65,13,h.cz*.67+6,-64)
    end
end
local function plumbing(s,act)
    local h=s.water
    local k=nil
    for j=1,9 do
        local x,z=cell(j)
        if near(s,x,z,2.31) then k=j end
    end
    if act and k then
        h.pipe[k]=(h.pipe[k]+1)%4
        cue(s,"ratchet")
        pressure(h)
        if h.connected then
            mapMode(s,false)
            cue(s,"sfx2")
            save(s,8)
            film(s,"drain")
            return
        end
    end
    local x,z=cell(h.endCell)
    local hint=k and "Rotate pipe" or nil
    target(s,x,z,"Intake","Route water to the north drain",hint)
    if h.map then
        view(s,0,27,1.74,-89)
        text(s,nil,nil,"TAB / LB   Back","OVERFLOW   Green carries water")
    end
end
local function escape(s,dt,act)
    local h,o=s.water,s.objects
    if not h.running then
        target(s,0,-8,"Drain","Open the emergency spillway",near(s,0,-8,2.32) and "Release" or nil)
        if near(s,0,-8,2.32) and act then
            h.running=true
            h.front=7
            music(s,8)
            film(s,"breach")
            s:sound("rush")
        elseif s.z< -8.1 then
            h.running=true
            h.front=7
            music(s,8)
            film(s,"breach")
            s:sound("rush")
        end
        return
    end
    h.front=h.front-dt*3.12
    view(s,s.x*.76,15.6,s.z+9.71,-66,0,.61*math.sin(s.time*13))
    for j=0,2 do
        local side=j==1 and 1 or -1
        if s.inv<=0 and near(s,side*4.9+1.96*math.sin(math.max(0,2-h.front)*.7475-3.5*j),-13.71-7*j,1.28) then
            s.stun,s.inv=.42,1.4
            s:sound("thunder")

        end
    end
    if s.z>h.front-.38 then
        s:sound("thunder")
        h.front=11.9
        h.running=false
        spot(s,0,-6.47)
        say(s,"JOSH PB",{"I can still taste the car park.\nLeft. Right. Left. Then straight out."})
    elseif s.z< -31.4 and math.abs(s.x)<2.52 then
        film(s,"surface")
        s:sound("rush")
    else
        local hint="Centre exit"
        if s.z> -15 then hint="Left channel"
        elseif s.z> -22 then hint="Right channel"
        elseif s.z> -29 then hint="Left channel" end
        o.sight.active=false
        text(s,nil,hint,"SHIFT / B   Roll","FLOOD   "..math.max(0,math.floor(h.front-s.z)).." m behind")
    end
end
function W.inside(s,dt,act)
    local h=s.water
    if h.stage<8 and (rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder")) then
        mapMode(s,not h.map)
    end
    if h.room==2 and h.proofs<3 then audit(s,act)
    elseif h.room==2 then cartControl(s,act)
    elseif h.stage==7 then plumbing(s,act)
    else escape(s,dt,act) end
end
function W.shot(s,act)
    local h,t,o=s.water,s.clock,s.objects
    local skip="ENTER / A   Skip"
    if h.shot=="shop" then
        local a=ease(t/4.9)
        view(s,-4.68+4.68*a,3.04+a*6.66,-6.11+27.11*a,-1-49*a,-24*(1-a))
        text(s,t>1.49 and "MERE MART" or nil,t>2 and "JOSH PB   Still open. Of course." or nil,skip)
        if act or t>4.9 then
            dry(s)
            say(s,"LEN",{"Look at this rent book. Three charges\nwith barcodes instead of names.",
                "Try the tea by the west tills.\nTurn the tin and scan the right face."})
        end
    elseif h.shot=="crash" then
        local a=ease(t/2.21)
        o.shutter.active=t<1.86
        pose(o.shutter,12.25,5.27*ease(t/1.69),-3.12,0,0,9*math.sin(18*t)*(1-a))
        o.sBlast.active=t<.87
        local burst=.29+ease(t/.93)*2.25
        pose(o.sBlast,12.25,1.73,-2.61+t*.77,0,0,t*53)
        o.sBlast:getTransform().scale=Vec3(burst,burst,burst)
        view(s,11.87+a*.27,3.37+.34*a,3.55-a,-14-3*a,-4,4*math.sin(20*t)*math.max(0,1-2*t))
        text(s,nil,"Unexpected item in the loading bay.",skip)
        if act or t>2.23 then dry(s) end
    elseif h.shot=="shaft" then
        local a=ease(t/4)
        view(s,0,21-11*a,.5+16*a,-89+38*a)
        text(s,"OVERFLOW","JOSH PB   The shop's on top of a lock.\nWho put a lock under a shop?",skip)
        if act or t>4 then dry(s) end
    elseif h.shot=="drain" then
        h.raise=ease(t/2.5)
        view(s,1.2,1.2+h.raise*3,-1-h.raise*4,6-18*h.raise,14)
        text(s,nil,"Pressure restored. The spillway is live.",skip)
        if act or t>2.6 then
            h.raise=1
            dry(s)
        end
    elseif h.shot=="breach" then
        local a=ease(t/2.74)
        h.front=9.7-7.7*a
        pose(o.jetwash,0,0,h.front)
        pose(o.siren,0,.06,h.front-2)
        view(s,1.31-2*a,1.07+1.06*a,-.56-4.36*a,1-8*a,170+14*a,1.21*math.sin(14*t))
        text(s,nil,t>.63 and "JOSH PB   Oh, that's the wrong way." or nil,skip)
        if act or t>2.74 then
            h.front=2
            dry(s)
        end
    elseif h.shot=="surface" then
        pose(o.vLock,0,5.51*ease((t-.44)/1.03),-33.51)
        local run=ease(t/1.51)
        pose(o.hero,s.x*(1-run),.066+.08*math.abs(math.sin(t*14)),s.z-run*.91,0,180)
        pose(o.shade,s.x*(1-run),.047,s.z-run*.91)
        for i=1,3,2 do
            local side=i-2
            pose(o["leg"..i],side*.121,.957,0,side*36*math.sin(t*14))
            pose(o["arm"..i],side*.297,1.49,0,-side*36*math.sin(t*14))
        end
        view(s,0,1.73,-26-run*4,-5)
        text(s,nil,"JOSH PB   Marcel! Open the gates!",skip)
        if act or t>1.61 then
            enter(s,1,false,true)
            o.body0.active=false
            o.body1.active=true
            o.friend.active=false
            o.gate.active=true
            spot(s,0,4)
            for j=0,2 do o["pad"..j].active=false end
            pose(o.raft,0,-.34,0)
            checkpoint(s,s.bonus and 39 or 1,true)
            phase(s,"unlock")
        end
    end
end
-- Three drains. Each opening is earned by interrupting the collection.
local drains={{3.7,-9},{-3.7,-6},{0,-2.3}}
local function hurt(s)
    if s.inv>0 then return end
    s.hearts=s.hearts-1
    s.stun,s.inv=.27,1.32
    s:sound("thunder")
    if s.hearts<=0 then phase(s,"lost") end
end
-- The Landlord calls in two debts. At high water all positions below
-- the tide root are local to the surface. The hero and foe remain in world space.
local function clearSurge(o)
    for j=0,2 do
        for _,name in ipairs({"Stamp","Bin","Splash","Lane"}) do o["v"..name..j].active=false end
    end
    for _,name in ipairs({"Rack","Sight","Orbit","Bills","Flash","Scan"}) do o["v"..name].active=false end
end
local function startSurge(s)
    local o=s.objects
    s.surge={x=s.x,z=s.z,ex=s.ex,ez=s.ez,level=0,page=0,lane=0,flash=0,cool=0,
        angle=-2.2,deadline=8,lock=false}
    s.attack="rise"
    s.roll,s.swing,s.inv,s.stun,s.cool=0,0,0,0,0
    o.rent.active=false
    o.stars.active=false
    o.warning.active=false
    clearSurge(o)
    o.vTide.active=true
    o.vFloat.active=true
    pose(o.vTide,0,-.54,0)
    pose(o.vFloat,s.x,0,s.z)
    pose(o.arm1,-.297,1.49,0)
    pose(o.arm3,.297,1.49,0)
    pose(o.leg1,-.121,.957,0)
    pose(o.leg3,.121,.957,0)
    music(s,39)
    phase(s,"tideRise")
    cue(s,"vCue0")
    s:sound("rush")
end
local function surfacePose(s,h)
    local o,t=s.objects,s.time
    local y=h.level
    pose(o.vTide,0,y,0)
    pose(o.vFoam,.36*math.sin(3*t),.012*math.cos(4*t),.33*math.sin(2.26*t))
    local bob=.046*math.sin(t*4)
    pose(o.vFloat,s.x,.125+bob,s.z,0,0,2.53*math.sin(t*4))
    pose(o.hero,s.x,math.max(.06,y+.192+bob),s.z,0,180,s.stun>0 and 17 or 0)
    pose(o.shade,s.x,math.max(.049,y+.169+bob),s.z)
    pose(o.arm3,.297,1.49,0,-21-58*math.min(1,h.cool*4))
    pose(o.foe,s.ex,.071+math.max(0,y*.55)+.11*math.sin(4*t),s.ez,0,0,3*math.cos(t*3))
    W.collector(s,t)
end
local function reclaim(s,h,x,z)
    h.flash=.59
    h.fx,h.fz=x,z
    h.taken=true
    cue(s,"sProof")
end
local function collection(s,h,dt,act)
    local o,t=s.objects,s.clock
    local stick=rm.input.leftStick()
    local side=math.abs(stick)>.54
    local direction=0
    if rm.input.wasKeyPressed("A") or rm.input.wasKeyPressed("Left") or rm.input.wasGamepadPressed("DpadLeft") then direction=-1
    elseif rm.input.wasKeyPressed("D") or rm.input.wasKeyPressed("Right") or rm.input.wasGamepadPressed("DpadRight") then direction=1
    elseif side and not h.lock then direction=stick<0 and -1 or 1 end
    h.lock=side
    if direction~=0 and s.stun<=0 then
        h.lane=math.max(-1,math.min(1,h.lane+direction))
        cue(s,"uPush")
    end
    s.x=s.x+math.max(-dt*12,math.min(dt*12,h.lane*3.49-s.x))
    local lane=({-1,1,0})[h.page+1]
    local f=math.min(1,t/3.38)
    local z=-11.22+11.32*f
    o.vRack.active=true
    for j=0,2 do
        local x=(j-1)*3.49
        local bill=j-1==lane
        local bin=o["vBin"..j]
        local warning=o["vLane"..j]
        local foam=o["vSplash"..j]
        warning.active=not bill and t<1.75
        pose(warning,x,.104,-9.1)
        bin.active=not bill
        foam.active=not bill or not h.taken
        pose(foam,x,.033,z,0,t*123)
        if bill then
            local p=o["vStamp"..h.page]
            p.active=not h.taken
            pose(p,x,.057+.074*math.sin(5*t),z,0,0,4*math.sin(t*6))
        else
            pose(bin,x,.08+.09*math.sin(7*t+j),z,0,0,7*math.sin(7*t))
            pose(o["vMaw"..j],0,1.57,-.53,-13-16*math.sin(t*11+j))
        end
    end
    local lined=math.abs(s.x-lane*3.49)<1.12
    local ready=lined and z>=-6.61 and z<=-.88
    if act and not h.taken and h.cool<=0 and s.stun<=0 then
        h.cool=.32
        if ready then reclaim(s,h,lane*3.49,z) else cue(s,"sWrong") end
    end
    if not h.hit and z>=-3.26 and not lined then
        hurt(s)
        h.hit=true
        if s.phase=="lost" then return end
    end
    local hint=not lined and "Dodge the bins. Line up with the bill." or ready and "SCAN NOW" or "Wait for the bill"
    text(s,nil,h.taken and "Charge reversed" or hint,"A D / STICK   Glide     E / A   Scan","ARREARS   "..h.page.." / 3     HP "..s.hearts)
    view(s,0,11.83,5.71,-42)
    if f==1 then
        if h.taken then h.page=h.page+1 end
        h.hit,h.taken=false,false
        clearSurge(o)
        if h.page==3 then phase(s,"tideFall") cue(s,"vCue2")
        else s.clock=0 cue(s,"vCue1") end
    end
end
local function whirl(s,h,dt,act)
    local o=s.objects
    local centre=-6.94
    h.angle=h.angle+dt*(1.36+h.page*.156)
    h.deadline=h.deadline-dt
    o.vOrbit.active=true
    pose(o.vOrbit,0,.049,centre,0,-s.time*41)
    o.vSight.active=true
    pose(o.vSight,0,.14,centre+3.39)
    local ready=false
    for j=0,2 do
        local a=h.angle+j*math.pi*2/3
        local x,z=3.39*math.sin(a),centre+3.39*math.cos(a)
        local p=o["vStamp"..j]
        p.active=j>=h.page and not (j==h.page and h.taken)
        pose(p,x,.06+.071*math.sin(5*s.time+j),z,0,0,4*math.sin(a*7))
        if j==h.page then ready=math.cos(a)>.916 end
    end
    if not h.taken and act and h.cool<=0 and s.stun<=0 then
        h.cool=.42
        if ready then reclaim(s,h,0,centre+3.39)
        else
            cue(s,"sWrong")
            h.deadline=h.deadline-1.36
        end
    end
    if h.taken and h.flash<=0 then
        h.page=h.page+1
        h.taken=false
        h.deadline=7
        if h.page==3 then
            clearSurge(o)
            phase(s,"tideFall")
            cue(s,"vCue2")
            return
        end
    elseif not h.taken and h.deadline<=0 then
        hurt(s)
        if s.phase=="lost" then return end
        h.deadline=7
        cue(s,"vCue0")
    end
    local seal=({"MOON","PAW","HOUSE"})[h.page+1]
    local line=h.taken and "Stamp cancelled" or ready and ("SCAN   "..seal) or (seal.."   Wait for the green ring")
    text(s,nil,line,"E / A   Scan     Croak in "..math.max(0,math.ceil(h.deadline)),"RENT BOOK   "..h.page.." / 3     HP "..s.hearts)
    view(s,0,14.07,4.91,-49)
end
function W.surge(s,dt,act)
    local h,o,t=s.surge,s.objects,s.clock
    dt=math.min(dt,.075)
    if s.phase=="tideRise" then
        local a=ease(t/2.66)
        local x=s.life==2 and -2.71 or 2.71
        s.x,s.z=h.x*(1-a),h.z*(1-a)-a*2
        s.ex,s.ez=h.ex*(1-a),h.ez*(1-a)-a*11.32
        h.level=-.33+1.49*a
        surfacePose(s,h)
        view(s,x*(1-a),2.22+8.05*a,3.01+2.45*a,-6-34*a,x*5*(1-a))
        text(s,"HIGH WATER",s.life==2 and "LANDLORD   Three outstanding charges.\nAnd it's bin day." or "JOSH PB   Moon. Paw. House.\nSame order as Len's book.","ENTER / A   Skip")
        if act or t>=3.62 then
            s.x,s.z,s.ex,s.ez=0,-2,0,-11.32
            h.level=1.16
            phase(s,"tidePlay")
            cue(s,s.life==2 and "vCue1" or "barcode")
        end
        return
    end
    if s.phase=="tideFall" then
        local a=ease(t/1.93)
        h.level=1.16-1.62*a
        surfacePose(s,h)
        view(s,0,9.9+2.8*a,4.6+.72*a,-40-6*a)
        text(s,nil,"The drains are clear.","ENTER / A   Skip")
        if act or t>1.93 then
            o.vTide.active=false
            s.surge=nil
            s.attack,s.think="vault",1.48
            s.takeX,s.takeZ=s.ex,s.ez
            s.hearts=math.min(s.bonus and 6 or 5,s.hearts+1)
            s.inv=.49
            phase(s,"fight")
            music(s,8)
        end
        return
    end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    h.flash=math.max(0,h.flash-dt)
    h.cool=math.max(0,h.cool-dt)
    s.inv=math.max(0,s.inv-dt)
    s.stun=math.max(0,s.stun-dt)
    local scan=act or rm.input.wasKeyPressed("Q") or rm.input.wasGamepadPressed("North")
    if s.life==2 then collection(s,h,dt,scan) else whirl(s,h,dt,scan) end
    surfacePose(s,h)
    o.vFlash.active=h.flash>0
    o.vScan.active=h.flash>.32
    if h.flash>0 then
        local r=.31+1.08*math.sin(h.flash*4.92)
        pose(o.vFlash,h.fx,1.21,h.fz,0,0,h.flash*180)
        o.vFlash:getTransform().scale=Vec3(r,r,r)
        pose(o.vScan,s.x,.93,s.z,0,180)
        o.vScan:getTransform().scale=Vec3(1,1,s.z-h.fz)
    end
end
function W.collector(s,t)
    local o=s.objects
    local inhale=s.attack=="wind" and math.min(1,1.5-s.think) or 0
    local breath=math.sin(4*t)
    local croak=math.sin(19*t)
    pose(o.snout,0,2.09+.052*breath+.16*inhale,.24,-6*inhale+2.4*breath,4*math.sin(t*2))
    o.eyelids.active=t%3.35<.12
    pose(o.gullet,0,1.635+.037*breath,1.008+.18*inhale)
    o.gullet:getTransform().scale=Vec3(1+.17*inhale,1+inhale*.54+.08*croak,1+.46*inhale)
    pose(o.handL,1.27,1.65,.061,17+12*breath-44*inhale,0,-6-11*inhale)
    pose(o.handR,-1.27,1.65,.061,-11+12*math.cos(t*3)-38*inhale,0,7+13*inhale)
end
local function marcel(s,x,z,yaw,run,reach)
    local o=s.objects
    pose(o.vMarcel,x,.053+.081*math.abs(run)+.017*math.sin(s.time*4),z,0,yaw)
    for i=1,3,2 do
        local side=i-2
        pose(o["vleg"..i],side*.121,.957,0,side*run*32)
        pose(o["varm"..i],side*.297,1.49,0,-side*run*37-89*reach,0,side*28*reach)
    end
end
function W.afterRent(s)
    local o=s.objects
    o.vTide.active=false
    o.vCourt.active=true
    o.vMarcel.active=true
    o.vHat.active=true
    o.vPaper.active=true
    o.vRipple.active=false
    o.vShine.active=true
    o.vBills.active=false
    o.rent.active=false
    o.foe.active=false
    o.gate.active=false
    o.tool1.active=false
    o.prize.active=false
    s.solved=true
    s.life=0
    s.hasLease=false
    spot(s,0,-2.21)
    marcel(s,-1.69,-10.61,9,0,0)
    pose(o.vPaper,2.94,.071,-5.74,0,-26)
    pose(o.vHat,-4.13,.071,-4.23,0,18)
    music(s,40)
    phase(s,"court")
end
local function bankrupt(s)
    local o=s.objects
    o.rent.active=false
    o.stars.active=false
    o.warning.active=false
    clearSurge(o)
    o.vCourt.active=true
    o.vMarcel.active=false
    o.vHat.active=false
    o.vShine.active=false
    o.vBills.active=false
    o.vPaper.active=false
    o.vRipple.active=false
    music(s,nil)
    phase(s,"forfeit")
    checkpoint(s,240,false)
    cue(s,"vCue0")
end
function W.verdict(s,dt,act,cancel)
    local t,o=s.clock,s.objects
    if s.phase=="forfeit" then
        o.hero.active=false
        o.shade.active=false
        local fall=ease((t-2.48)/1.61)
        W.collector(s,t)
        o.vTide.active=true
        o.vFloat.active=false
        pose(o.vTide,0,-.48+1.31*ease((t-1.381)/1.61)*(1-ease((t-4.71)/1.32)),0)
        pose(o.foe,0,.08-5.16*fall,-7.91,-21*fall,6*math.sin(t*3),9*math.sin(t*11)*fall)
        pose(o.handL,1.27,1.65,.061,-75*ease(t/.76),0,-9)
        if t>=2.48 then
            if not o.vBills.active then cue(s,"waterfall") end
            o.vBills.active=true
            local a=ease((t-2.48)/3.1)
            pose(o.vBills,0,1.19-5.45*a+2*math.sin(math.pi*a),-7.44,0,t*77)
            o.vRipple.active=true
            pose(o.vRipple,0,.89-1.35*ease((t-4.71)/1.32),-7.84)
            local r=.31+1.83*ease((t-2.48)/2.89)
            o.vRipple:getTransform().scale=Vec3(r,1,r)
            o.vHat.active=t>3.76
            pose(o.vHat,-4.13*ease((t-3.76)/2.39),.08+2.89*(1-ease((t-3.76)/2.23)),-7.26+3.03*ease((t-3.76)/2.39),0,90*t,19*math.sin(4*t)*(1-a))
        end
        if t<2.48 then
            view(s,1.25-.52*t,1.59,-.89-.58*t,8,10-4*t)
            text(s,nil,"LANDLORD   I'll need that in writing.","ENTER / A   Skip")
        else
            view(s,2.51,1.25+fall,-.4,-4-9*fall,19)
            text(s,nil,t>4.16 and "JOSH PB   Check your post." or nil,"ENTER / A   Skip")
        end
        if act or t>6.26 then
            o.hero.active=true
            o.shade.active=true
            W.afterRent(s)
        end
        return
    end
    if s.phase=="court" then
        if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") then
            s.beforePause,s.phase=s.phase,"pause"
            return
        end
        move(s,math.min(dt,.075),cancel)
        view(s,s.x*.58,7.21,math.max(-3.73,s.z+6.7),-38)
        local x,z=2.94,-5.74
        if s.hasLease then x,z=-1.69,-10.61 end
        local close=near(s,x,z,2.05)
        o.sight.active=not close
        pose(o.sight,x,.12,z,0,t*61)
        marcel(s,-1.69,-10.61,math.deg(math.atan(s.x+1.69,s.z+10.61)),0,0)
        pose(o.vShine,0,.36*math.sin(t*1.61),0,0,0)
        text(s,nil,s.hasLease and "Someone at the arch knows your name." or "The lease is still here.",
            close and (s.hasLease and "E / A   Marcel" or "E / A   Read") or "WASD / STICK   Move","PATTERDALE   Low water")
        if close and act then
            o.sight.active=false
            if s.hasLease then
                phase(s,"reunion")
                cue(s,"voice0")
            else
                phase(s,"ledger")
                cue(s,"barcode")
            end
        end
        return
    end
    if s.phase=="ledger" then
        o.hero.active=false
        o.shade.active=false
        pose(o.vPaper,0,1.52,-5.74,69,-4,-10+3*math.sin(t*2))
        view(s,0,1.89,-2.84,-9)
        text(s,"TENANCY AGREEMENT","Joint tenants. Josh PB and Marcel.\nTerm ends when the last one leaves.","E / A   Take lease")
        if act or cancel then
            o.vPaper.active=false
            o.hero.active=true
            o.shade.active=true
            s.hasLease=true
            phase(s,"court")
        end
        return
    end
    local a=ease((t-3.37)/1.66)
    local hug=ease((t-4.24)/.81)*(1-ease((t-7.31)/1.12))
    local apart=1.46-1.15*a+.63*ease((t-7.31)/1.12)
    local stride=math.sin(t*11)*math.sin(math.pi*a)
    marcel(s,-apart,-6.3,80,stride,hug)
    pose(o.hero,apart,.06+.078*math.abs(stride),-6.3,0,-80)
    pose(o.shade,apart,.045,-6.3)
    for i=1,3,2 do
        local side=i-2
        pose(o["leg"..i],side*.121,.957,0,side*stride*32)
        pose(o["arm"..i],side*.297,1.49,0,-side*stride*37-91*hug,0,side*28*hug)
    end
    local line
    if t<3.37 then
        view(s,-.37,1.6,-2.61,1,-25)
        line="JOSH PB   I could hear you on the bus.\nYou kept saying my name."
    elseif t<7.31 then
        view(s,-1.31+1.68*a,1.33,-1.91-.52*a,3,-16+21*a)
        if t<5.67 then line="MARCEL   You stopped answering." end
    else
        view(s,.37,1.38,-2.43+ease((t-7.31)/3),3,5)
        line="JOSH PB   I was trying to get back.\nMARCEL   So was I."
    end
    text(s,nil,line,"ENTER / A   Skip")
    if act or t>=11.13 then
        o.vCourt.active=false
        spot(s,0,-6.2)
        o.prize.active=true
        phase(s,"reward")
        cue(s,"heartTune")
    end
end
function W.landlord(s,dt,act)
    W.collector(s,s.clock)
    local o=s.objects
    local drain=drains[s.life]
    local x,z=drain[1],drain[2]
    local inside=near(s,x,z,1.62)
    local dx,dz=s.x-s.ex,s.z-s.ez
    local dist=math.sqrt(dx*dx+dz*dz)
    local scan=act or rm.input.wasKeyPressed("Q") or rm.input.wasGamepadPressed("North")
    local rise,tilt=0,0
    local line="Stand on the green drain"
    local controls="SHIFT / B   Roll"
    local armed=s.attack=="wind" or s.attack=="charge"
    o.rent.active=true
    pose(o.spray,0,s.attack=="rest" and .076+.018*math.sin(s.time*7) or -.58,-.06)
    o.rentWave.active=false
    o.rentWater.active=false
    o.rentLive.active=true
    o.warning.active=false
    o.stars.active=false
    pose(o.rentLive,x,.05,z,0,s.time*67)
    s.think=s.think-dt
    if armed and inside and scan and s.stun<=0 and s.roll<=0 then
        s.attack,s.think="rest",3.08
        s.inv=.68
        cue(s,"waterfall")
        local ux,uz=(s.ex-x)/math.max(.01,math.sqrt((s.ex-x)^2+(s.ez-z)^2)),(s.ez-z)/math.max(.01,math.sqrt((s.ex-x)^2+(s.ez-z)^2))
        if ux*ux+uz*uz<.7 then ux,uz=0,-1 end
        s.ex=math.max(-4.3,math.min(4.3,s.x+ux*2.18))
        s.ez=math.max(-10.7,math.min(-1,s.z+uz*2.18))
        s.yaw=math.deg(math.atan(s.ex-s.x,s.ez-s.z))
        s.swing=.31
        s.cool=.32
    end
    if s.attack=="watch" then
        rise=math.sin(s.clock*6)*.12
        if inside then line="Wait for the red line..." end
        if s.think<=0 then
            s.attack,s.think="wind",.86+.156*s.life
            s.ax,s.az=dx/math.max(.01,dist),dz/math.max(.01,dist)
            s:sound("click")
        end
    elseif s.attack=="wind" or s.attack=="charge" then
        line=inside and "FLOOD NOW!" or "Roll clear!"
        controls=inside and "Q / Y   Flood" or controls
        o.warning.active=true
        pose(o.warning,s.ex,.196,s.ez,0,math.deg(math.atan(s.ax,s.az)))
        tilt=math.sin(s.clock*41)*6
        if s.attack=="wind" then
            if s.think<=0 then s.attack,s.think="charge",.82 s:sound("rush") end
        else
            s.ex=math.max(-4.4,math.min(4.4,s.ex+dt*12*s.ax))
            s.ez=math.max(-11,math.min(-1,s.ez+dt*12*s.az))
            if dist<1.69 then hurt(s) end
            if s.think<=0 then
                s.attack,s.think="vault",1.48
                s.takeX,s.takeZ=s.ex,s.ez
            end
        end
    elseif s.attack=="rest" then
        local t=3.08-s.think
        tilt=-18
        rise=math.max(0,.9*math.sin(math.min(1,t/.68)*math.pi))
        o.rentWater.active=t<1.07
        pose(o.rentWater,s.ex,0,s.ez,0,s.time*156)
        o.stars.active=true
        pose(o.stars,s.ex,3.86+rise,s.ez,0,s.clock*189)
        line="STRANDED   Strike now!"
        controls="SPACE / A   Strike"
        if act and s.cool<=0 and s.roll<=0 then
            s.swing,s.cool=.32,.44
            if dist<2.99 then
                cue(s,"sfx1")
                s.life=s.life-1
                if s.life==0 then
                    bankrupt(s)
                    return
                end
                startSurge(s)
                return
            end
        end
        if s.think<=0 then
            s.attack,s.think="vault",1.48
            s.takeX,s.takeZ=s.ex,s.ez
        end
    elseif s.attack=="vault" then
        local t=math.min(1,1-s.think/1.48)
        local a=ease(t)
        s.ex=s.takeX*(1-a)
        s.ez=s.takeZ*(1-a)+a*(s.life==1 and -3.8 or -9.5)
        rise=math.sin(t*math.pi)*2.29
        tilt=21*math.sin(t*math.pi)
        line="Roll through the red ring"
        if s.think<=0 then
            s.attack,s.think="wave",1.72
            s:sound("thunder")
        end
    elseif s.attack=="wave" then
        local r=(1.72-s.think)*6.96+.1
        o.rentWave.active=true
        pose(o.rentWave,s.ex,0,s.ez,0,s.clock*25)
        o.rentWave:getTransform().scale=Vec3(r,1,r)
        line="Roll through the red ring"
        if math.abs(dist-r)<.44 then hurt(s) end
        if s.think<=0 then s.attack,s.think="watch",.96 end
    end
    pose(o.foe,s.ex,rise+.08,s.ez,0,math.deg(math.atan(dx,dz)),tilt)
    local zoom=s.attack=="rest" and math.min(1,(3.08-s.think)*2.4) or 0
    view(s,(s.x+s.ex)*.18*zoom,12.7-zoom*3.8,5.32-zoom*1.6,-46+zoom*4)
    text(s,nil,line,controls,"HP "..s.hearts.."     THE LANDLORD     "..s.life)
end

function W.walkable(s,x,z)
    local h=s.water
    if h.room==1 then return street(h,x,z) end
    return W.floor(h,x,z)
end
local function camera(s)
    local h=s.water
    if h.room==1 then
        if h.map then
            view(s,0,61,1.6,-89)
        else
            view(s,s.x*.965,7.36,s.z+7.7,-36)
        end
    elseif h.room==2 then view(s,s.x*.94,9.7,s.z+6.5,-50)
    else view(s,s.x*.89,11.6,s.z+5.7,-60) end
end
local function movie(s,act)
    local h,t,o=s.water,s.clock,s.objects
    o.sight.active=false
    local skip="ENTER / A   Skip"
    if h.shot=="town" then
        local a=ease(t/5.2)
        view(s,1.7*(1-a),14.3-7*a,1+22*a,-29-6*a,5*(1-a))
        text(s,"HERON ESTATE",t>2.3 and "JOSH PB   That's my street.\nWhy's it got a tide table?" or nil,skip)
        if act or t>=5.2 then dry(s) end
    elseif h.shot=="tide" then
        local a=ease(t/2.45)
        h.level=h.to==1 and a or 1-a
        view(s,.36,5.9+4*a,h.wheel+4,-33-9*a,0)
        text(s,nil,h.to==1 and "Gold pontoons rising" or "Blue walkways surfacing",skip)
        if act or t>=2.45 then h.level=h.to dry(s) end
    elseif h.shot=="bell" then
        local a=ease(t/2.15)
        view(s,h.bell*24-12+1.3*(1-a),2.51+2.8*a,-7+2*a,9-21*a,25*(1-a))
        pose(o["bell"..h.bell],h.bell*24-12,3.05,-11.35,0,0,54*math.sin(t*7)*(1-a))
        if h.stage==4 and t>=1.6 then
            if h.open==0 then s:sound("rush") end
            h.open=ease((t-1.6)/2)
            view(s,2.6,1.4,-12-h.open*3,13,17)
        end
        text(s,nil,h.stage==4 and "Somewhere, a till opens." or "The other bank answers.",skip)
        if act or t>=(h.stage==4 and 4 or 2.4) then
            h.open=h.stage==4 and 1 or 0
            dry(s)
        end
    else W.shot(s,act) end
end
function W.update(s,dt,act,cancel)
    local o,h=s.objects,s.water
    if h.room==4 then well(s,math.min(.075,dt),act or (cancel and s.phase=="waterLine")) return end
    if h.room==1 then updateTown(s) else W.animate(s,dt) end
    if s.phase=="waterFilm" then movie(s,act) return end
    if s.phase=="waterLine" then
        o.sight.active=false
        if h.rescue then
            local a=ease((s.clock-.34)/.81)
            pose(o.cat,21.85-1.08*a,1.16*a+math.sin(a*math.pi)*.51,2.12,0,-69+43*a)
            pose(o.arm3,.297,1.49,0,-72*a)
            pose(o.arm1,-.297,1.49,0,-72*a)
            view(s,21.6,1.6,6.46,-5,12)
        elseif h.room==1 and near(s,-12,13) then
            view(s,-10.06,1.86,16.3,-8,39)
        else camera(s) end
        text(s,nil,h.who.."\n"..h.lines[h.page],"ENTER / A   Next")
        if act or cancel then
            h.page=h.page+1
            if h.page>#h.lines or cancel then h.rescue=false o.tool1.active=h.stage>0 dry(s)
            else cue(s,h.who=="JOSH PB" and "voice1" or "voice6") end
        end
        return
    end
    if rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    if h.inspect then inspect(s,math.min(.075,dt),act,cancel) return end
    if h.map and act then mapMode(s,false) act=false end
    s.saved=math.max(0,s.saved-dt)
    move(s,math.min(dt,.075),cancel)
    camera(s)
    if h.room==1 then
        if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then mapMode(s,not h.map) end
        town(s,act)
        if h.map then text(s,nil,nil,"TAB / LB   Return",h.level<.5 and "LOW TIDE   Blue boards" or "HIGH TIDE   Gold boards") end
    else W.inside(s,dt,act) end
    if s.water and s.water.map then
        o.pulse.active=true
        pose(o.pulse,s.x,.5,s.z)
        local r=1.32+.29*math.sin(s.time*6)
        o.pulse:getTransform().scale=Vec3(r,1,r)
    end
end
return W
