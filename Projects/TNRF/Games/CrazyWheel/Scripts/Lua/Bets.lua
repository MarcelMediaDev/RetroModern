-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Bets.lua
--  Description: Reserve fictional show credits and settle the visible wheel result once per round.
-- =====================================================================================================================

local Reels = require("Reels")
local Payday = require("Payday")
local PinkSlip = require("PinkSlip")
local Vault = require("Vault")
local BlastOff = require("BlastOff")
local openingCredits = 100000 -- Hundredths of a credit throughout, including all seven chip values.
local Bets = {
    chips = {10, 50, 100, 500, 2500, 10000, 50000},
    names = {"1", "2", "5", "10", "Payday", "Pink Slip", "The Vault", "Blast Off"},
    pays = {1, 2, 5, 10, false, false, false, false},
    counts = {}
}

local ids = {}
for id, name in ipairs(Bets.names) do
    ids[tonumber(name) or name] = id
    Bets.counts[id] = 0
end
function Bets.id(outcome)
    return ids[outcome]
end
for sector = 1, Reels.pockets do
    local id = assert(Bets.id(Reels.outcome(sector)), "Unmapped Crazy Wheel pocket")
    Bets.counts[id] = Bets.counts[id] + 1
end

local function empty()
    return {0, 0, 0, 0, 0, 0, 0, 0}
end

function Bets.new()
    return {balance=openingCredits, total=0, stakes=empty(), chip=4, round=1, locked=false, history={}, undo={}}
end

function Bets.format(units)
    local amount = math.abs(units)
    local text = (units < 0 and "-" or "") .. tostring(amount // 100)
    if amount % 100 == 0 then return text end
    return text .. string.format(".%02d", amount % 100)
end

function Bets.select(b, chip)
    if b.locked or not Bets.chips[chip] then return false end
    b.chip = chip
    return true
end

-- Each edit replaces the whole slip. A four-ticket action costs exactly one undo,
-- and a refused action never reserves a partial stake or changes the undo stack.
local function commit(b, stakes)
    local funds = b.balance + b.total
    local left = funds
    for _, amount in ipairs(stakes) do
        if amount < 0 or amount > left then return false end
        left = left - amount
    end
    if left == b.balance then return false end
    -- Even a 25x match must fit in a Lua integer after the stake is returned.
    for id, amount in ipairs(stakes) do
        local maximum = Bets.pays[id] or (id==8 and BlastOff.maximum or id==7 and Vault.maximum or id==6 and PinkSlip.maximum or 50)
        if amount > (math.maxinteger - left) // (1 + 25 * maximum) then return false end
    end
    if #b.undo == 64 then table.remove(b.undo, 1) end
    b.undo[#b.undo+1] = b.stakes
    b.stakes, b.balance, b.total = stakes, left, funds - left
    return true
end

local function change(b, id, amount)
    if b.locked then return false end
    local first, last = id, id
    if id == 9 then first, last = 1, 4
    elseif id == 10 then first, last = 5, 8
    elseif not Bets.names[id] then return false end
    if amount > 0 and amount * (last-first+1) > b.balance then return false end
    local stakes = {table.unpack(b.stakes)}
    for i = first, last do
        stakes[i] = math.max(0, stakes[i] + amount)
    end
    return commit(b, stakes)
end

function Bets.add(b, id)
    return change(b, id, Bets.chips[b.chip])
end

function Bets.remove(b, id)
    return change(b, id, -Bets.chips[b.chip])
end

function Bets.undo(b)
    if b.locked or #b.undo == 0 then return false end
    local funds = b.balance + b.total
    b.stakes = table.remove(b.undo)
    b.total = 0
    for _, stake in ipairs(b.stakes) do b.total = b.total + stake end
    b.balance = funds - b.total
    return true
end

local function addSlip(b, extra)
    if b.locked or not extra then return false end
    local stakes, left = {}, b.balance
    for i, amount in ipairs(extra) do
        if amount > left then return false end
        stakes[i], left = b.stakes[i] + amount, left - amount
    end
    return commit(b, stakes)
end

function Bets.double(b)
    return addSlip(b, b.stakes)
end

function Bets.repeatLast(b)
    return addSlip(b, b.last)
end

function Bets.clear(b)
    if b.locked or b.total == 0 then return false end
    return commit(b, empty())
end

function Bets.lock(b)
    if b.locked then return false end
    b.locked, b.undo = true, {}
    return true
end

function Bets.settle(b, sector, factor, bonus)
    if not b.locked or b.receipt then return false end
    local id = Bets.id(Reels.outcome(sector))
    if not id or type(factor) ~= "number" or factor % 1 ~= 0 or factor < 1 or factor > 25 then return false end
    local base = Bets.pays[id]
    if bonus then
        if type(bonus)~="table" or bonus.demo then return false end
        if id==8 then base=BlastOff.prize(bonus)
        elseif id==7 then base=Vault.prize(bonus)
        elseif id==6 then base=PinkSlip.prize(bonus)
        elseif id==5 and not bonus.kind then base=Payday.prize(bonus)
        else return false end
    end
    if not base then return false end
    -- Only the winning ticket earns a profit. Its stake comes back once.
    local returned = b.stakes[id] * (1 + base * math.tointeger(factor))
    b.receipt = {id=id, sector=sector, base=base, side=bonus and bonus.side, factor=factor,
                 safe=id==7 and bonus.pick or nil, tray=bonus and bonus.tray,
                 rocket=id==8 and bonus.pick or nil,
                 stake=b.total, returned=returned, net=returned-b.total}
    b.balance = b.balance + returned
    if b.total > 0 then b.last = b.stakes end
    table.insert(b.history, 1, b.receipt)
    if #b.history > 21 then table.remove(b.history) end
    return true
end

function Bets.open(b)
    if not b.receipt then return false end
    b.stakes, b.total, b.locked, b.receipt = empty(), 0, false, nil
    b.round = b.round + 1
    return true
end

function Bets.refill(b)
    if b.locked or b.total ~= 0 or b.balance >= Bets.chips[1] then return false end
    b.balance = openingCredits
    return true
end

return Bets
