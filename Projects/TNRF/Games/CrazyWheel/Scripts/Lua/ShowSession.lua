-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ShowSession.lua
--  Description: Present the round held by the desktop save, waiting for durable stakes, choices and settlement.
-- =====================================================================================================================

local Table = require("Broadcast")
local Bets = require("Bets")
local Reels = require("Reels")
local Payday = require("Payday")
local PinkSlip = require("PinkSlip")
local Vault = require("Vault")
local BlastOff = require("BlastOff")
local Session = {}

-- A pending message survives live reload. Re-send the same values on a
-- timeout so a delayed reply cannot initiate a second draw or a new credit.
local function wait(g, stage, ...)
    g.waiting, g.retry, g.packet = stage, .75, {...}
    rm.host.send(...)
end

function Session.connect(s)
    if not (rm.host and rm.host.present()) then return end
    s.session = {}
    wait(s.session,"open","cw.ready")
end

local function slip(csv)
    local values,total = {},0
    for raw in csv:gmatch("[^,]+") do
        local value = math.tointeger(raw)
        assert(value and value>=0 and value<=math.maxinteger-total, "Invalid show credit")
        values[#values+1], total = value, total+value
    end
    assert(#values==8, "Invalid Crazy Wheel slip")
    return values,total
end

local function open(s, round, balance, seed, locked, pick, stakes, last, history, pocket, earlier)
    local b,g = s.book,s.session
    if g.waiting~="open" or g.round and round<=g.round then return end
    local first=g.round==nil
    g.waiting,g.packet,g.paid = nil,nil,false
    g.round,g.seed,g.pick,g.replay = round,seed,pick,locked
    g.savedPocket=locked and pocket or nil
    if earlier and earlier~=b.earlier then
        b.earlier=earlier
        s.refs.hud.round=nil
    end
    b.round,b.balance,b.locked = round,balance,locked
    if last and last~="" then
        local previous,total = slip(last)
        b.last = total>0 and previous or nil
    end
    if first then
        s.feed={}
        for id in (history or ""):gmatch("[1-8]") do
            local k=tonumber(id)
            b.history[#b.history+1]={id=k}
            if #s.feed<7 then
                s.feed[#s.feed+1]="Round "..(round-#b.history).."   /   "..Bets.names[k]
            end
        end
        table.insert(s.feed,1,locked and "Round "..round.."   /   Bets closed" or "Wheel in motion   /   Bets closed")
        if not locked then
            -- Seed the actual draw separately. Tuning in never commits a
            -- player stake or shortens the next full betting window.
            g.join=true
            g.seek=2.3+3.6*math.random()
            s.left=0
        end
    end
    if locked then
        -- The host supplies the opening balance even on recovery. Show its
        -- existing reservation without sending another lock to the host.
        b.stakes,b.total = slip(stakes)
        assert(b.total<=balance, "Invalid reserved Crazy Wheel balance")
        b.balance,s.left = balance-b.total,0
    end
end

-- Focus gates the guest master. The table speaker retains the player's
-- separate music, effects and voice levels across tab changes.
local function mute(g,value)
    if value and not g.muted then
        g.master=rm.audio.getBusVolume("Master")
        rm.audio.setBusVolume("Master",0)
    elseif not value and g.muted then
        rm.audio.setBusVolume("Master",g.master)
    end
    g.muted=value
end

function Session.active(s, dt)
    local g = s.session
    if g.paused then g.muted,g.paused=true,nil end
    while true do
        local name,a,b,c,d,e,f,h,history,pocket,earlier = rm.host.receive()
        if not name then break end
        if name=="cw.open" then
            open(s,a,b,c,d,e,f,h,history,pocket,earlier)
        elseif name=="cw.mute" then
            mute(g,a)
        elseif name=="cw.ack" and a==g.round and b==g.waiting and b~="open" then
            g.waiting,g.packet = nil,nil
        end
    end
    if not g.waiting then return true end
    g.retry = g.retry-dt
    if g.retry<=0 then
        rm.host.send(table.unpack(g.packet))
        g.retry=.75
    end
    return false
end

-- Commit all possible answers before showing the player a single frame
-- of the reels. The original bonus constructors remain the source of truth.
local function makeBonus(outcome)
    if outcome=="Payday" then
        local p = Payday.new()
        return p,tostring(p.side==1 and p.red or p.blue)
    elseif outcome=="Pink Slip" then
        local p = PinkSlip.start()
        return p,tostring(p.values[p.tray])
    elseif outcome=="The Vault" then
        local p = Vault.start()
        return p,table.concat(p.hidden,",")
    elseif outcome=="Blast Off" then
        local p,values = BlastOff.start(),{}
        for pick=1,3 do
            local pointer = {kind="blast",elapsed=0,stop=p.stop,pick=pick}
            BlastOff.update(pointer,BlastOff.reveal)
            values[pick] = BlastOff.prize(pointer)
        end
        return p,table.concat(values,",")
    end
    return nil,tostring(outcome)
end

function Session.input(s,dt,start)
    local g,b = s.session,s.book
    local joining=g.join
    if joining then
        g.join=nil
        assert(b.total==0 and Bets.lock(b))
    end
    if joining or g.replay or Table.input(s,dt) then
        -- The guest has its own Lua world. Seed only this uninterrupted
        -- sequence, including the physical trajectory and every bonus draw.
        math.randomseed(g.seed)
        start(s)
        local bonus,assignment = makeBonus(Reels.outcome(s.pocket))
        g.bonus = bonus
        if g.replay then
            g.replay = false
            if bonus and g.pick>0 then bonus.fallback=g.pick end
        else
            wait(g,"lock","cw.lock",g.round,b.balance,table.concat(b.stakes,","),s.pocket,
                 s.pair.left.target,s.pair.right.target,assignment)
            return false
        end
    elseif b.round~=g.round then
        -- Keep the receipt on screen through the natural end of its shot.
        wait(g,"open","cw.ready")
        return false
    end
    return true
end

-- Replay a saved choice as soon as the correct board has been dealt.
-- Its timeout fallback also carries the choice across a very long frame.
function Session.restore(s, game)
    local pick = s.session.pick
    if pick>0 and not s.bonus.pick and s.bonus.elapsed>=game.open then
        game.choose(s.bonus,pick)
    end
end

-- Send just the changes that affect the Gander strap. Do not publish the
-- selected pocket, boost or bonus until the director has shown it.
local function air(s,g,p,b)
    local phase,seconds
    if not b.locked then phase,seconds="Bets open",math.ceil(s.left)
    elseif s.pair.running then phase="Overhead reels"
    elseif s.spin.running then phase="Wheel spinning"
    elseif b.receipt then phase="Result"
    elseif p then phase=p.kind=="pink" and "Pink Slip" or p.kind=="vault" and "The Vault"
            or p.kind=="blast" and "Blast Off" or "Payday"
    else phase="Bets closed" end
    if g.phase~=phase or g.seconds~=seconds then
        local label=phase
        if phase=="Result" then
            local r=b.receipt
            local stop=(r.id<=4 and "Number " or "")..Bets.names[r.id]
            label=stop.."   ·   "..(r.base*r.factor).."x"
        end
        if rm.host.send("cw.air",label,seconds or 0) then g.phase,g.seconds=phase,seconds end
    end
end

function Session.report(s)
    local g,p,b = s.session,s.bonus,s.book
    air(s,g,p,b)
    if p and p.pick and g.pick==0 then
        g.pick = p.pick
        wait(g,"pick","cw.pick",g.round,g.pick)
    elseif b.receipt and not g.paid then
        local r = b.receipt
        g.paid = true
        wait(g,"settle","cw.settle",g.round,r.returned,b.balance,r.sector,r.factor,r.base)
    end
end

return Session
