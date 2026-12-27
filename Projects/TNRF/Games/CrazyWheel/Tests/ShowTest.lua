-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/ShowTest.lua
--  Description: Exercise Crazy Wheel's camera, spin controls, sound cues and reload callbacks without a running host.
-- =====================================================================================================================

package.path = "Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;" .. package.path
math.randomseed(365)
local objects, key, mouse, pointer
local focused, screenX, screenY
local vector = {__sub=function(a,b) return Vec3(a.x-b.x,a.y-b.y,a.z-b.z) end}
vector.__add=function(a,b) return Vec3(a.x+b.x,a.y+b.y,a.z+b.z) end
function Vec3(x,y,z) return setmetatable({x=x,y=y,z=z},vector) end
-- Keep pose data observable for controller checks. Native review covers world rotations.
local quaternion = {__mul=function(a,b) return b end}
Quat = {fromEuler=function(x,y,z)
    return setmetatable({x=x,y=y,z=z,inverse=function(self) return self end},quaternion)
end}
local function object(id)
    local transform = {worldPosition=function(self) return self.position end,position=Vec3(0, 0, 0), rotation=Quat.fromEuler(0, 0, 0)}
    return {guid=id, plays=0, getTransform=function() return transform end,
        setProperty=function(o, component, name, value)
            if component == "Camera" then
                assert(name == "verticalFov" and value > 0 and value < math.pi)
                o.fov = value
                return
            end
            if component:sub(1,2)=="Ui" then
                o[name]=value
                return
            end
            assert(component == "AudioSource")
            assert(name == "volume" and value >= 0 and value <= 1 or name == "pitch" and value > 0)
            o[name] = value
        end}
end
local function find(id)
    assert(#id == 32 and id:match("^%x+$"))
    if not objects[id] then objects[id] = object(id) end
    return objects[id]
end
rm = {
    scene={findByGuid=find},
    screen={
        open=function(o,path,w,h)
            assert(path=="Boards/board.rml" and w>0 and h>0)
            o.size, o.moves = w*h, 0
            return true
        end,
        focus=function(o,enabled)
            assert(o.size==1260*1512, "only the Vault should capture cabinet input")
            if enabled then focused=o elseif focused==o then focused=nil end
        end,
        input=function(o)
            if o~=focused or not screenX then return -1,-1,false,"" end
            return screenX,screenY,mouse=="Left",""
        end,
        show=function(o,markup)
            assert(o.size and markup:find(".png",1,true))
            o.markup = markup
            return true
        end,
        place=function(o,id,x,y,sx,sy)
            assert(o.markup:find('id="'..id..'"',1,true) and x and y and sx>0 and sy>0)
            o.moves = o.moves+1
            return true
        end
    },
    input={pointer=function() return pointer end, wasKeyPressed=function(k) return key == k end, wasMousePressed=function(b) return mouse == b end},
    audio={
        play=function(o) o.playing, o.plays = true, o.plays + 1 end,
        stop=function(o) o.playing = false end
    }
}
local Show = require("Show")
local Blast = require("BlastOff")

-- Like ScriptWorld, withhold the camera and bindings until both migration
-- callbacks have finished. The replacement runs without a second onStart.
local function reload(s)
    local api, camera, refs = rm, s.gameObject, s.refs
    local reelTime, pocket = s.pair.elapsed, s.pocket
    local elapsed, target = s.spin.elapsed, s.spin.target
    for _, field in ipairs(Show.reloadTransient or {}) do
        if field == "refs" then refs = nil end
        s[field] = nil
    end
    rm, s.gameObject, s.refs = nil, nil, nil
    local state = Show.onBeforeReload(s)
    if s.bonus and s.bonus.kind then
        assert(state.bonus and state.bonus.elapsed==s.bonus.elapsed)
        s.bonus=nil
    end
    Show.onAfterReload(s, state)
    rm, s.gameObject, s.refs = api, camera, refs
    assert(s.spin.elapsed == elapsed and s.spin.target == target and (s.spin.running or s.pair.running or s.bonus))
    assert(s.pair.elapsed == reelTime and s.pocket == pocket)
end

local function test(fps)
    objects = {}
    local s = setmetatable({gameObject=object("camera"), properties=Show.properties or {}}, {__index=Show})
    local camera = s.gameObject:getTransform()
    local dt = 1/fps
    s:onStart()
    local refs = s.refs
    local accents, multiple = 0, false
    local function frame(k, button)
        local moving = s.spin.running
        local before = moving and s.spin.crossed or 0
        key, mouse = k, button
        s:onUpdate(dt)
        key, mouse = nil, nil
        if moving or s.spin.running then
            local spin = s.spin
            local wheel = refs.rotor:getTransform().rotation.z
            local pointer = refs.blade:getTransform().rotation.z
            assert(math.abs((wheel + math.deg(spin.angle) + 180)%360 - 180) < 1e-8)
            assert(math.abs(pointer - math.deg(spin.blade)) < 1e-8)
            assert(refs.bearing.playing == spin.running)
            if spin.crossed > before then accents = accents + 1 end
            if spin.crossed > before + 1 then multiple = true end
            local played = 0
            for i = 1, 6 do played = played + refs[i].plays end
            assert(played == accents, "expected one peg accent per frame containing releases")
        end
    end
    assert(s.mode == "auto" and not s.spin.running)
    for _ = 1, fps do frame() end
    assert(not s.spin.running and refs.pull.plays == 0)
    local hud=s.refs.hud
    assert(hud.Open.active and hud.Open.y==0 and hud.Rail.active and hud.Clock.active)
    assert(hud.Record.active and hud.TableLabel.text=="Live Chat" and hud.FeedButton.active)
    assert(hud.Line4.x==hud.Line5.x and hud.Line5.x==hud.Line6.x)
    assert(hud.Record.x==hud.FeedButton.x and hud.Record.y+hud.Record.height<hud.FeedButton.y)
    assert(hud.Chip4.x==615 and hud.Card5.x==653 and hud.Card5.y==451)
    local wide = camera.position
    pointer={x=812/640-1,y=1-535/360,aspect=16/9}
    frame(nil,"Left")
    assert(s.book.balance==98000 and s.book.total==2000)
    frame("P")
    assert(not s.bonus and s.book.total==2000)
    frame(nil,"Right")
    assert(s.book.balance==100000 and s.book.total==0)
    frame(nil,"Left")
    pointer=nil
    for _ = 1, 11*fps-3 do frame() end
    assert(s.book.locked and s.book.total==2000)
    assert(s.pair.running and not s.spin.running and refs.pull.plays==0)
    assert(camera.position.y>5 and not refs.loft.active and refs.reels.active)
    local function drums(round)
        local goal, symbol, reward = s.pocket, s.pair.left.target, s.pair.right.target
        local angle,sector = s.spin.angle,s.spin.sector
        local frames = 0
        while s.pair.running do
            assert(not s.spin.running and s.spin.angle==angle and s.spin.sector==sector)
            assert(refs.pull.plays==round-1 and not refs.bearing.playing)
            if frames==2 then reload(s) end
            frame(frames==3 and "Space" or nil, frames==4 and "Left" or nil)
            assert(goal==s.pocket and symbol==s.pair.left.target and reward==s.pair.right.target)
            frames=frames+1
            assert(frames<5*fps)
        end
        assert(s.spin.running and s.spin.target==goal)
        for i,bank in ipairs(refs.banks) do
            local drum = i==1 and s.pair.left or s.pair.right
            assert(bank.motor.plays==round and not bank.motor.playing)
            assert(bank.stop.plays==round and bank.tick.plays>round)
            assert(math.abs(bank.transform.rotation.x-(drum.target-1)*360/drum.count)<.00001)
            for k=1,3 do assert(bank[k].active) end
        end
    end
    drums(1)
    frame()
    hud=s.refs.hud
    assert(hud.Open.active and hud.Open.y==0 and not hud.Rail.active and not hud.Clock.active)
    assert(hud.Ticket5.width==120 and hud.Ticket5.opacity>hud.Ticket1.opacity)
    assert(hud.Stack5.active and hud.Stake5.active and not hud.Wager5.active and not hud.Backing5.active)
    assert(hud.Stack5.x>hud.Card5.x and hud.Stack5.x<hud.Card5.x+hud.Ticket5.width)
    assert(hud.Feature.active and not hud.HotTag.active and not hud.HotText.active)

    assert(refs.bearing.volume>0)
    local target, elapsed = s.spin.target, s.spin.elapsed
    frame("Space")
    frame(nil, "Left")
    assert(s.spin.elapsed > elapsed and s.spin.target == target, "input restarted a moving wheel")
    reload(s)

    local function finish(auto)
        local settles, returns = refs.settle.plays, refs.recoil.plays
        local goal = s.spin.target
        local frames = 0
        while s.spin.running do
            frames = frames + 1
            assert(frames <= 13*fps, "spin never stopped")
            local finalFrame = s.spin.elapsed + dt >= s.spin.duration
            frame(finalFrame and "Space" or nil)
            if auto and s.spin.crossed >= s.spin.total - 1 then
                assert(camera.position.y > 2.5 and camera.position.z < 2, "missing close-up on last two clicks")
            end
        end
        assert(s.pair.factor==1 or s.pair.factor==s.pair.value)
        while s.bonus and not s.book.receipt do
            assert(s.bonus.elapsed<(s.bonus.kind=="blast" and Blast.reveal or s.bonus.kind and 20 or 11))
            frame()
        end
        local r=s.book.receipt
        assert(r and r.sector==goal and r.factor==s.pair.factor and s.book.history[1]==r)
        assert(s.spin.sector == goal and s.spin.crossed == s.spin.total)
        assert(refs.recoil.plays > returns and refs.settle.plays == settles + 1, "missing recoil or settle")
        assert(refs.bearing.volume == 0 and not refs.bearing.playing)
        frame()
        assert(not s.spin.running, "queued another spin at the stop")
    end
    finish(true)
    assert(refs.pull.plays == 1 and refs.bearing.plays == 1)
    local function waitForTable()
        local seconds=s.bonus and s.bonus.kind=="blast" and math.ceil(Blast.duration-Blast.reveal)
                      or s.bonus and s.bonus.kind and 11 or 5
        for _=1,seconds*fps do frame() end
    end
    waitForTable()
    assert(not s.spin.running and math.abs(camera.position.z - wide.z) < 0.001, "expected a wide idle hold")
    local fov = s.gameObject.fov
    frame("V")
    assert(s.mode == "floor" and camera.position.x < -2.5 and refs.loft.active and refs.reels.active)
    frame("V")
    assert(s.mode == "auto" and math.abs(s.gameObject.fov-fov)<.001)
    for i=1,9 do
        frame("Num"..i)
        assert(refs.reels.active == (i~=9))
        assert(refs.launch.Gangway.obj.active == (i==7))
        assert(refs.launch.BlastSky.obj.active == (i==7))
        assert(refs.loft.active == (i~=4 and i~=8 and i~=9))
        assert(not s.spin.running)
    end
    frame("Num0")
    assert(s.mode=="auto" and refs.loft.active and refs.reels.active)
    assert(math.abs(s.gameObject.fov-fov)<.001 and math.abs(camera.position.z-wide.z)<.001)
    for _,name in ipairs({"Vault","Payday","PinkSlip"}) do
        assert(refs[name].moves > fps*5, "expected continuing animation after reload")
    end

    frame("Space")
    assert(not s.pair.running and not s.book.locked, "Space closed bets")
    while not s.pair.running do frame() end
    drums(2)
    local modes = {}
    for _ = 1, 3 do
        frame("C")
        for _ = 1, fps do frame() end
        modes[s.mode] = camera.position
    end
    assert(s.mode == "auto" and modes.close.y > modes.wide.y and modes.close.z < modes.wide.z)
    finish(false)

    waitForTable()
    assert(not s.book.locked and s.book.round==3)
    pointer={x=0,y=1-406/360,aspect=16/9}
    frame(nil, "Left")
    pointer=nil
    assert(not s.pair.running and not s.book.locked, "Clock click closed bets")
    while not s.pair.running do frame() end
    drums(3)
    for _ = 1, fps do frame() end
    assert(refs.pull.plays == 3 and refs.bearing.plays == 3)
    assert(multiple == (fps == 10), "slow run must exercise batched clicks")
    s:onDestroy()
    for _, o in pairs(objects) do assert(not o.playing, "interrupted show left audio running") end
end

local function cabinet()
    objects = {}
    local s = setmetatable({gameObject=object("camera")}, {__index=Show})
    local function frame(k, click)
        key,mouse=k,click and "Left" or nil
        s:onUpdate(1/60)
        key,mouse=nil,nil
    end
    s:onStart()
    frame("P")
    assert(not s.bonus and not s.book.locked)
    local Bets = require("Bets")
    local Payday = require("Payday")
    for turn=1,3 do
        local bets=s.book
        assert(Bets.lock(bets))
        s.spin.sector,s.pair.factor=19,1
        s.bonus=Payday.new(4,false,1)
        local p=s.bonus
        s.rest=0
        local previous=s.refs.host.Base.position
        local function follow(k)
            frame(k)
            local rig=s.refs.host
            local pos=rig.Base.position
            local d=pos-previous
            assert(d.x*d.x+d.y*d.y+d.z*d.z<.06^2, "presenter jumped between marks")
            previous=pos
            local o=rig.objects
            assert(o.MicR.active~=o.MicL.active and o.Dock.active~=o.Remote.active)
        end
        while p.elapsed<2 do follow() end
        assert(previous.x < -1.85 and previous.x > -2.4 and s.refs.host.objects.MicL.active)
        reload(s)
        while p.elapsed<3.6 do follow() end
        assert(previous.x < -2.8 and s.refs.host.objects.Remote.active)
        while p.elapsed<5.3 do follow() end
        assert(s.refs.view=="floor" and s.refs.token.active)
        local x,y=turn==1 and 402 or 640,turn==1 and 453 or 606
        pointer={x=x/640-1,y=1-y/360,aspect=16/9}
        frame("Space",true)
        pointer=nil
        assert(not p.launch and not bets.receipt)
        reload(s)
        while not p.launch do follow() assert(p.elapsed<6.7) end
        assert(p.launch==6.65 and not bets.receipt)
        assert(s.refs.host.objects.Signal.active)
        reload(s)
        while not p.landed do follow("Space") assert(p.elapsed<8) end
        assert(not s.refs.host.objects.Signal.active and bets.receipt.base==8)
        while p.elapsed<9.35 do follow() end
        assert(previous.x < -2.8 and s.refs.host.objects.Dock.active)
        reload(s)
        while p.elapsed<10.8 do follow() end
        assert(previous.x > -2.6 and previous.x < -1.85)
        while s.bonus do follow() assert(p.elapsed<12.3) end
        assert(math.abs(previous.x+1.55)<.01 and math.abs(previous.z-.46)<.01)
        assert(s.refs.host.objects.MicR.active and s.refs.host.objects.Dock.active)
        assert(not s.refs.token.active and not s.refs.plunger.active)
        assert(s.refs.view=="wide" and not bets.locked and bets.balance==100000)
        assert(#bets.history==turn and bets.round==turn+1 and bets.total==0)
    end
    s:onDestroy()
end

-- Start on the last physical tick of a matched Vault spin. The controller
-- must enter the bonus itself and keep betting closed through the walk back.
local function vault(mode)
    local Bets,Reels,Spin=require("Bets"),require("Reels"),require("Spin")
    objects={}
    local s=setmetatable({gameObject=object("camera")},{__index=Show})
    s:onStart()
    local b=s.book
    local eligible=mode=="manual" or mode=="timeout" or mode=="exit"
    if eligible then assert(Bets.add(b,7))
    elseif mode=="miss" then assert(Bets.add(b,1)) end
    assert(Bets.lock(b))
    s.left,s.pocket,s.started=0,31,true
    assert(Reels.start(s.pair,3,2))
    Reels.update(s.pair,Reels.duration)
    assert(Spin.start(s.spin,s.pocket,0))
    Spin.update(s.spin,s.spin.duration-1/120)

    -- Screen coordinates come from the UV pick. The HUD has a separate
    -- pointer in the camera image and can consume the same press.
    local function tick(dt)
        s:onUpdate(dt)
        assert(not s.refs.token.active and not s.refs.plunger.active)
    end
    local function frame(k,x,y,click,u,v)
        key,mouse=k,click and "Left" or nil
        screenX,screenY=x,y
        if x then pointer={x=(u or 640)/640-1,y=1-(v or 360)/360,aspect=16/9} end
        tick(1/60)
        key,mouse,pointer,screenX,screenY=nil,nil,nil,nil,nil
    end
    frame()
    local p=s.bonus
    assert(p and p.kind=="vault" and s.pair.factor==3 and not b.receipt)
    local function seek(t)
        assert(s.bonus==p and t>p.elapsed)
        tick(t-p.elapsed)
    end
    assert(s.refs.view=="close" and not focused)
    seek(.89)
    assert(s.refs.view=="close")
    tick(.01)
    assert(s.refs.view=="vault" and math.abs(p.elapsed-4.30)<.0001)
    seek(7)
    assert(s.refs.view=="vault")
    frame(nil,70,63,true)
    assert(not focused and not p.pick)
    local fallback,committed=p.fallback,p.hidden
    reload(s)
    seek(9.8)
    assert(p.values[1]==committed[1] and not focused)
    seek(10.1)
    assert((focused==s.refs.Vault)==eligible)
    assert(s.refs.hud.LockText.active==eligible)
    if mode=="exit" then
        s:onDestroy()
        assert(not focused)
        return
    end
    if mode=="manual" then
        for i=1,108 do
            frame(nil,140*((i-1)%9),126*((i-1)//9))
            assert(p.hover==i and not p.pick, "unexpected safe at row or column boundary")
        end
        frame(nil,1259.9,1511.9)
        assert(p.hover==108)
        frame(nil,1260,200,true)
        frame(nil,20,1512,true)
        frame(nil,-1,-1,true)
        assert(not p.hover and not p.pick)

        frame("Num1",70,63,true)
        assert(s.refs.view=="wide" and not focused and not p.pick)
        frame("Num5",70,63,true)
        assert(s.refs.view=="vault" and not p.pick)
        frame("Num0",70,63)
        assert(focused and p.hover==1)
        frame(nil,70,63,true,1244,35)
        assert(s.refs.hud.guide and not focused)
        frame(nil,70,63,true)
        frame(nil,70,63,true,900,400)
        assert(not s.refs.hud.guide and not p.pick)
        frame("H",70,63,true)
        assert(s.hidden and not focused)
        frame(nil,70,63,true)
        assert(not s.hidden and not p.pick, "restoring the table chose a safe")
        frame(nil,70,63,true,1052,35)
        assert(s.refs.hud.log and not p.pick, "opening the table feed chose a safe")
        frame(nil,70,63,true,1052,35)
        assert(not s.refs.hud.log and not p.pick)
        frame(nil,70,63,true,1196,35)
        assert(s.refs.hud.history and not s.refs.hud.log and not p.pick)
        frame(nil,70,63,true,1090,143)
        assert(s.refs.hud.history and not p.pick, "click went through a result into the wall")
        frame(nil,70,63,true,1196,35)
        assert(not s.refs.hud.history and not p.pick)
        reload(s)
        frame(nil,70,63,true)
        assert(not p.pick, "input leaked through the camera rebind")
        frame(nil,770,819)
        assert(p.hover==60)
        frame(nil,770,819,true)
        assert(p.pick==60 and not p.auto and not b.receipt and not s.refs.hud.LockText.active)
        reload(s)
        frame(nil,70,63,true)
        assert(not focused and p.pick==60)
    elseif not eligible then
        frame(nil,70,63,true)
        assert(not p.pick and not p.hover and not focused)
    end
    seek(17.95)
    seek(18.05)
    local chosen=mode=="manual" and 60 or fallback
    assert(p.pick==chosen and p.auto==(mode~="manual") and not focused)
    frame(nil,70,63,true)
    assert(p.pick==chosen and not b.receipt)
    seek(19.05)
    local r=b.receipt
    assert(r and r.id==7 and r.factor==3 and r.safe==chosen and r.base==committed[chosen])
    assert(r.returned==(eligible and 500*(1+3*r.base) or 0))
    assert(not s.refs.hud.LockText.active and not s.refs.hud.Coin1.active)
    local hud=s.refs.hud
    assert(not hud.Win.active and hud.Open.active and hud.Card7.active)
    assert(hud.HotValue.text==(r.base*r.factor).."x" and hud.Stack7.active==eligible)
    local balance=100000-r.stake+r.returned
    seek(20.25)
    assert(hud.Win.active==(r.net>0) and not hud.Frame.active)
    if r.net>0 then
        assert(hud.NetLabel.text=="YOU WON!")
        assert(hud.NetValue.text:gsub(",","")=="\u{a3}"..Bets.format(r.net))
    end
    reload(s)
    seek(23.84)
    assert(s.refs.view=="vault")
    tick(.01)
    assert(s.refs.view=="wide" and math.abs(p.elapsed-26.25)<.0001 and b.locked and b.receipt==r)
    seek(28.5)
    frame()
    assert(not s.bonus and s.refs.view=="wide" and not b.locked and not focused)
    assert(not s.refs.hud.Win.active and not s.refs.hud.LockText.active)
    assert(b.balance==balance and b.round==2 and #b.history==1)
    s:onDestroy()
end

-- A new wheel and both real reels, sampled just before the last click.
-- Follow the committed drop through two reloads and the next betting window.
local function pink(ticket)
    local Bets,Reels,Spin=require("Bets"),require("Reels"),require("Spin")
    local PinkSlip=require("PinkSlip")
    objects={}
    local s=setmetatable({gameObject=object("camera")},{__index=Show})
    s:onStart()
    local b=s.book
    if ticket then assert(Bets.add(b,ticket)) end
    assert(Bets.lock(b))
    s.left,s.pocket,s.started=0,10,true
    assert(Reels.start(s.pair,5,2))
    Reels.update(s.pair,Reels.duration)
    assert(Spin.start(s.spin,10,0))
    Spin.update(s.spin,s.spin.duration-1/120)
    s:onUpdate(1/60)
    local p=s.bonus
    assert(p.kind=="pink" and s.pair.factor==3 and not b.receipt)
    local function seek(time,view,active)
        assert(time>p.elapsed)
        s:onUpdate(time-p.elapsed)
        local r=s.refs
        assert(not r.token.active and not r.plunger.active and not focused)
        assert(r.view==view and r.ball.active==active and s.bonus==p and b.locked)
    end
    seek(.89,"close",false)
    seek(.90,"stairs",true)
    assert(p.elapsed==PinkSlip.enter)
    local function strikes()
        local total=0
        for i=1,4 do total=total+s.refs.audio.fx["step"..i].plays end
        return total
    end
    local prior=strikes()
    seek(4.08,"stairs",true)
    seek(4.12,"stairs",true)
    assert(strikes()==prior+1)
    seek(7.85,"stairs",true)
    assert(strikes()==prior+2,"replayed skipped steps")
    assert(s.refs.marquee.position.y==.56)
    seek(10.20,"chute",true)
    assert(s.refs.host.hands[1].object.active and not s.refs.hud.LockText.active)
    reload(s)
    seek(PinkSlip.release,"chute",true)
    local x,y,z=PinkSlip.feed(p.chute)
    local pos=s.refs.pearl.position
    assert(pos.x==x and pos.y==y and pos.z==z)
    seek(14,"drop",true)
    assert(p.hitCount>0 and not b.receipt)
    reload(s)
    seek(p.landedAt-.001,"drop",true)
    assert(not b.receipt)
    seek(p.landedAt,"drop",true)
    local r=b.receipt
    assert(r.id==6 and r.tray==p.tray and r.base==p.values[p.tray] and r.factor==3)
    assert(r.returned==(ticket==6 and 500*(1+3*r.base) or 0))
    seek(21.99,"collector",true)
    seek(22,"wide",false)
    assert(s.refs.marquee.position.y==0 and p.elapsed==PinkSlip.returnToWheel)
    seek(PinkSlip.duration,"wide",false)
    s:onUpdate(1/60)
    assert(not s.bonus and not b.locked and b.round==2 and b.openedAt==s.clock)
    assert(b.balance==100000+r.net and #b.history==1)
    s:onDestroy()
end

-- Start from the physical pocket and click the same ticket the viewer sees.
-- Rebind during the countdown and receipt, keeping the original draw alive.
local function launch(ticket,pick)
    local Bets,Reels,Spin=require("Bets"),require("Reels"),require("Spin")
    local crossing=Blast.travel
    objects={}
    local s=setmetatable({gameObject=object("camera")},{__index=Show})
    s:onStart()
    local b=s.book
    if ticket then assert(Bets.add(b,ticket)) end
    assert(Bets.lock(b))
    s.left,s.pocket,s.started=0,1,true
    assert(Reels.start(s.pair,7,2))
    Reels.update(s.pair,Reels.duration)
    assert(Spin.start(s.spin,1,0))
    Spin.update(s.spin,s.spin.duration-1/120)
    s:onUpdate(1/60)
    local p=s.bonus
    assert(p.kind=="blast" and s.pair.factor==3 and not b.receipt)
    local stop=p.stop
    local choice=ticket==8 and pick or p.fallback
    local function seek(t,view)
        s:onUpdate(t-p.elapsed)
        assert(s.refs.view==view and not focused and b.locked and p.stop==stop)
    end
    seek(5.25,"approach")
    assert(s.refs.launch.open==1 and s.refs.launch.BlastDial.obj.active)
    seek(8.2,"launch")
    assert(s.refs.camera.position.x>50 and s.refs.host.Base.position.x>50 and not p.pick and p.elapsed<Blast.open)
    seek(9.8+crossing,"launch")
    assert(s.refs.hud.LockText.active==(ticket==8))
    if pick then
        pointer={x=(64+92*(pick-1))/640-1,y=1-550/360,aspect=16/9}
        mouse="Left"
        s:onUpdate(.02)
        mouse,pointer=nil,nil
        assert(p.pick==(ticket==8 and pick or nil))
    end
    seek(13.1+crossing,"podium")
    assert(p.pick==choice and not s.refs.hud.Coin1.active)
    assert(s.refs.hud.rockets[choice].ticket.active==(ticket==8))
    reload(s)
    seek(Blast.press+.01,"button")
    assert(math.abs(s.refs.launch.Button.tr.position.y+.042)<.0001 and not s.refs.hud.Coin1.active)
    -- Switching away mid-flight, reloading and coming back to auto must
    -- recover the same view at the same time, including the stage offset.
    seek(19.35+crossing,"orbit")
    local pos,lens=s.refs.camera.position,s.gameObject.fov
    assert(pos.x>50 and s.refs.launch.BlastDial.obj.active)
    key="Num1"
    seek(19.35+crossing,"wide")
    assert(s.refs.camera.position.x<1 and s.refs.host.Base.position.x<50)
    reload(s)
    key="Num0"
    seek(19.35+crossing,"orbit")
    key=nil
    local delta=s.refs.camera.position-pos
    assert(math.abs(delta.x)+math.abs(delta.y)+math.abs(delta.z)<.0001 and s.gameObject.fov==lens)
    assert(s.refs.host.Base.position.x>50 and s.refs.launch.BlastDial.obj.active)
    seek(21.4+crossing,Blast.names[choice]:lower())
    assert(not b.receipt and p.pick==choice)
    seek(24+crossing,Blast.names[choice]:lower())
    assert(s.refs.launch.foil[1].obj.active and not s.refs.hud.History1.obj.active)
    local r=b.receipt
    assert(r.rocket==choice and r.base==Blast.prize(p) and r.factor==3)
    assert(r.returned==(ticket==8 and 500*(1+3*r.base) or 0))
    reload(s)
    seek(29+2*crossing,"approach")
    assert(s.refs.launch.BlastDial.obj.active and not s.refs.launch.foil[1].obj.active and not s.refs.hud.History1.obj.active)
    seek(Blast.leave,"wide")
    assert(p.elapsed==Blast.leave and s.refs.launch.BlastDial.obj.active)
    seek(Blast.leave+.60,"wide")
    assert(not s.refs.launch.BlastDial.obj.active)
    seek(Blast.duration,"wide")
    assert(s.refs.hud.History1.obj.active and not s.refs.follow)
    s:onUpdate(1/60)
    assert(not b.locked and not s.bonus and b.balance==100000+r.net and #b.history==1)
    s:onDestroy()
end

local function broadcastMix()
    objects={}
    local s=setmetatable({gameObject=object("camera"),properties=Show.properties or {}},{__index=Show})
    local gains={Voice=.82,Music=.57,Effects=0,Master=.75}
    rm.audio.getBusVolume=function(k) return assert(gains[k]) end
    rm.audio.setBusVolume=function(k,v) gains[k]=v end
    local function speaker()
        pointer,mouse={x=1100/640-1,y=1-35/360,aspect=16/9},"Left"
        s:onUpdate(.01)
        pointer,mouse=nil,nil
    end
    s:onStart()
    s:onUpdate(.01)
    local a,r=s.audio,s.refs.audio
    assert(r.beds.room.plays==1 and r.beds.wheel.plays==1)
    assert(not r.say("ST-01",.01) and r.say("ST-01",5))
    local first=r.voice
    assert(first.active and not r.say("ST-02",5))
    s:onUpdate(.1)
    assert(a.duck<.67)
    speaker()
    assert(not first.active and not a.line and gains.Voice==0 and gains.Music==0 and gains.Master==.75)
    assert(not r.say("ST-02",5))
    s:onUpdate(.4)
    speaker()
    assert(gains.Voice==.82 and gains.Music==.57 and gains.Effects==0 and not a.line)
    assert(r.beds.room.plays==1 and r.beds.wheel.plays==1)

    -- The guest master can mute the whole programme without changing the table mix.
    local Session=require("ShowSession")
    local message
    rm.host={receive=function()
        if message~=nil then local value=message message=nil return "cw.mute",value end
    end}
    s.session={}
    local Audio=require("ShowAudio")
    message=true
    assert(Session.active(s,0) and gains.Master==0)
    s.clock=s.clock+4
    s.left=12
    Audio.update(s,.1,12)
    s.left=11.66
    Audio.update(s,.34,12)
    assert(not a.line)
    message=false
    assert(Session.active(s,0) and gains.Master==.75 and gains.Music==.57)
    Audio.update(s,.01,12)
    assert(not a.line and r.say("ST-02",4))
    local last=r.voice
    s.session,rm.host=nil,nil
    speaker()
    s:onDestroy()
    assert(not last.active and not r.beds.wheel.playing and not r.beds.room.playing)
    assert(gains.Music==.57 and gains.Effects==0 and gains.Voice==.82 and gains.Master==.75)
    rm.audio.getBusVolume,rm.audio.setBusVolume=nil,nil
end

test(60)
test(10)
cabinet()
for _,mode in ipairs({"manual","timeout","watch","miss","exit"}) do vault(mode) end
pink(6)
pink(1)
pink()
for i=1,3 do launch(8,i) end
launch(8)
launch(1,2)
launch()
broadcastMix()
print("Crazy Wheel controller checks passed")
