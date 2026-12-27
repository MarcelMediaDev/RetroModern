-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Show.lua
--  Description: Direct the studio cameras and three live cabinets alongside the continuous mechanical spin.
-- =====================================================================================================================

local Presenter = require("Presenter")
local Payday = require("Payday")
local PinkSlip = require("PinkSlip")
local BlastOff = require("BlastOff")
local Launch = require("LaunchRig")
local Vault = require("Vault")
local booth = require("PaydayRefs")
local Table = require("Broadcast")
local Session = require("ShowSession")
local Audio = require("ShowAudio")
local Spin = require("Spin")
local Reels = require("Reels")
local Rig = require("ReelRig")
assert(Spin.count == Reels.pockets)
local Boards = require("Boards")
local Show = {reloadTransient={"refs"}}
local modes = {auto="wide", wide="close", close="auto"}
local keys = {"Num0","Num1","Num2","Num3","Num4","Num5","Num6","Num7","Num8","Num9"}
local views = {"auto","wide","pink","payday","reels","vault","doors","annex","stage","plan"}
-- A floor view plus shots B to I, reframed for the player's 16:9 sensor.
-- Metres, pitch and yaw in degrees, vertical field of view in radians.
local lenses = {
    wide={-.24,1.66,3.825,-5.8,0,.804},
    close={.2084,2.674,1.752,-6,7,.3926991},
    floor={-2.975,1.75,3.25,-11.5,-11.8,1.147},
    pink={-1.23681,1.61,-1.36126,0,-37.7,.88732},
    stairs={-1.38,1.51,-1.906,1.5,-36,1.09},
    chute={.066,2.94,-3.047,-15,-37.7,.535},
    drop={-1.23681,1.22,-1.36126,0,-37.7,.602},
    collector={0,1.25,0,-54.5,-37.7,.55},
    payday={-3.038,2.08,3.96,-12.23,1.08,.745},
    reels={0,5.1564,3.4255,-38.59,0,.74866},
    vault={-.26,1.44,-2.034,-1.84,26,.984},
    doors={0,1.49,1.68,0,-90,1.12277},
    annex={3.62,1.27,1.62,-4,-90,.97923},
    stage={1.45,16.36,8.52,-56.897,8.015,.76962},
    plan={.12,25,-1.18,-90,0,.50},
}
local studio = {
    loft="442a18ce47f85705b4350fdde98caecd", reels="4900c0363d4257ecb6fe7896050c4a23",
    Vault="4f412aedd5285a3c9a1332b4935b4222", Payday="f4ce3c2bbaab54fd9439f629cfbc2ec5",
    PinkSlip="9dcc6a47053457f3a95dffad56fc14df",
    ball="9d13581af08d5671827dfd868baaa7d1", sign="f5c2c7d268705207aa43dc98ed4e23d6",
}
local screens = {"PinkSlip","Vault","Payday"}
local ids = {
    rotor="3c4f328c2cde5c348a8019a2ef76f133", blade="7e6353c3298f5c0782e20349245e0da2",
    bearing="eb86171b1c2d5e7a8a863987dfdd0ba8", pull="57bc40ad51e65d7eb8cd67d8453580f6",
    settle="9c542f22ea4250609e5ecd50df73f917", recoil="96fbe8d7d8f15c6fba2317d12fa96d4b",
    "442d70eac8215a32844b18d2d029bf36", "aef7704cf2c8515ba943d0c5a64cbc37",
    "82eb7736939251bf96a6a46ec77f0acc", "c53ef05c291a5e8f8d4f41f49d330b97",
    "fee8660224da5ffbba29d58c5b7bde0f", "d9e7ac9da0ed56d7bc97de3296fd1e02",
}

local function bind(self)
    local refs = {}
    for key, guid in pairs(ids) do
        refs[key] = assert(rm.scene.findByGuid(guid), "Missing Crazy Wheel part " .. guid)
    end
    for key, guid in pairs(studio) do
        refs[key] = assert(rm.scene.findByGuid(guid), "Missing studio object " .. key)
    end
    if rm.screen then
        for _, name in ipairs(screens) do
            assert(Boards.open(refs[name],name), "Cannot open " .. name)
        end
    end
    refs.host = Presenter.bind()
    refs.launch = Launch.bind()
    refs.pearl = refs.ball:getTransform()
    refs.marquee = refs.sign:getTransform()
    refs.token = assert(rm.scene.findByGuid(booth.Token))
    refs.plunger = assert(rm.scene.findByGuid(booth.Plunger))
    refs.deck = refs.plunger:getTransform()
    refs.coin = refs.token:getTransform()
    refs.banks = Rig.bind()
    refs.wheel = refs.rotor:getTransform()
    refs.pointer = refs.blade:getTransform()
    refs.camera = self.gameObject:getTransform()
    self.refs = refs
    Table.bind(self)
    Audio.bind(self)
end

local function broadcast(self)
    if not rm.screen then return end
    -- Decouple the documents from the uncapped renderer. Never replay a backlog.
    local refs = self.refs
    local tick = math.floor(self.clock*60)
    if refs.tick == tick then return end
    refs.tick = tick
    for _, name in ipairs(screens) do
        Boards.update(refs[name],name,self.clock,nil,self.bonus,refs.view=="collector")
    end
end

-- The gallery switches between real, fixed sightlines. Keep the spin and the
-- presenter in one shot until the pointer actually needs a dedicated camera.
local function programme(self)
    if self.mode~="auto" then return self.mode end
    if self.pair.running then return self.pair.elapsed < Reels.cut and "reels" or "wide" end
    local p=self.bonus
    if p and p.kind=="blast" then
        local t=p.elapsed
        if t<.90 then return "close" end
        if t<3.15 then return "wide" end
        if t<BlastOff.enter then return "approach" end
        if t<BlastOff.lock+.36 then return "launch" end
        if t<BlastOff.press-.88 then return "podium" end
        if t<BlastOff.press+.42 then return "button" end
        if t<BlastOff.press+3.25 then return "launch" end
        if t<BlastOff.reveal-2.68 then return "orbit" end
        if t<BlastOff.reveal+1.66 then return p.pick==1 and "emerald" or p.pick==2 and "aqua" or "gold" end
        if t<BlastOff.door then return "podium" end
        if t<BlastOff.leave then return "approach" end
        return "wide"
    end
    if p and p.kind=="pink" then
        if p.elapsed<PinkSlip.cut then return "close" end
        if p.elapsed<8.85 then return "stairs" end
        if p.elapsed<PinkSlip.release+.19 then return "chute" end
        if p.elapsed<p.landedAt+.56 then return "drop" end
        return p.elapsed<PinkSlip.leave and "collector" or "wide"
    end
    if p and p.kind=="vault" then
        if p.elapsed<Vault.cut then return "close" end
        return p.elapsed<Vault.leave and "vault" or "wide"
    end
    if p and p.elapsed>=Payday.cut then return "floor" end
    if self.spin.running then
        return self.spin.duration-self.spin.elapsed<=3.65 and "close" or "wide"
    end
    if self.book.locked and self.rest<1.65 then return "close" end
    return "wide"
end

local function direct(self)
    local view,refs = programme(self), self.refs
    local bonus=self.bonus
    if self.mode=="auto" and bonus and bonus.kind=="blast" and bonus.elapsed<Launch.home then
        if not refs.follow then refs.loft.active,refs.reels.active=true,true end
        Launch.fly(refs.camera,self.gameObject,bonus)
        refs.view,refs.follow=view,true
        return
    elseif refs.follow then
        refs.view,refs.follow=nil,nil
    end
    if refs.view==view then return end
    refs.loft.active = view~="stage" and view~="plan" and view~="reels"
    refs.reels.active = view~="plan"
    local lens = lenses[view]
    local yaw = lens[5]
    if view=="chute" then
        -- One locked shot per lane. Look in past the signposts from
        -- the middle of the board so neither upright crosses her face.
        local lane=self.bonus.chute-7
        local offset=math.max(0,-lane-3)*.20-math.max(0,lane-4)*.15
        local x=lane*.13-.05+offset
        yaw=yaw+math.deg(math.atan(offset/1.89))
        local theta=math.rad(lens[5])
        refs.camera.position=Vec3(lens[1]+x*math.cos(theta),lens[2],lens[3]-x*math.sin(theta))
    elseif view=="collector" then
        -- Look over the raised brass lip into the winning bin. Keep the
        -- pearl centred while it rolls out of sight of the front camera.
        local theta=math.rad(lens[5])
        local x=(self.bonus.tray-8)*.11
        refs.camera.position=Vec3(1.22+x*math.cos(theta)+math.sin(theta),lens[2],
                                  -4.54-x*math.sin(theta)+math.cos(theta))
    else
        refs.camera.position = Vec3(lens[1],lens[2],lens[3])
    end
    refs.camera.rotation = Quat.fromEuler(lens[4],yaw,0)
    self.gameObject:setProperty("Camera","verticalFov",lens[6])
    refs.view = view
end

local function start(self)
    -- Each draw is independent. The wheel never rerolls to match the drums.
    self.pocket, self.variation = Reels.draw(self.session and self.session.savedPocket)
    Reels.start(self.pair, math.random(Reels.symbols), math.random(Reels.multipliers))
    Rig.reset(self.refs.banks)
    self.started, self.rest, self.catch = true, 0, false
end

local function preSpin(self, dt)
    local pair = self.pair
    local previous, left, right = pair.elapsed, pair.left.crossed, pair.right.crossed
    local remaining = Reels.update(pair,dt)
    Rig.advance(self.refs.banks,pair,previous,left,right)
    if not pair.running then
        assert(Spin.start(self.spin,self.pocket,self.variation))
        rm.audio.play(self.refs.pull)
        rm.audio.play(self.refs.bearing)
    end
    return remaining
end

-- Sample a cold broadcast only once, after the normal lock acknowledgement.
-- Settle the two drums without replaying old motor, pull and pin sounds.
local function tuneIn(self,elapsed)
    local pair,spin,banks=self.pair,self.spin,self.refs.banks
    Reels.update(pair,Reels.duration)
    banks[1].transform.rotation=Quat.fromEuler(pair.left.angle,0,0)
    banks[2].transform.rotation=Quat.fromEuler(pair.right.angle,0,0)
    assert(Spin.start(spin,self.pocket,self.variation))
    Spin.update(spin,elapsed)
    self.clock=self.clock+Reels.duration+elapsed
    rm.audio.play(self.refs.bearing)
end

local function sound(self, clicks)
    local s, refs = self.spin, self.refs
    local rate = math.abs(s.speed) / Spin.pitch
    local pace = math.min(1, rate/24)
    refs.bearing:setProperty("AudioSource", "volume", .74*self.audio.duck*pace^.65)
    refs.bearing:setProperty("AudioSource", "pitch", .6+.65*pace)
    if clicks > 0 then
        -- One accent per audible frame. A hitch must not stack a backlog of identical transients.
        local pin = refs[1 + ((s.crossed-1) % 6)]
        local final = s.crossed == s.total
        pin:setProperty("AudioSource", "volume", final and .90 or (.86-.18*pace)*self.audio.duck)
        pin:setProperty("AudioSource", "pitch", .94+.11*pace+.012*((s.crossed*7)%5))
        rm.audio.play(pin)
        self.catch = final or rate < 5
    end
    if self.catch and s.elapsed-s.releasedAt >= .04 then
        rm.audio.play(s.crossed == s.total and refs.settle or refs.recoil)
        self.catch = false
    end
    if not s.running then rm.audio.stop(refs.bearing) end
end

-- Pick on the actual cabinet UVs. Exclude the entire click that dismisses a
-- guide, restores the table or changes cameras, even if it covers a safe.
local function safeInput(self,p)
    local refs,h=self.refs,self.refs.hud
    local picking=p.elapsed>=Vault.open and p.elapsed<Vault.lock and not p.pick
        and self.book.stakes[7]>0 and refs.view=="vault" and programme(self)=="vault"
        and not (self.hidden or h.guide or h.blocked)
    if refs.picking~=picking then
        refs.picking=picking
        rm.screen.focus(refs.Vault,picking)
    end
    p.hover=nil
    if not picking then return end
    local x,y,press=rm.screen.input(refs.Vault)
    if x<0 or y<0 or x>=1260 or y>=1512 then return end
    p.hover=1+math.floor(x/140)+9*math.floor(y/126)
    if press and h.pressed and Vault.choose(p,p.hover) then Audio.fx(self,"select",.90) end
end

local function vaultRound(self,p,dt)
    local before=p.elapsed
    local reveal=Vault.update(p,dt)
    if self.session then Session.restore(self,Vault) end
    local now=p.elapsed
    safeInput(self,p)
    -- Play just the newest cue if one long frame crossed several marks.
    if reveal then Table.pay(self) end
    if now<Vault.leave then
        if before<Vault.reveal+1.44 and now>=Vault.reveal+1.44 then Audio.fx(self,"vault_win",.77)
        elseif reveal then Audio.fx(self,"safes",.80)
        elseif before<Vault.lock and now>=Vault.lock then Audio.fx(self,"lock",.94)
        elseif now>=Vault.lock-3 and now<Vault.lock and math.floor(now)>math.floor(before)
            and not p.pick and self.book.stakes[7]>0 then Audio.fx(self,"timer",.88)
        elseif before<Vault.open and now>=Vault.open then Audio.fx(self,"open",.74)
        elseif before<8.5 and now>=8.5 then Audio.fx(self,"shuffle",.81) end
    end
    self.rest=math.max(0,now-Vault.reveal)
end

-- Use one physical peg transient per contact, brightening at the brass
-- dividers. A slow frame consumes earlier contacts without replaying them.
local function pinkRound(self,p,dt)
    local before,hits=p.elapsed,p.hitCount
    local landed=PinkSlip.update(p,dt)
    if landed then Table.pay(self) end
    if before<p.landedAt+.34 and p.elapsed>=p.landedAt+.34 then
        if p.elapsed<PinkSlip.leave then Audio.fx(self,"pink_win",.71) end
    elseif landed then
        Audio.fx(self,"tray",.96)
    elseif p.hitCount>hits then
        local peg=1+(p.hitCount+p.chute)%5
        Audio.fx(self,"peg"..peg,.78+.05*(p.hitCount%3),.96+.03*(p.hitCount%4)+.04*p.hitX)
    elseif before<PinkSlip.release and p.elapsed>=PinkSlip.release then
        Audio.fx(self,"drop",.84)
    elseif before<8.85 and p.elapsed>=8.85 then
        Audio.fx(self,"chute",.91)
    end
    self.rest=math.max(0,p.elapsed-p.landedAt)
end

local function bonusRound(self,dt)
    local p = self.bonus
    local before=p.elapsed
    if p.kind=="blast" then
        local crossed=p.crossed
        local pay=BlastOff.update(p,dt)
        if self.session then Session.restore(self,BlastOff) end
        Launch.sound(self,p,before,crossed)
        if pay then Table.pay(self) end
        self.rest=math.max(0,p.elapsed-BlastOff.reveal)
    elseif p.kind=="pink" then
        pinkRound(self,p,dt)
    elseif p.kind=="vault" then
        vaultRound(self,p,dt)
    elseif p.landed then
        p.elapsed = p.elapsed + dt
        self.rest = self.rest + dt
    elseif Payday.advance(p,dt,self.refs.hud.cue) then
        self.rest = 0
        Table.pay(self)
    elseif before<Payday.press and p.elapsed>=Payday.press and p.elapsed<Payday.press+Payday.flight then
        Audio.fx(self,"remote",.88)
    end
    local step,glass=Presenter.footfall(p,before)
    if glass then
        Audio.fx(self,"glass"..(1+step%3),.63,.97+.02*(step%4))
    elseif step then
        local stairs=p.kind=="pink" and p.elapsed>=5.9 and p.elapsed<PinkSlip.release
        Audio.fx(self,"step"..(1+step%4),stairs and .67 or .50,.96+.03*(step%3))
    end
end

local function token(self)
    local p, refs = self.bonus, self.refs
    local visible = p~=nil and not p.kind and p.elapsed>=Payday.cut
    if refs.visible~=visible then
        refs.visible = visible
        refs.token.active = visible
        refs.plunger.active = visible
    end
    if visible and (refs.pose~=p or not refs.raised or p.launch and not refs.landed) then
        local x,y,z,pitch,height = Payday.pose(p)
        if refs.pose~=p or not refs.raised then
            refs.deck.position = Vec3(-3.86+.101*math.sin(math.rad(16.3)),height,.72+.101*math.cos(math.rad(16.3)))
            refs.raised = height>=.95
        end
        refs.coin.position = Vec3(x,y,z)
        refs.coin.rotation = Quat.fromEuler(pitch,16.3,0)
        refs.pose, refs.landed = p, p.landed
    elseif not visible then
        refs.pose = nil
    end
end

-- Run after the skeleton so the grip and pearl use the same sampled pose.
local function marble(self)
    local p,r=self.bonus,self.refs
    local present=p and p.kind=="pink" and p.elapsed>=PinkSlip.enter and p.elapsed<PinkSlip.leave or false
    if r.onDeck~=present then
        r.onDeck,r.ball.active=present,present
        if not present then r.lift=nil r.marquee.position=Vec3(0,0,0) end
    end
    if not present then return end
    local t=p.elapsed
    local u=math.min(1,math.max(0,(t-5.55)/1.91))
    if u~=r.lift then
        r.marquee.position=Vec3(0,.56*u*u*(3-2*u),0)
        r.lift=u
    end
    local x,y,z
    if t<PinkSlip.release then x,y,z=Presenter.ball(self)
    else x,y,z=PinkSlip.pose(p) end
    r.pearl.position=Vec3(x,y,z)
    local roll=math.max(0,math.min(1,(t-p.landedAt)/.46))
    local travel=math.max(0,math.min(t,p.landedAt)-PinkSlip.release)
    local pitch=travel*475
    local settle=roll*roll*(3-2*roll)
    pitch=pitch+((58-pitch)%180)*settle
    r.pearl.rotation=Quat.fromEuler(pitch,-37.7,24-220*(p.x-(p.chute-7)*.13)+160*settle)
end

function Show:onStart()
    Table.new(self)
    bind(self)
    self.spin = Spin.new()
    self.pair = Reels.new()
    self.started, self.rest = false, 0
    self.mode = "auto"
    self.clock = 0
    Session.connect(self)
end

function Show:onUpdate(dt)
    if not self.refs then bind(self) end
    if self.session and not Session.active(self,dt) then return end
    self.clock = self.clock + dt
    if rm.input.wasKeyPressed("C") then self.mode = modes[self.mode] or "auto" end
    if rm.input.wasKeyPressed("V") then self.mode = self.mode == "floor" and "auto" or "floor" end
    for i, key in ipairs(keys) do
        if rm.input.wasKeyPressed(key) then self.mode = views[i] end
    end
    local s = self.spin
    if not self.bonus and not s.running and not self.pair.running then
        self.rest = self.rest + dt
        if self.pair.factor and self.pair.factor > 1 then Rig.match(self.refs.banks,self.rest) end
    end
    if self.session then
        if not Session.input(self,dt,start) then return end
        if self.session.seek then
            tuneIn(self,self.session.seek)
            self.session.seek=nil
        end
    else
        if Table.input(self,dt) then start(self) end
    end
    if self.bonus then bonusRound(self,dt) end
    local wheelTime = self.pair.running and preSpin(self,dt) or dt
    if s.running then
        local clicks = Spin.update(s, wheelTime)
        self.refs.wheel.rotation = Quat.fromEuler(0, 0, -math.deg(s.angle % (2*math.pi)))
        self.refs.pointer.rotation = Quat.fromEuler(0, 0, math.deg(s.blade))
        sound(self, clicks)
        if not s.running then
            Reels.resolve(self.pair,s.sector)
            local outcome=Reels.outcome(s.sector)
            if self.session and self.session.bonus then
                self.bonus,self.session.bonus = self.session.bonus,nil
            elseif outcome=="Payday" then
                self.bonus = Payday.new()
            elseif outcome=="Pink Slip" then
                self.bonus = PinkSlip.start()
            elseif outcome=="The Vault" then
                self.bonus = Vault.start()
            elseif outcome=="Blast Off" then
                self.bonus = BlastOff.start()
            else
                Table.pay(self)
            end
        end
    end
    token(self)
    direct(self)
    broadcast(self)
    Presenter.update(self)
    Launch.pose(self.refs.launch,self.bonus,self.refs.host,self.mode=="auto",self.mode=="annex")
    marble(self)
    Table.draw(self)
    Audio.update(self,dt,Table.duration)
    if self.session then Session.report(self) end
end

function Show:onBeforeReload()
    return {bonus=self.bonus, book=self.book, left=self.left, feed=self.feed, hidden=self.hidden, volume=self.volume,
            spin=self.spin, pair=self.pair, pocket=self.pocket, variation=self.variation,
            started=self.started, rest=self.rest, catch=self.catch,
            mode=self.mode, clock=self.clock, session=self.session, audio=self.audio}
end

function Show:onAfterReload(previous)
    for key, value in pairs(previous) do self[key] = value end
    self.clock = self.clock or 0
end

function Show:onDestroy()
    if not self.refs then return end
    if self.refs.picking then rm.screen.focus(self.refs.Vault,false) end
    self.refs.token.active = false
    self.refs.ball.active = false
    self.refs.marquee.position = Vec3(0,0,0)
    Launch.stop(self.refs.launch)
    self.refs.plunger.active = false
    Audio.stop(self)
    Table.stop(self)
    Rig.stop(self.refs.banks)
    for key in pairs(ids) do
        if key ~= "rotor" and key ~= "blade" then rm.audio.stop(self.refs[key]) end
    end
end

return Show
