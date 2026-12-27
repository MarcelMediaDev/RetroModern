-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Flat.lua
--  Description: The Draw. Hand the camera to Marcel, explore the flat and follow the delivery across both devices.
-- =====================================================================================================================

local WebBook=require("WebBook")
local Screen=require("FlatScreen")
local Pocket=require("Pocket")
local Desktop=require("AfterHours")
local Chapter=require("ChapterReveal")
local Flat={reloadTransient={"u","mobile"},properties={
    holding="",display="",phone="",glass="",layers="",art="",lamp="",desk="",pendant="",ping="",tap="",weather="",step="",sting="",rain="",rainB="",exterior="",equipment="",
    marcel="",keys="",grip="",liquid="",head="",body="",foreL="",foreR="",chapter="",draw="",chair="",mug="",drawer="",door="",
    cherub="",wingL="",wingR="",finL="",finR="",aura="",towerDark="",standby=""
}}
local sin,cos,min,max=math.sin,math.cos,math.min,math.max
local key,pad=rm.input.wasKeyPressed,rm.input.wasGamepadPressed
local function ease(t)
    t=min(1,max(0,t))
    return t*t*(3-2*t)
end
local function turn(from,to)
    return (to-from+180)%360-180
end

-- Ground plan in metres east of X=104 and south of the window. Rectangles include
-- shoulder clearance. Keep the opening beside the printer clear for the door swing.
local solids={
    {.38,2.414,3.073,5.34}, {.74,1.54,2.626,3.28}, -- alcove bed and bedside cabinet
    {.38,1.461,.73,2.32}, {1.257,2.13,.25,1.249}, -- printer chest, dining chair
    {1.79,2.86,.96,2.09}, {2.45,3.52,.30,2.40}, -- withdrawn chair and desk
    {3.18,3.64,.20,2.87}, {3.25,3.65,3.33,5.98}, {2.32,3.5,3.51,6.04},
    {2.51,3.23,3.15,3.58},
    {.36,2.46,4.65,5.96}, {2.24,2.58,5.79,6.43}, {2.24,2.58,7.15,7.85},
    {.32,.99,6.0,7.72}, {1.68,2.46,7.14,7.81},
    {4.79,5.94,.58,1.99}, {6.12,7.71,.47,2.37}, {3.38,3.98,.42,2.44},
    {4.85,6.59,2.85,4.59},
    {6.78,7.85,4.33,7.79}, {5.01,7.86,6.84,7.87}
}
local function clear(x,d)
    if x<.64 or x>7.34 or d<.54 or d>7.41 then return false end
    for _,r in ipairs(solids) do
        if x>r[1] and x<r[2] and d>r[3] and d<r[4] then return false end
    end
    return true
end

local function look(s,dt)
    local mx,my=rm.input.mouseDelta()
    local rx,ry=rm.input.rightStick()
    if rx*rx+ry*ry<.035 then rx,ry=0,0 end
    local held=rm.input.isKeyDown
    if held("Left") then rx=-1 elseif held("Right") then rx=1 end
    if held("Up") then ry=-1 elseif held("Down") then ry=1 end
    s.yaw=(s.yaw-mx*.129-rx*dt*121+180)%360-180
    s.pitch=max(-73,min(70,s.pitch-my*.129-ry*dt*92))
end

local function move(s,dt)
    local held=rm.input.isKeyDown
    local right,forward=rm.input.leftStick()
    forward=-forward
    if held("W") then forward=1 elseif held("S") then forward=-1 end
    if held("D") then right=1 elseif held("A") then right=-1 end
    local length=math.sqrt(right*right+forward*forward)
    local step=length>.18 and dt*1.83/max(1,length) or 0
    local angle=math.rad(s.yaw)
    local dx=(right*cos(angle)-forward*sin(angle))*step
    local dd=(forward*cos(angle)+right*sin(angle))*step
    local x,d=s.x,s.d
    if clear(x+dx,d) then s.x=x+dx end
    if clear(s.x,d+dd) then s.d=d+dd end
    local metres=math.sqrt((s.x-x)^2+(s.d-d)^2)
    local before=s.stride
    s.stride=(s.stride+metres)%.68
    if s.stride<before then
        s.o.step:setProperty("AudioSource","pitch",1+.081*sin(s.clock*13))
        s.u.sound("step")
    end
    s.bob=s.bob+(min(1,metres/max(.001,dt*1.6))-s.bob)*min(1,dt*11)
end

-- The street is only visible through the two glazed openings. Test the farthest corner of
-- each rectangle against each inward plane, keeping partial and grazing views. Coordinates
-- include the window reveals and a little slack for the PS1 Widescreen pixel grid.
local halfHeight=math.tan(1.17*.5)
local halfWidth=halfHeight*427/240
local planes,eye,forward,switch,pull,button,caseCorner,handleWrist,mouth
-- Engine constructors are only available once a reload has committed.
local function landmarks()
    planes={Vec3(0,0,-1),Vec3(1,0,-halfWidth),Vec3(-1,0,-halfWidth),
            Vec3(0,1,-halfHeight),Vec3(0,-1,-halfHeight)}
    eye=Vec3(106.51,10.355,-1.52)
    forward=Vec3(0,0,-1)
    switch=Vec3(107.34,10.35,-2.52)
    pull=Vec3(104.97,10.05,-1.52)
    -- The top switch is hidden behind the case corner when seated.
    button=Vec3(106.779,9.626,-.786)
    caseCorner=Vec3(106.915,9.535,-.83)
    handleWrist=Vec3(-.072,.056,-.088)
    mouth=eye+Vec3(.139,-.142,-.018)
end

local function seesStreet(p,rotation)
    local study=p.z<=-2.60 or p.x<=107.54
    local lounge=p.z<=-2.60 or p.x>=107.31
    for _,plane in ipairs(planes) do
        local n=rotation*plane
        local yz=n.y*((n.y>0 and 11.66 or 9.16)-p.y)+n.z*(-.118-p.z)
        study=study and yz+n.x*((n.x>0 and 106.74 or 105.13)-p.x)>=-.04
        lounge=lounge and yz+n.x*((n.x>0 and 110.74 or 108.21)-p.x)>=-.04
        if not study and not lounge then return false end
    end
    return true
end

local function camera(s,p,pitch,yaw,fov,roll)
    s.cam.position=p
    s.cam.rotation=Quat.fromEuler(pitch,yaw,roll or 0)
    if s.fov~=fov then
        s.fov=fov
        s.gameObject:setProperty("Camera","verticalFov",fov)
    end
end

local function seated(s)
    s.mode,s.yaw,s.pitch,s.lean="seated",-90,-20,0
    s.o.head.active=false
    s.o.marcel.active=true
    camera(s,eye,s.pitch,s.yaw,1.17)
end


function Flat:onStart()
    landmarks()
    self.cam=self.gameObject:getTransform()
    self.o={}
    for k,id in pairs(self.properties) do self.o[k]=assert(rm.scene.findByGuid(id),k) end
    self.net=WebBook.open()
    self.u,self.mobile=Screen.start(self.o)
    self.handset=self.o.phone:getTransform()
    self.rest,self.faceUp=self.handset.position,self.handset.rotation
    self.raised=0
    self.x,self.d,self.yaw,self.pitch=1.80,2.99,-90,-20
    self.chair=self.o.chair:getTransform()
    self.chairHome,self.chairRotation=self.chair.position,self.chair.rotation
    self.mug=self.o.mug:getTransform()
    self.mugHome,self.mugRotation=self.mug.position,self.mug.rotation
    self.arm=self.o.foreL:getTransform()
    self.elbow=self.arm.position
    self.elbowWorld=self.o.marcel:getTransform().position+self.elbow
    self.hand=self.o.keys:getTransform()
    self.wrist=self.hand.position
    self.coffee=self.o.liquid:getTransform()
    self.drawer=self.o.drawer:getTransform()
    self.drawerHome,self.extension,self.drawerOpen=self.drawer.position,0,false
    self.door=self.o.door:getTransform()
    self.closed,self.swing,self.doorOpen=self.door.rotation,0,false
    self.rain,self.rainB=self.o.rain:getTransform(),self.o.rainB:getTransform()
    self.courier={}
    for _,part in ipairs({"cherub","wingL","wingR","finL","finR","aura"}) do
        self.courier[part]=self.o[part]:getTransform()
    end
    self.clock,self.stride,self.bob,self.hold=0,0,0,0
    self.mode="chapter"
    rm.scene.setCinematicLighting(.88)
    rm.scene.clearFog()
    self.u.sound("weather")
    self.u.sound("sting")
    Desktop.idle(self,self.u)
    Pocket.idle(self,self.mobile)
    Chapter.start(self)
end

-- The signed receipt releases the courier from the display into the space over the desk.
local function deliver(s,dt)
    if not s.delivery then
        s.delivery=0
        s.o.cherub.active=true
        s.o.aura.active=true
    end
    s.delivery=s.delivery+dt
    local t,c=s.delivery,s.courier
    local fly=ease(t/1.52)
    local scale=.095*ease(t/.48)
    c.cherub.position=Vec3(107.09-.19*fly,10.22+.25*fly+.06*sin(math.pi*fly)+.029*sin(3*t),
                            -1.52-.23*fly+.045*sin(t*1.6))
    c.cherub.rotation=Quat.fromEuler(6*sin(t*2.5),-90-24*fly+14*sin(t*1.46),9*sin(t*3))
    c.cherub.scale=Vec3(scale,scale,scale)
    c.aura.position=c.cherub.position
    local flap,beat=sin(t*19),sin(t*19-.91)
    c.wingL.rotation=Quat.fromEuler(0,-21-20*flap,-17*flap)
    c.wingR.rotation=Quat.fromEuler(0,21+20*flap,17*flap)
    c.finL.rotation=Quat.fromEuler(0,-19-17*beat,16*beat)
    c.finR.rotation=Quat.fromEuler(0,19+17*beat,-16*beat)
end

local function looking(s,target)
    return (s.cam.rotation*forward):dot((target-s.cam.position):normalized())
end

local function nearby(s)
    if s.x>3.12 and s.x<4.84 and s.d>6.52 then return "exit" end
    if s.x>4.17 and s.x<6.78 and s.d>2.33 and s.d<5.12 then return "pendant" end
    if s.x<2.06 and s.d>.56 and s.d<3.03 and looking(s,pull)>.94 then return "drawer" end
    if s.x>1.6 and s.x<3.12 and s.d<1.6 and looking(s,button)>.96 then return "power" end
    if s.x>3.19 or s.d>3.51 then return end
    if s.x>2.29 and looking(s,switch)>.65 then return "lamp" end
    return "sit"
end

local function fittings(s,dt)
    if s.extension~=(s.drawerOpen and 1 or 0) then
        s.extension=max(0,min(1,s.extension+dt*(s.drawerOpen and 2.35 or -3.1)))
        s.drawer.position=s.drawerHome+Vec3(.27*ease(s.extension),0,0)
    end
    -- Enter the door's approach zone early enough for the leading edge to
    -- clear the walking line. A wider closing zone prevents reversals mid-step.
    local slack=s.doorOpen and .18 or 0
    if s.mode~="phone" then
        s.doorOpen=s.mode=="walk" and s.x>1.89-slack and s.x<4.62+slack
                   and s.d>2.05-slack and s.d<3.68+slack
    end
    if s.swing~=(s.doorOpen and 1 or 0) then
        s.swing=max(0,min(1,s.swing+dt*(s.doorOpen and 3.15 or -1.65)))
        s.door.rotation=Quat.fromEuler(0,-90*ease(s.swing),0)*s.closed
    end
end

-- Clear the desk before pivoting towards the door. Roll the chair back first,
-- step out on the door side and let the second step clear the footboard.
local function changePosture(s,mode)
    s.mode,s.motion=mode,0
    s.startEye,s.startFov=s.cam.position,s.fov
    s.lean,s.bob=0,0
    if mode=="stand" then
        s.x,s.d=1.80,2.99
    end
end

local function posture(s,dt)
    local rise=s.mode=="stand"
    local t=min(1,s.motion+dt/1.14)
    local walkAmount=rise and t or 1-t
    if s.o.marcel.active~=(walkAmount<.115) then s.o.marcel.active=walkAmount<.115 end
    local chair=ease(walkAmount/.42)
    s.chair.position=s.chairHome+Vec3(-.105,0,0)*chair
    s.chair.rotation=Quat.fromEuler(0,22*chair,0)*s.chairRotation
    local lift=ease((walkAmount-.16)/.55)
    local step=ease((walkAmount-.32)/.68)
    local seat=rise and s.startEye or eye
    local ground=rise and Vec3(104+s.x,10.765,-s.d) or s.startEye
    local p=Vec3(seat.x+(ground.x-seat.x)*step-.082*sin(math.pi*chair),
                 seat.y+.41*lift-.048*sin(math.pi*chair),
                 seat.z+(ground.z-seat.z)*ease((walkAmount-.14)/.86))
    local a=ease(t)
    camera(s,p,s.pitch+((rise and -7 or -20)-s.pitch)*a-8*sin(math.pi*lift),
           s.yaw+turn(s.yaw,rise and 176 or -90)*a,s.startFov+(1.17-s.startFov)*a,1.5*sin(math.pi*step))
    if t>=.65 and s.motion<.65 then s.u.sound("step") end
    s.motion=t
    if t>=1 then
        if rise then
            s.yaw,s.pitch,s.mode=176,-7,"walk"
        else
            seated(s)
        end
    end
end

-- The closed hand is a child of the mug. Work back from its wrist to
-- the elbow, keeping the fingers on the handle through the entire sip.
local function drink(s,dt)
    s.motion=s.motion+dt
    local t=s.motion
    local reach=ease(t/.36)*(1-ease((t-2.09)/.36))
    local lift=ease((t-.38)/.65)*(1-ease((t-1.46)/.61))
    local tip=ease((t-.95)/.26)*(1-ease((t-1.32)/.22))
    local glance=ease(t/.43)*(1-ease((t-1.98)/.47))
    local carrying=t>=.32 and t<2.12
    if s.o.grip.active~=carrying then
        s.o.grip.active=carrying
        s.o.keys.active=not carrying
    end

    local tilt=24*tip
    local rotation=Quat.fromEuler(0,0,tilt)
    local arc=4*lift*(1-lift)
    local cup=s.mugHome+(mouth-s.mugHome)*lift+Vec3(-.026*tip,.044*arc+.01*tip,-.044*arc)
    s.mug.position=cup
    s.mug.rotation=rotation*s.mugRotation
    -- The horizontal coffee surface intersects a tilted cup in an ellipse.
    s.coffee.rotation=rotation:inverse()
    s.coffee.scale=Vec3(1/cos(math.rad(tilt)),1,1)

    local wrist=cup+rotation*handleWrist-s.elbowWorld
    local bend=Quat.fromEuler(0,58*reach-76*lift,0)*Quat.fromEuler(0,0,57*lift)
    local target=s.wrist+(wrist-s.wrist)*reach+Vec3(0,.049,-.066)*sin(math.pi*reach)
    s.arm.position=s.elbow+target-bend*s.wrist
    s.arm.rotation=bend
    s.hand.rotation=bend:inverse()*Quat.fromEuler(-84*reach,0,0)
    camera(s,s.startEye+(eye-s.startEye)*glance,
           s.pitch+(-33-s.pitch)*glance+lift*14+tip*8,
           s.yaw+turn(s.yaw,-54)*glance-34*lift,s.startFov)
    if t>=2.45 then
        s.mode="seated"
    end
    if t>=2.07 and t-dt<2.07 then s.u.sound("tap") end
end

local function focus(s,dt)
    local opening=s.mode=="focus"
    s.zoom=max(0,min(1,s.zoom+dt*(opening and 2.3 or -3.2)))
    local a=ease(s.zoom)
    camera(s,s.startEye+(Vec3(106.51,10.22,-1.52)-s.startEye)*a,
           s.pitch+(0-s.pitch)*a,s.yaw+turn(s.yaw,-90)*a,s.startFov+(.724-s.startFov)*a)
    if s.zoom==1 then
        s.mode="computer"
        Desktop.open(s)
        rm.scene.captureMouse(false)
    elseif s.zoom==0 then
        s.mode="seated"
    end
end

-- Apply the PC's pending background time before a power change starts its clock.
local function settle(s)
    Desktop.idle(s,s.u,s.deskElapsed or 0)
    s.deskElapsed=0
end

-- The baked tower lights and monitor LED follow the PC. The screen light keeps
-- the portrait's performance until it has settled, then follows the panel.
local function hardware(s,dt)
    local tower,standby,glow=Desktop.hardware(s)
    if s.o.towerDark.active==tower then s.o.towerDark.active=not tower end
    if s.o.standby.active~=standby then s.o.standby.active=standby end
    if s.mode=="chapter" and s.revealTime<3.96 then return end
    local target=.7*glow
    local light=s.screenLight or .7
    light=light+(target-light)*(1-math.exp(-7*dt))
    if math.abs(target-light)<.002 then light=target end
    if light~=s.screenLight or s.mode=="chapter" then
        s.screenLight=light
        s.o.desk:setProperty("Light","intensity",light)
    end
end

local function explore(s,dt)
    local sitting=s.mode=="seated"
    look(s,dt)
    local use=key("E") or pad("South") or rm.input.wasMousePressed("Left")
    local action
    if sitting then
        local _,stick=rm.input.leftStick()
        local lean=rm.input.isKeyDown("W") or rm.input.isMouseDown("Right") or stick<-.4
        s.lean=s.lean+((lean and 1 or 0)-s.lean)*(1-math.exp(-10*dt))
        -- Lean from the hips towards the desk, keeping the lens clear of
        -- Marcel's neck even when looking down or over either shoulder.
        camera(s,eye+Vec3(.105,-.024,0)*s.lean,s.pitch,s.yaw,1.17-.24*s.lean)
        if stick<.3 then s.stickReady=true end
        if key("S") or key("Space") or (stick>.68 and s.stickReady) then
            s.stickReady=false
            action="stand"
        elseif key("M") or pad("West") or (use and looking(s,s.mugHome)>.956) then
            action="drink"
        elseif use and looking(s,caseCorner)>.95 then
            action="power"
        elseif use then
            action=math.abs(turn(s.yaw,-90))<74 and "focus" or "stand"
        end
    else
        move(s,dt)
        local bob=.016*sin(s.stride*math.pi/.34)*s.bob
        camera(s,Vec3(104+s.x,10.765+bob,-s.d),s.pitch,s.yaw,1.17)
        if use then action=nearby(s) end
    end

    -- Putting away a device never starts a return to title on the same press.
    local held=rm.input.isKeyDown("Backspace") or rm.input.isGamepadDown("East")
    if not held then s.releaseBack=false end
    s.hold=held and not s.releaseBack and s.hold+dt or 0
    if action=="exit" and s.net.data.delivery=="arrived" then
        s.net.data.delivery="collected"
        WebBook.notice(s.net,"ParcelForceful","Handed to resident. We took a photo of our own shoe as proof.","parcel")
        WebBook.commit(s.net)
        s.u.sound("ping")
        return
    end
    if s.hold>=.85 or action=="exit" then
        rm.scene.requestLoad("Scenes/Title.rmscene",4)
        return
    end
    if key("Tab") or pad("North") then
        rm.scene.captureMouse(false)
        s.returnMode,s.mode=s.mode,"phone"
        s.u.sound("tap")
    elseif action=="sit" or action=="stand" then
        changePosture(s,action)
    elseif action=="focus" or action=="drink" then
        s.startEye,s.startFov=s.cam.position,s.fov
        s.mode,s.motion,s.zoom=action,0,0
        if action=="focus" then s.u.sound("tap") end
    elseif action=="drawer" then
        s.drawerOpen=not s.drawerOpen
        s.u.sound("tap")
    elseif action=="power" then
        settle(s)
        Desktop.power(s)
        s.u.sound("tap")
    elseif action then
        s.o[action].active=not s.o[action].active
        s.u.sound("tap")
    end
end

-- A 155 mm handset, lifted into focus independently of the monitor.
local function handset(s,dt)
    local open=s.mode=="phone"
    local before=s.raised
    s.raised=max(0,min(1,before+dt*(open and 3.55 or -4.8)))
    if (before==0)~=(s.raised==0) then
        s.o.holding.active=s.raised>0
        s.o.foreR.active=s.raised==0
    end
    if s.raised==0 then
        if before>0 then s.handset.position,s.handset.rotation=s.rest,s.faceUp end
        return
    end
    local a=ease(s.raised)
    local rotation=s.cam.rotation
    local depth=.087/math.tan(s.fov*.5)+.006
    local drift=.00052*sin(s.clock*1.36)
    local p=Vec3(.018+.033*(1-a)+drift,-.002-.196*(1-a)+.00066*sin(s.clock*2),-depth-.035*(1-a))
    s.handset.position=s.cam.position+rotation*p
    s.handset.rotation=rotation*Quat.fromEuler(-3-24*(1-a),-6,1.5+12*(1-a)+drift*460)
end

function Flat:onUpdate(dt)
    if not self.u then
        landmarks()
        self.u,self.mobile=Screen.bind(self.o)
        Desktop.rebind(self)
    end
    self.clock=self.clock+dt
    local u=self.u
    WebBook.tick(self,dt)
    local desktopVisible=false
    -- Device focus routes input only. The monitor keeps its detail while seated or walking.
    local desk=self.mode=="computer" or self.mode=="focus" or self.mode=="unfocus"
    u.begin(desk)
    self.mobile.begin(self.mode=="phone" or (not desk and self.raised>0))
    local wasPhone=self.mode=="phone"
    local wasDesktop=self.mode=="computer"
    if self.mode=="chapter" then
        local done=Chapter.update(self,dt)
        -- The courier's last flash trips the supply. Studio is lost with the picture.
        if not self.tripped and self.revealTime>=.56 then
            self.tripped=true
            settle(self)
            Desktop.trip(self)
        end
        if done then
            seated(self)
            rm.scene.captureMouse(true)
        end
    elseif self.mode=="walk" or self.mode=="seated" then
        explore(self,min(dt,.085))
    elseif self.mode=="sit" or self.mode=="stand" then
        posture(self,dt)
    elseif self.mode=="drink" then
        drink(self,dt)
    elseif self.mode=="focus" or self.mode=="unfocus" then
        focus(self,dt)
    elseif self.mode=="phone" then
        if key("Tab") or pad("North") or Pocket.update(self,dt,self.mobile,true) then
            self.mode=self.returnMode
            self.releaseBack=true
            rm.scene.captureMouse(true)
        end
    elseif self.mode=="computer" then
        if Desktop.update(self,dt,u) then
            self.mode="unfocus"
            self.releaseBack=true
            rm.scene.captureMouse(true)
        else
            desktopVisible=true
        end
    end
    if self.accepted and (self.delivery or self.mode=="seated") then deliver(self,dt) end
    fittings(self,dt)
    local p=self.cam.position
    -- The solid study partition ends before the doorway.
    local behindWall=p.x>107.54 and p.z> -2.60
    local equipment=not behindWall
    if equipment~=self.equipmentVisible then
        self.equipmentVisible=equipment
        self.o.equipment.active=equipment
    end
    local visible=not desktopVisible and seesStreet(p,self.cam.rotation)
    if visible~=self.streetVisible then
        self.streetVisible=visible
        self.o.exterior.active=visible
        self.o.rain.active=visible
        self.o.rainB.active=visible
    end
    if visible then
        self.rain.position=Vec3(108,16.7-(self.clock*7.72)%12,.43)
        self.rainB.position=Vec3(108,16.7-(self.clock*8.3+6)%12,.6)
    end
    if self.mode~="phone" then
        if not wasPhone and self.mode~="chapter" then Pocket.update(self,dt,self.mobile,false) end
        Pocket.idle(self,self.mobile)
    elseif not wasPhone then
        Pocket.update(self,0,self.mobile,true)
    end
    handset(self,dt)
    -- Advance background work once a second and settle the remainder on focus.
    -- Power changes stay on the monitor, so they advance every frame.
    if not wasDesktop then
        self.deskElapsed=(self.deskElapsed or 0)+dt
        if self.deskElapsed>=1 or self.mode=="computer" or Desktop.busy(self) then
            Desktop.idle(self,u,self.deskElapsed)
            self.deskElapsed=0
        end
    elseif self.mode~="computer" then
        Desktop.idle(self,u)
    end
    hardware(self,dt)
end
return Flat
