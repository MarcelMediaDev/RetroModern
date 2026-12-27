-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/FrontEnd.lua
--  Description: Directs the studio ident, valley flight and library in a single scene.
-- =====================================================================================================================

local Books = require("Books")
local Director = {
    properties = {
        back = "",
        bolt = "",
        book1 = "",
        book2 = "",
        book3 = "",
        clasp1 = "",
        clasp2 = "",
        clasp3 = "",
        click = "",
        confirm = "",
        cover1 = "",
        cover2 = "",
        cover3 = "",
        empty1 = "",
        empty2 = "",
        empty3 = "",
        focus1 = "",
        focus2 = "",
        focus3 = "",
        hall = "",
        hearth = "",
        erase = "",
        eraseWord = "",
        sureWord = "",
        failWord = "",
        jingle = "",
        lantern = "",
        leaf1 = "",
        leaf2 = "",
        leaf3 = "",
        left = "",
        letters = "",
        memory1 = "",
        memory2 = "",
        memory3 = "",
        outside = "",
        panelA = "",
        panelB = "",
        phNote3 = "",
        rain = "",
        right = "",
        ripples = "",
        room = "",
        rush = "",
        score = "",
        skyLight = "",
        spark = "",
        start = "",
        studio = "",
        thunder = "",
        title = "",
        turn = "",
        wind = "",
        opFire0 = "",
        opFire1 = "",
        opFire2 = "",
        opFire3 = "",
        opFire4 = "",
        opFire5 = "",
        opFire6 = "",
        opFire7 = "",
        opFire8 = "",
        opFire9 = "",
        opFire10 = "",
        opFire11 = "",
        opFire12 = "",
        opFire13 = "",
        opFire14 = "",
        opFire15 = "",
        opFire16 = "",
        opFire17 = "",
        opEmber0 = "",
        opEmber1 = "",
        opKeep = "",
        flare = "",
    }
}

local function keyOrPad(key, button)
    return rm.input.wasKeyPressed(key)
        or (rm.input.wasGamepadPressed and rm.input.wasGamepadPressed(button))
end

local function mix(a, b, weight)
    return a + (b - a) * weight
end

local function ease(t)
    t = math.max(0, math.min(1, t))
    return t * t * (3 - 2 * t)
end

local function target(guid, x, y, z)
    local object = assert(rm.scene.findByGuid(guid), "missing menu prop " .. guid)
    local transform = object:getTransform()
    return {object = object, transform = transform, origin = transform.position, rotation = transform.rotation,
        halfSize = Vec3(x, y, z), hover = 0, attention = 0}
end

-- Ray against a prop's oriented box. Each volume follows its mesh root.
local function rayBox(origin, direction, item)
    local inverse = item.transform.rotation:inverse()
    local start = inverse * (origin - item.transform.position)
    local along = inverse * direction
    local enter, leave = 0, 100
    local pivots = {start.x, start.y, start.z}
    local slopes = {along.x, along.y, along.z}
    local bounds = {item.halfSize.x, item.halfSize.y, item.halfSize.z}
    for axis = 1, 3 do
        local p, d, half = pivots[axis], slopes[axis], bounds[axis]
        if math.abs(d) < 0.00001 then
            if math.abs(p) > half then return nil end
        else
            local a, b = (-half - p) / d, (half - p) / d
            enter = math.max(enter, math.min(a, b))
            leave = math.min(leave, math.max(a, b))
            if enter > leave then return nil end
        end
    end
    return enter
end

local function saturate(t)
    return math.max(0, math.min(1, t))
end

local function span(t, start, duration)
    return ease((t - start) / duration)
end

local function resize(transform, size)
    size = math.max(0.001, size)
    transform.scale = Vec3(size, size, size)
end

local function place(camera, x, y, z, pitch, yaw, roll)
    camera.position = Vec3(x, y, z)
    camera.rotation = Quat.fromEuler(pitch or 0, yaw or 0, roll or 0)
end

-- Cubic Hermite, with metres per second at the joins. The title and library each end at rest.
local function arc(a, b, va, vb, t, duration)
    return mix(a, b, ease(t)) + duration * t * (1 - t) * ((1 - t) * va - t * vb)
end

local function approach(camera, seconds)
    if seconds <= 7 then
        local u = saturate((seconds - 3.25) / 3.75)
        place(camera,arc(0,-3,0,-2,u,3.75),arc(3,2.3,0,1,u,3.75),
            arc(108,72,0,-14,u,3.75),-6*math.sin(u*math.pi),u*4,5*math.sin(u*math.pi))
    else
        local u = saturate((seconds - 7) / 4)
        place(camera,arc(-3,-9,-2,0,u,4),arc(2.3,9,1,0,u,4),
            arc(72,37,-14,0,u,4),5*math.sin(u*math.pi),4*(1-ease(u)),-6*math.sin(u*math.pi))
    end
end

function Director:onStart()
    rm.scene.setRenderBudget(720)
    self.camera = self.gameObject:getTransform()
    self.fov = self.gameObject:getProperty("Camera", "verticalFov")
    self.time, self.trip, self.index = 0, 0, 2
    self.mode = "intro"
    self.objects = {}
    for key, id in pairs(self.properties) do
        if key ~= "click" and key ~= "confirm" and key ~= "rush" and key ~= "thunder" and key ~= "turn" then
            self.objects[key] = assert(rm.scene.findByGuid(id), "Missing reference " .. key)
        end
    end
    local o, p = self.objects, self.properties
    -- Keep the sliding panels between the camera and the near bank.
    local stage=self.objects.studio:getTransform()
    stage.position=Vec3(0,3,105.14)
    stage.scale=Vec3(.22,.22,.22)
    Books.readBooks(self)
    local slot=rm.scene.arrival()
    if slot==4 then
        -- Match the final white frame in the flat, then reveal the playable title.
        self.time=15
        self.pageTint=o.flare:getProperty("UiPanel","color")
        o.flare:setProperty("UiPanel","color",Vec3(1,1,1))
    elseif slot>=1 and slot<=3 then
        self.time,self.music,self.trip,self.index,self.mode=15,true,1,slot,"library"
        self.direction=1
        o.studio.active=false
        o.title.active=false
        o.start.active=false
        rm.audio.stop(o.jingle)
        rm.audio.play(o.hall)
        rm.audio.play(o.wind)
        rm.audio.play(o.score)
    end
    self.letters = {}
    for i, child in ipairs(o.letters:getChildren()) do
        local tr = child:getTransform()
        self.letters[i] = {tr = tr, origin = tr.position}
    end
    self.curtains = o.rain:getChildren()
    self.start = target(p.start,1.85,.59,.45)
    self.items = { target(p.book1,1.27,1.54,.54), target(p.book2,1.27,1.54,.54),
        target(p.book3,1.27,1.54,.54), target(p.back,1.18,.47,.39), target(p.erase,1.48,.47,.39) }
    for i=1,3 do
        local item = self.items[i]
        item.cover = o["cover"..i]:getTransform()
        item.leaf = o["leaf"..i]:getTransform()
        item.clasp = o["clasp"..i]:getTransform()
        item.focus = o["focus"..i]
        item.fold = 0
        o["book"..i].active=false
    end
    if self.mode=="library" then self:fly(0) end
end

function Director:sound(key)
    rm.audio.playOneShot(self.properties[key], self.camera.position, .77, "Effects")
end

function Director:ident()
    local t, o = self.time, self.objects
    -- Submit the valley once behind the closed panels before their first split.
    o.outside.active = t > 3.21 or not self.primed
    self.primed = true
    local split = span(t,3.23,.71)
    o.panelA:getTransform().position = Vec3(-17*split,0,0)
    o.panelB:getTransform().position = Vec3(17*split,0,0)
    for i, letter in ipairs(self.letters) do
        local u = saturate((t-.161*(i-1))/.42)
        local lift = 1-ease(u)+.071*math.sin(math.pi*u*3)
        local side = i <= 5 and -1 or 1
        letter.tr.position = letter.origin + Vec3(side*split*17,lift*7 + split*math.sin(i)*4,split*4)
        letter.tr.rotation = Quat.fromEuler(lift*212,split*180,side*(lift*80+split*170))
    end
    local shine = span(t,2.36,.87)
    local star = o.spark:getTransform()
    star.position = Vec3(-6+12*shine,1.19,.86)
    star.rotation = Quat.fromEuler(0,0,720*shine)
    resize(star,math.sin(math.pi*shine))
end

function Director:weather()
    local t, o = self.time, self.objects
    local cycle = (t - 8.45) % 8.6
    local flash = (1-span(cycle,0,.22)) + .51*span(cycle,.32,.03)*(1-span(cycle,.35,.33))
    if cycle < .9 and not self.rolling and self.trip < .8 then self:sound("thunder") end
    self.rolling = cycle < .9
    o.bolt.active = flash > .26
    o.skyLight:setProperty("Light","intensity",2.19 + 4.6*flash)
    o.opKeep.active=o.outside.active or o.room.active
    if o.outside.active then
        o.ripples:getTransform().position = Vec3(.11*math.cos(t*1.6),0,.38*math.cos(t*1.35))
        o.lantern:setProperty("Light","intensity",27 + 2*math.sin(t*4.7) + math.sin(t*11))
    end
    if o.room.active then
        for i=0,17 do
            local f=o["opFire"..i]:getTransform()
            local flutter=math.sin(t*11+i*7)+.51*math.sin(t*19+i*5)
            f.rotation=Quat.fromEuler(5*flutter,0,14*math.sin(t*4+i*3)+8*flutter)
            f.scale=Vec3(.93-.14*flutter,.94+.24*flutter,1)
        end
        for i=0,1 do
            local tr=o["opEmber"..i]:getTransform()
            tr.position=Vec3(.13*math.sin(t*1.73),.41*math.sin(t*1.23+i),0)
            tr.scale=Vec3(1,1+.061*math.sin(t*.97+i),1)
        end
        o.hearth:setProperty("Light","intensity",55 + 4*math.sin(t*5) + 2*math.sin(t*13))
    end
    o.rain.active = t > 3.5 and self.trip < .81
    if o.rain.active then
        o.rain:getTransform().position = self.camera.position
        for i, obj in ipairs(self.curtains) do
            local y = (t*(12+i*1.2)+i*4)%16
            obj:getTransform().position = Vec3(-y*.25,8-y,0)
        end
    end
end

function Director:titlePose(amount)
    local o = self.objects
    o.title.active = amount > .001
    o.start.active = amount > .61
    local crest = o.title:getTransform()
    resize(crest,amount*.816)
    crest.rotation = Quat.fromEuler(0,(1-amount)*-88,(1-amount)*-24)
    resize(self.start.transform,span(amount,.61,.39))
    self.start.transform.position = self.start.origin + Vec3(0,.065*math.sin(self.time*2.4),self.start.hover*.46)
end

function Director:travel(direction)
    self.mode = "flight"
    self.direction = direction
    self.pressed, self.hovered = nil, nil
    self:sound("rush")
end

function Director:fly(dt)
    local o = self.objects
    self.trip = saturate(self.trip + self.direction*dt/3.6)
    local u = self.trip
    self:titlePose(1-span(u,0,.22))
    -- Keep the room behind closed panes until the facade fills the camera,
    -- including when reversing in mid-flight.
    local door = span(u,.575,.19)
    o.left:getTransform().rotation = Quat.fromEuler(0,108*door,0)
    o.right:getTransform().rotation = Quat.fromEuler(0,-108*door,0)
    o.room.active = u > .52
    for i=1,3 do o["book"..i].active=o.room.active end
    o.back.active = u > .925
    o.outside.active = u < .992
    local z = u < .6 and arc(37,3.2,0,-16,u/.6,.6)
        or arc(3.2,-6,-16,0,(u-.6)/.4,.4)
    local x = -9*(1-span(u,0,.61))
    local y = 9 - 2.1*math.sin(math.pi*span(u,0,.62))
    place(self.camera,x,y,z,4*math.sin(2*math.pi*u),-12*math.sin(math.pi*span(u,0,.74)),7*math.sin(2*math.pi*u))
    local inside = span(u,.61,.26)
    o.wind:setProperty("AudioSource","volume",.23-.206*inside)
    o.score:setProperty("AudioSource","volume",.51*(1-inside))
    o.hall:setProperty("AudioSource","volume",.55*inside)
    if u == 1 then self.mode = "library" end
    if u == 0 then self.mode = "title" end
end

function Director:back()
    if self.armed then
        self.armed,self.index,self.hovered=nil,self.open,nil
        self:sound("click")
    elseif self.open then
        self.index,self.hovered,self.saveError=self.open,nil,nil
        self.open = nil
        self:sound("turn")
    elseif self.mode=="library" then
        self:travel(-1)
    end
end

function Director:activate(i)
    if self.mode=="title" then
        self:travel(1)
    elseif i==5 then
        if not self.open or not self.objects.erase.active or self.saveError then return end
        if not self.armed then
            self.armed,self.index=self.time,4
            self:sound("turn")
        elseif self.time-self.armed>.55 then
            local slot=self.open
            self.armed,self.hovered,self.index=nil,nil,slot
            if rm.save.erase(slot,self.slots[slot].original) then
                self.open=nil
                self.objects.erase.active=false
                Books.readBooks(self)
                self:sound("turn")
            else
                self.saveError=true
            end
        end
    elseif self.armed then
        self:back()
    elseif self.open==i and self.items[i].fold>.75 then
        Books.launch(self,i)
    elseif i==4 then
        self:back()
    elseif self.open then
        self:back()
    else
        self.open, self.index = i, i
        self:sound("turn")
        self:sound("confirm")
    end
end

function Director:controls(confirm, cancel)
    local pointer = rm.input.pointer()
    local hit, nearest
    local library = self.mode=="library"
    if pointer then
        local h = math.tan(self.fov*.5)
        local dir = self.camera.rotation * Vec3(pointer.x*pointer.aspect*h,pointer.y*h,-1)
        for i=1,library and 5 or 1 do
            local item = library and self.items[i] or self.start
            local d = item.object.active and rayBox(self.camera.position,dir,item)
            if d and (not nearest or nearest>d) then hit,nearest = i,d end
        end
        if pointer.down and not self.wasDown then self.pressed = hit end
        if pointer.x ~= self.px or pointer.y ~= self.py or pointer.down then
            if hit and hit~=self.hovered then self:sound("click") end
            self.hovered = hit
        end
        self.px,self.py = pointer.x,pointer.y
        if self.wasDown and not pointer.down then
            local picked = self.pressed
            self.pressed = nil
            if picked and picked==hit then
                self.wasDown = false
                self:activate(hit)
                return
            end
        end
        self.wasDown = pointer.down
    else
        self.hovered, self.wasDown, self.pressed = nil, false, nil
    end
    if library then
        if cancel then self:back() return end
        if self.open then
            if keyOrPad("Down","DpadDown") and self.objects.erase.active then
                self.index,self.hovered=5,nil
                self:sound("click")
                return
            elseif keyOrPad("Up","DpadUp") then
                self.index,self.hovered,self.armed=self.open,nil,nil
                return
            end
            if confirm then self:activate(self.index) return end
        end
        local step = keyOrPad("Left","DpadLeft") and -1 or (keyOrPad("Right","DpadRight") and 1 or 0)
        if step~=0 then
            if self.armed or self.index==5 then
                self.index,self.hovered=self.index==5 and 4 or 5,nil
                self:sound("click")
                return
            end
            self.saveError=nil
            self.index = ((self.hovered or self.index)-1+step)%4+1
            self.open,self.hovered = nil,nil
            self:sound("click")
        end
    end
    if confirm then self:activate(self.hovered or self.index) end
end

function Director:books(dt)
    local t = self.time
    for i,item in ipairs(self.items) do
        local chosen = self.open==i
        local focus = (self.armed and self.index or self.hovered or self.index)==i
        local blend = 1-math.exp(-dt*9)
        item.hover = mix(item.hover,focus and 1 or 0,blend)
        item.attention = mix(item.attention,chosen and 1 or 0,blend)
        if i<4 then
            item.fold = saturate(item.fold + (chosen and 1 or -1)*dt/1.08)
            local a = item.attention
            local angle = span(item.fold,.15,.53)
            local page = span(item.fold,.54,.45)
            local miniature = self.objects["memory"..i]
            if miniature.active then
                local tower = miniature:getTransform()
                resize(tower,page)
                tower.rotation = Quat.fromEuler(0,math.sin(t*1.2)*16,0)
            end
            item.clasp.rotation = Quat.fromEuler(0,span(item.fold,0,.23)*125,0)
            item.cover.rotation = Quat.fromEuler(0,angle*-179,0)
            item.leaf.rotation = Quat.fromEuler(0,page*-154,0)
            item.focus.active = focus and not self.open
            local side = self.open and not chosen and (i<self.open and -1 or 1) or 0
            item.aside = mix(item.aside or 0,side,blend)
            item.transform.position = item.origin + Vec3((1.05-item.origin.x)*a+item.aside*2.58,
                math.sin(t*1.65+i)*.107+.25*item.hover,3.45*a+.25*item.hover-2*math.abs(item.aside))
            item.transform.rotation = Quat.fromEuler(math.sin(t+i)*3,math.sin(t*1.3+i)*6,
                math.sin(t*1.7+i)*3*(1-a))
        else
            item.transform.position = item.origin + Vec3(0,.067*math.sin(t*2),item.hover*.34)
        end
    end
end

function Director:onUpdate(dt)
    local o = self.objects
    local confirm = keyOrPad("Enter","South") or keyOrPad("Space","Start")
    local cancel = keyOrPad("Backspace","East") or rm.input.wasKeyPressed("Escape")
    self.time = self.time + dt
    if self.pageTint then
        local opacity=1-span(self.time,15,.75)
        o.flare.active=opacity>0
        o.flare:setProperty("UiPanel","opacity",opacity)
        if opacity==0 then
            o.flare:setProperty("UiPanel","color",self.pageTint)
            self.pageTint=nil
        end
    end
    if self.mode=="page" then
        Books.page(self,dt,confirm or cancel)
        return
    end
    if self.mode=="intro" then
        if confirm or cancel or (rm.input.pointer() or {}).down then
            self.time = 15
            self.wasDown = true
        end
        if self.time<4 then self:ident() end
        if self.time>=4 and not self.music then
            o.studio.active=false
            o.outside.active=true
            rm.audio.stop(o.jingle)
            o.hall:setProperty("AudioSource","volume",0)
            rm.audio.play(o.wind)
            rm.audio.play(o.score)
            rm.audio.play(o.hall)
            self.music=true
        end
        approach(self.camera,self.time)
        self:titlePose(span(self.time,11,3.94))
        if self.time>=15 then self.mode="title" end
    elseif self.mode=="flight" then
        if cancel then self.direction=-1 end
        self:fly(dt)
    else
        self:controls(confirm,cancel)
        self.start.hover=mix(self.start.hover,self.hovered==1 and 1 or 0,1-math.exp(-dt*9))
        if self.mode=="title" then self:titlePose(1) end
    end
    if self.mode=="page" then return end
    if o.room.active then self:books(dt) end
    local slot=self.open and self.slots[self.open]
    o.erase.active=slot~=nil and self.items[self.open].fold>.75 and (self.saveError or slot.chapter~=nil)
    o.eraseWord.active=not self.armed and not self.saveError
    o.sureWord.active=self.armed~=nil
    o.failWord.active=self.saveError==true
    self:weather()
end

return Director
