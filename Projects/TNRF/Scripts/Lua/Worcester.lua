-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Worcester.lua
--  Description: Shared direction for the six Worcester locations, from Severn to Sherriff Street.
-- =====================================================================================================================

local Street=require("StreetJourney")
local Crowd=require("Crowd")
local Courier=require("Courier")
local Worcester={}

-- Each location starts on its own edit point in the original camera and sound timeline.
local Film={}
function Worcester.scene(zone,first,last,nextScene,properties)
    return {properties=properties,onUpdate=Film.onUpdate,onStart=function(self)
        self.zone,self.time,self.last,self.mark=zone,first,last,1
        self.nextScene="Scenes/"..nextScene..".rmscene"
        self.camera=self.gameObject:getTransform()
        local o={}
        self.o=o
        for k,id in pairs(self.properties) do o[k]=assert(rm.scene.findByGuid(id),k) end
        self.courier=Courier.start(o)
        if o.people then self.crowd=Crowd.start(o.people,true) end
        rm.scene.setSmoothRendering(true)
        rm.scene.setRenderBudget(1080,2048)
        self.typeParts={}
        if zone=="street" then
            Street.enter()
            self.streetParts={}
            for _,key in ipairs({"train","taxi","bulb13","rainA","rainB"}) do
                self.streetParts[key]=self.o["via_"..key]:getTransform()
            end
            for _,key in ipairs({"taxiFL","taxiFR","taxiRL","taxiRR"}) do
                self.streetParts[key]=self.o[key]:getTransform()
            end
            for i=1,7 do self.typeParts["cast"..i]=self.o["cast"..i]:getTransform() end
            for _,key in ipairs({"studio","studioName","studioType","studioGame"}) do
                self.typeParts[key]=self.o[key]:getTransform()
            end
            for i=0,8 do self.typeParts["flare"..i]=self.o["flare"..i]:getTransform() end
            self.typeParts.starring=o.starring:getTransform()
        elseif zone=="river" then
            rm.scene.setCinematicLighting(1)
            rm.scene.setFog(Vec3(.016,.034,.072),163,606)
            for _,key in ipairs({"placeA","placeB","spark0","spark1","spark2","spark3","spark4"}) do
                self.typeParts[key]=o[key]:getTransform()
            end
        else
            rm.scene.setCinematicLighting(.886)
            rm.scene.setFog(Vec3(.019,.033,.071),12,(zone=="pub" or zone=="market") and 57 or 99)
        end
        rm.audio.play(o.score)
    end}
end

local rail={
    -- Follow the current. Let the cathedral rise behind the place title.
    {0,-168,4.02,260,-31.8,4.6},
    {6,-164,4.25,254,-31.8,4.6},
    {12,-153,5.61,244,-31.8,3.9},
    {16,-146,6.69,237,-31.8,3.62},
    {16,-146,6.69,237,-31.8,3.62},
    -- A pavement-level view of the inn turns into a profile of the projecting sign.
    {41,1.54,1.48,10.93,11,12},
    {41,1.54,1.48,10.93,11,12},
    {44,-.34,1.69,9.69,0,12},
    {47,-2.55,2.38,7.74,-23,12},
    {50.25,-3.61,3.32,3.22,-60,8},
    {52.6,-3.42,3.69,2.22,-73,4},
    {54,-3.27,3.78,1.83,-80,2},
    -- Queue behind the raised island, turn into the drive lane, settle on the order.
    {54,4.21,1.63,17.27,30,2},
    {56.9,8.04,1.57,11.88,40,2},
    {59.33,9.35,1.58,5.9,42,1},
    {61.84,8.347,1.536,.348,35,1.9},
    {64.22,7.24,1.563,-2.12,42.4,2.7},
    {65.9,7.013,1.604,-2.382,42.5,2.2},
    {67,6.868,1.62,-2.564,42.8,2},
    -- Follow the mooring line. The cottage recedes behind the illuminated nameboard.
    {67,-11.7,2.74,32.95,-10,1},
    {70.41,-7.97,3.13,26.381,-17,-1.5},
    {73.4,-3.73,2.243,20.526,-25,-2.2},
    {76.34,-.427,1.457,16.784,-20,2},
    {78.86,.919,1.5,15.54,-10.8,2.79},
    {80,1.486,1.54,15.644,-4.36,2.32},
    -- Back out from the courtyard. Round the gable beside the letting board.
    {80,101.8156,2.387,-29.27,-118,19},
    {81.85,96.5156,2.441,-27.19,-119,16},
    {83.47,92.0756,2.513,-22.32,-125,10},
    {85.5,87.8856,2.18,-11.51,-134,3},
    {87.37,88.2856,2.08,-5.041,-96,1.5},
    {88.85,88.2356,2.368,-3.173,-79,-0.6},
    -- Pick up the lit third-floor window from Sherriff Street and rise to eye level.
    {90.82,91.2656,3.466,5.16,-64,17},
    {92.53,95.941,6.893,11.992,-40,16},
    {94.53,102.11,9.404,10.03,-20,5.8},
    {96.12,105.19,10.39,5.523,-5,1.67},
    {97,105.97,10.614,3.556,1,0},
    {99.25,106.152,10.614,2.384,4,-2},
    {101.46,106.178,10.625,1.23,4,-4},
    -- Clear the window reveal before curling around the monitor to Marcel's eyeline.
    -- Land a couple of frames early so the queued scene swap holds the portrait.
    {102.52,106.27,10.555,.067,-6,-5},
    {103.16,106.423,10.489,-.51,1,-8},
    {103.57,106.617,10.451,-.794,15,-8},
    {104.4,106.921,10.394,-1.164,52,-6.4},
    {104.94,106.97,10.39,-1.335,70,-5},
    {105,106.97,10.39,-1.335,70,-5}
}
local function sample(i,j,t)
    local a,b=rail[i],rail[i+1]
    local l,r=rail[math.max(1,i-1)],rail[math.min(#rail,i+2)]
    if l[1]==a[1] then l=a end
    if r[1]==b[1] then r=b end
    local h=b[1]-a[1]
    local u=(t-a[1])/h
    if a[j]==b[j] then return a[j] end
    local v=(b[j]-l[j])*h/(b[1]-l[1])
    local w=(r[j]-a[j])*h/(r[1]-a[1])
    if r[j]==b[j] then w=0 end
    return a[j]+u*((1-u)^2*v+u*((3-2*u)*(b[j]-a[j])+(u-1)*w))
end
local function ease(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end
local glints={{8.92,-6.92},{9.56,-1.72},{10.81,4.18},{12.26,-4.52},{13.31,6.48}}
-- The casting rises out of the Severn. Leave it at one world-space mooring so
-- the dolly sees the bronze returns and carries the words below the frame.
local studio={{"studio",-5.62},{"studioName",-2.53},{"studioType",2.12},{"studioGame",6.46}}
-- Individual castings share the same baseline. The courier sweeps right to
-- left, leaving gold in its wake. Split the word around the approaching lens.
local cast={
    {"starring",-2.34,.16},{"cast1",-1.59,.095},{"cast2",-.86,0},{"cast3",-.16,0},
    {"cast4",.43,0},{"cast5",.92,.19},{"cast6",1.51,0},{"cast7",2.36,-.18}
}
local function starring(parts,o,t)
    for i,q in ipairs(cast) do
        local key,x,y=q[1],q[2],q[3]
        local start=19.4+.073*(8-i)
        local side=x<0 and -1 or 1
        local fly=ease((t-21.48+.061*math.abs(x))/.97)
        local active=t>=start and fly<1
        o[key].active=active
        if active then
            local tr=parts[key]
            local u=ease((t-start)/.48)
            local beat=math.max(0,t-start-.26)
            local bounce=.18*math.sin(beat*13)*math.exp(-beat*5)
            local rise=fly*(-2.1+.29*math.abs(x))
            tr.position=Vec3(2.27+x+(side*3.6+.91)*fly,3.94+y+.051*x+bounce+rise-.62*(1-u),
                             23.71+.045*x*x-2*(1-u)+3.62*fly)
            tr.rotation=Quat.fromEuler(6+42*(1-u),-12+83*(1-u)+side*65*fly,3+side*23*fly)
            local r=.04+.96*u
            tr.scale=Vec3(r,r,r)
        end
    end
    -- Reuse the street glints, first as a curved ribbon and then a second
    -- pass across the face of the letters as they settle.
    for i=0,8 do
        local key="flare"..i
        local age=t-19.45-.072*(8-i)
        local shine=t-20.52-i*.092
        local r=.64*(1-ease(math.abs(age)/.42))+.47*(1-ease(math.abs(shine)/.31))
        o[key].active=r>0
        if r>0 then
            local tr=parts[key]
            local x=(i-4)*.666
            tr.position=Vec3(2.27+x,3.96+.052*x+.44*math.sin(x*1.45+age*3)+.41*math.min(age,1),
                             24.12+.045*x*x)
            tr.rotation=Quat.fromEuler(0,-12,age*162)
            tr.scale=Vec3(r*.68,r,r)
        end
    end
end


local function lettering(parts,o,t)
    if o.placeA then
        o.placeA.active=t>=7.1 and t<15.6
        o.placeB.active=o.placeA.active
    end
    -- A large step can cross the entire exit animation.
    if t>=19.4 and (t<22.5 or parts.casting or parts.credit) then
        starring(parts,o,t)
        parts.casting=t<22.5
    end
    -- The courier lights a sequence of enamel letters across the street.
    -- Each casting lifts out of the dolly's path on its own beat.
    if t>=16 and (t<20 or parts.credit) then
        parts.credit=t<20
        for i,q in ipairs(studio) do
            local key,x=q[1],q[2]
            local start=16.12+i*.16
            local leave=18.88+i*.11
            o[key].active=t>=start and t<leave+.57
            if o[key].active then
                local enter=1-ease((t-start)/.54)
                local lift=ease((t-leave)/.57)
                local tr=parts[key]
                local y=4.15+.052*x+.072*math.sin(4*t+i)+lift*6.1-enter*1.68
                tr.position=Vec3(.76*x-.16,y,34.73-.015*x*x)
                tr.scale=Vec3(.76,.94,.9)
                tr.rotation=Quat.fromEuler(-7-61*enter+42*lift,4*x+32*enter,3+17*lift)
            end
        end
        if t<19.4 then
            for i=0,8 do
                local key="flare"..i
                local age=t-16.82-i*.163
                local r=1-ease(math.abs(age)/.31)
                o[key].active=r>0
                if r>0 then
                    local x=-5.65+i*1.41
                    parts[key].position=Vec3(.76*x-.16,4.78+.052*x+.27*math.sin(i*4)+age,35.07-.015*x*x)
                    parts[key].scale=Vec3(.48*r,.81*r,r)
                    parts[key].rotation=Quat.fromEuler(0,0,i*81+age*146)
                end
            end
        end
    end
    if o.placeA and o.placeA.active then
        local rise=ease((t-7.1)/1.74)
        local level=2.8+(t-10)*.34+.065*math.sin(t*2.1)-6.2*(1-rise)-6*ease((t-12.37)/1.5)
        parts.placeA.position=Vec3(-138.93,level+1.86,221.65)
        parts.placeB.position=Vec3(-138.93,level,221.65)
        local angle=-51+5*math.sin((t-9)*.51)
        parts.placeA.rotation=Quat.fromEuler(-10,angle,2)
        parts.placeB.rotation=Quat.fromEuler(-12-23*(1-rise),angle,2)
        for i,cue in ipairs(glints) do
            local key="spark"..(i-1)
            local v=1-ease(math.abs(t-cue[1])/.44)
            o[key].active=v>0
            if v>0 then
                local a=math.rad(angle)
                parts[key].position=Vec3(-138.93+cue[2]*math.cos(a)*.88-.22,level+.85+cue[2]*.03,
                                         221.65-cue[2]*math.sin(a)*.88+.27)
                parts[key].scale=Vec3(v*.65,v*.65,1)
                parts[key].rotation=Quat.fromEuler(0,angle,t*65)
            end
        end
    end
end

local function focus(t,at,lead,tail)
    return 1-ease(math.abs(t-at)/(t<at and lead or tail))
end

function Film:onUpdate(dt)
    if self.finished then return end
    local t=self.time+dt
    self.time=t
    local o=self.o
    local skip=rm.input.wasKeyPressed("Enter") or rm.input.wasKeyPressed("Space") or rm.input.wasGamepadPressed("South")
    -- Both hosts consume a queued scene request on the following update.
    if skip or t>=self.last or (dt<.1 and t+dt>=self.last) then
        self.finished=assert(rm.scene.requestLoad(skip and "Scenes/Flat.rmscene" or self.nextScene,rm.scene.arrival()))
        if skip or t>=self.last then return end
    end
    while self.mark<#rail-1 and t>=rail[self.mark+1][1] do self.mark=self.mark+1 end
    local i=self.mark
    local inStreet=t>=16 and t<41
    local x,y,z,yaw,pitch,taxiZ
    if inStreet then
        x,y,z,yaw,pitch,taxiZ=Street.pose(self.streetParts,(t-16)*1.2)
    else
        x,y,z=sample(i,2,t),sample(i,3,t),sample(i,4,t)
        yaw,pitch=sample(i,5,t),sample(i,6,t)
    end
    local lens=t<16 and .444 or inStreet and .898 or t<54 and .918-.249*ease((t-46)/5)
        or t<67 and .741 or t<80 and .674-.07*ease((t-72)/5)
        or t<97 and 1.039-.277*ease((t-83.82)/3)+.239*ease((t-88.9)/2.22)-.096*ease((t-93)/3.5) or .905
    if t>=41 and t<44 then
        -- Match George's lit fascia to the pub lettering before widening to the whole inn.
        local match=1-ease((t-41)/2.75)
        lens=lens-.52*match
        pitch=pitch-5.1*match
        yaw=yaw-3.8*match
    elseif t>=54 and t<56.9 then
        -- Put the golden arches where the little crown was.
        yaw=yaw-10*(1-ease((t-54)/2.9))
    elseif t>=66 and t<69.5 then
        -- Follow the downstroke of the order board into reflections in the basin.
        pitch=pitch-30*focus(t,67,.91,2.43)
    elseif t>=102.6 then
        lens=.905-.295*ease((t-102.6)/2.34)
    end
    if self.zone=="river" or inStreet then lettering(self.typeParts,o,t) end
    self.gameObject:setProperty("Camera","verticalFov",lens)
    self.camera.position=Vec3(x,y,z)
    local rotation=Quat.fromEuler(pitch,yaw,0)
    self.camera.rotation=rotation
    if self.insideFlight and t>100.8 then
        self.insideFlight(self.courier,t,dt,rotation)
    else
        Courier.fly(self.courier,t,dt,rotation)
    end
    -- Pull the distant lights into focus on the street and again at the two night exteriors.
    -- The close pairs of signs cut on their matching silhouettes.
    local blur=focus(t,16,.39,.79)+.65*focus(t,54,.29,.45)+.63*focus(t,67,.24,.32)+focus(t,80,.36,.72)
    if self.blur~=blur then rm.scene.setLensDefocus(blur) self.blur=blur end
    if self.crowd then Crowd.update(self.crowd,dt,self.zone,taxiZ,x,z) end
    if o.court then o.court.active=t<103.5 end
    if t>=80 then
        o.moon:setProperty("Light","intensity",1.11+1.23*(1-ease(math.abs(t-92.3)*2.57)))
    end
    if t>=41 then
        o.rain.active=t<102.34
        o.rainB.active=t<102.34
        -- The nearest drops stay outside the window as the camera moves into the room.
        local rainZ=t<93 and z-7 or math.max(.38,z-10)
        o.rain:getTransform().position=Vec3(x+.4*math.sin(t),y+6-(t*7.72)%12,rainZ)
        o.rainB:getTransform().position=Vec3(x-.4*math.sin(t),y+6-(t*8.3+6)%12,rainZ)
    end
    local cover=1-ease((t-6)/1.68)
    o.veil.active=cover>0
    if cover>0 then o.veil:setProperty("UiPanel","opacity",cover) end
end
return Worcester
