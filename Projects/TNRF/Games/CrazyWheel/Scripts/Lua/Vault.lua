-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Vault.lua
--  Description: Commit the Vault board, lock one safe and award its prize on the show clock.
-- =====================================================================================================================

-- Times refer to the original presenter track. Both cuts begin with the
-- presenter just outside the destination camera, already taking a step.
local Vault = {cut=.90, enter=4.30, shuffle=9.35, open=10, lock=18, reveal=19,
               leave=23.85, returnToWheel=26.25, duration=28.5, maximum=200}
local cells = 9*12

-- Each pair gives the profit multiplier and its count. The 108 safes carry
-- 2,160x in total, keeping the mean profit per ticket at 20x before boosts.
local stock = {
    {2,10}, {5,20}, {8,10}, {10,20}, {15,8}, {20,14}, {25,8},
    {30,6}, {40,2}, {50,4}, {75,2}, {100,2}, {150,1}, {200,1}
}
local prizes, allowed = {}, {}
for _, row in ipairs(stock) do
    allowed[row[1]] = true
    for i=1,row[2] do prizes[#prizes+1] = row[1] end
end
assert(#prizes==cells)

-- Coprime stride shows the entire inventory in idle mode without drawing
-- a live board or consuming any random numbers.
function Vault.display(i)
    return prizes[1+31*(i-1)%cells]
end

local function shuffle(board)
    for i=cells,2,-1 do
        local j = math.random(i)
        board[i],board[j] = board[j],board[i]
    end
    return board
end

function Vault.start()
    -- Draw everything up front. Spectators and timeouts use the same fallback
    -- even across a camera change, script reload or a skipped selection window.
    local p = {kind="vault", elapsed=0, landed=false, fallback=math.random(cells)}
    local preview, hidden, icons = {}, {}, {}
    for i=1,cells do
        preview[i],hidden[i],icons[i] = prizes[i],prizes[i],1+(i-1)%9
    end
    p.values = shuffle(preview)
    p.hidden = shuffle(hidden)
    p.icons = shuffle(icons)
    return p
end

local function validCell(i)
    return type(i)=="number" and i>=1 and i<=cells and i%1==0
end

local function selectCell(p, i, auto)
    p.pick,p.prize,p.auto,p.hover = i,p.values[i],auto,nil
end

function Vault.choose(p, i)
    if type(p)~="table" or p.kind~="vault" or p.pick or p.elapsed<Vault.open or p.elapsed>=Vault.lock
        or not validCell(i) then
        return false
    end
    selectCell(p, math.tointeger(i), false)
    return true
end

-- Snap only sub-nanosecond accumulation errors at cue boundaries so that
-- frame rates dividing the clock agree on the first and last selectable frame.
local function advance(now, cue)
    if now<cue and cue-now<1e-9 then return cue end
    return now
end

function Vault.update(p, dt)
    if not (dt>0) or p.elapsed>=Vault.duration then return false end
    -- Preserve fractional frame time at an edit. One very long update can
    -- cross both cuts, the pick deadline and the one-time reveal.
    local t = p.elapsed+dt
    if p.elapsed<Vault.enter and advance(t,Vault.cut)>=Vault.cut then
        t=Vault.enter+math.max(0,t-math.max(p.elapsed,Vault.cut))
    end
    if p.elapsed<Vault.returnToWheel and advance(t,Vault.leave)>=Vault.leave then
        t=Vault.returnToWheel+math.max(0,t-math.max(p.elapsed,Vault.leave))
    end
    t = math.min(t,Vault.duration)
    t = advance(advance(t, Vault.shuffle), Vault.open)
    t = advance(advance(t, Vault.lock), Vault.reveal)
    p.elapsed = advance(t, Vault.duration)
    if p.hidden and t>=Vault.shuffle then
        p.values,p.hidden = p.hidden,nil
    end
    if not p.pick and t>=Vault.lock then selectCell(p,p.fallback,true) end
    if not p.landed and t>=Vault.reveal then
        p.landed = true
        return true
    end
    return false
end

-- A locked safe is still private until the reveal. Check the actual board
-- entry before the cashier applies the overhead multiplier.
function Vault.prize(p)
    if type(p)=="table" and p.kind=="vault" and p.landed and validCell(p.pick)
        and type(p.values)=="table" and allowed[p.prize] and p.values[p.pick]==p.prize then
        return math.tointeger(p.prize)
    end
end

return Vault
