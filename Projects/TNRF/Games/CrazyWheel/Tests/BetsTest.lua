-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/BetsTest.lua
--  Description: Verify complete Crazy Wheel slips, one-time returns, watch-only rounds and bounded play history.
-- =====================================================================================================================

package.path = package.path .. ";Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua"
local Bets = require("Bets")
local Reels = require("Reels")
local Blast = require("BlastOff")

local function landed(sector)
    if Reels.outcome(sector)=="Blast Off" then
        return {kind="blast",landed=true,elapsed=Blast.reveal,stop=8,pick=1,sector=5,prize=20}
    end
    if Reels.outcome(sector)=="Payday" then return {landed=true,side=2,blue=12} end
    if Reels.outcome(sector)=="Pink Slip" then
        return {kind="pink",landed=true,tray=9,values={[9]=20},prize=20}
    end
    if Reels.outcome(sector)=="The Vault" then
        return {kind="vault",landed=true,pick=62,values={[62]=20},prize=20}
    end
end

local function check(b, available, stake)
    local sum = 0
    for i=1,8 do
        assert(b.stakes[i] >= 0 and math.type(b.stakes[i]) == "integer")
        sum = sum + b.stakes[i]
    end
    assert(b.balance == available and b.total == stake and sum == stake)
    assert(math.type(b.balance) == "integer" and b.balance >= 0)
    assert(#b.undo <= 64 and #b.history <= 21)
end

local b = Bets.new()
assert(b.chip == 4 and b.round == 1 and not b.locked and not b.receipt)
check(b, 100000, 0)
assert(Bets.format(100000) == "1000" and Bets.format(0) == "0")
assert(Bets.format(10) == "0.10" and Bets.format(1550) == "15.50" and Bets.format(-10) == "-0.10")
assert(not Bets.repeatLast(b) and not Bets.undo(b) and not Bets.refill(b) and not Bets.open(b))
assert(not Bets.add(b, 0) and not Bets.remove(b, 11) and not Bets.select(b, 8))
assert(not Bets.clear(b) and not Bets.double(b) and not Bets.settle(b, 1, 1))

-- The four chips in the approved broadcast layout. A group, double or clear is one edit.
assert(Bets.add(b, 10))
check(b, 98000, 2000)
assert(Bets.double(b))
check(b, 96000, 4000)
assert(Bets.clear(b))
check(b, 100000, 0)
assert(Bets.undo(b) and Bets.undo(b) and #b.undo == 1)
assert(Bets.select(b, 1) and Bets.remove(b, 5) and b.stakes[5] == 490)
assert(Bets.select(b, 7) and Bets.remove(b, 5) and b.stakes[5] == 0)
assert(not Bets.remove(b, 5))
assert(Bets.undo(b) and Bets.undo(b))
check(b, 98000, 2000)
assert(Bets.lock(b) and b.locked and not Bets.lock(b))
assert(not Bets.open(b) and not Bets.add(b, 1) and not Bets.undo(b) and not Bets.refill(b))
assert(not Bets.remove(b, 10) and not Bets.double(b) and not Bets.select(b, 1) and not Bets.clear(b))
assert(not Bets.settle(b, 0, 1) and not Bets.settle(b, 49, 1) and not Bets.settle(b, 2, 0))
assert(not Bets.settle(b, 19, .5) and not Bets.settle(b, 19, 26))
assert(not Bets.settle(b, 19, 3))
assert(not Bets.settle(b, 19, 3, {side=1,red=8,landed=false}))
assert(not Bets.settle(b, 19, 3, {side=1,red=100,landed=true}))
assert(not Bets.settle(b, 19, 3, {side=1,red=8,landed=true,demo=true}))
assert(not Bets.settle(b, 2, 3, landed(19)))
assert(Bets.settle(b, 19, 3, landed(19))) -- Payday threefold returns 5 + 5 * 12 * 3 = 185 credits.
local win = b.receipt
assert(win.id == 5 and win.stake == 2000 and win.returned == 18500 and win.net == 16500)
assert(not Bets.settle(b, 19, 3) and not Bets.settle(b, 12, 1) and not Bets.repeatLast(b))
assert(#b.history == 1 and b.history[1] == win and b.locked)
check(b, 116500, 2000)
assert(Bets.open(b) and not Bets.open(b) and b.round == 2 and not b.receipt)
check(b, 116500, 0)

-- Watching a round earns nothing and leaves the previous paid slip available to repeat.
assert(Bets.lock(b) and not Bets.settle(b,1,25) and Bets.settle(b,1,25,landed(1)))
assert(b.receipt.stake == 0 and b.receipt.net == 0 and b.history[2] == win)
assert(Bets.open(b) and Bets.repeatLast(b))
check(b, 114500, 2000)
assert(Bets.repeatLast(b) and Bets.undo(b) and b.stakes[8] == 500)
assert(Bets.lock(b) and Bets.settle(b, 2, 12)) -- Matched 1, but the slip only covers specials.
assert(b.receipt.returned == 0 and b.receipt.net == -2000 and b.balance == 114500)

-- A failed group, repeat or double must leave every ticket and the available undo unchanged.
b = Bets.new()
assert(Bets.select(b, 7) and Bets.add(b, 1))
assert(not Bets.add(b, 9) and #b.undo == 1 and b.stakes[1] == 50000)
assert(Bets.double(b) and not Bets.double(b) and not Bets.refill(b))
check(b, 0, 100000)
assert(Bets.lock(b) and Bets.settle(b, 3, 1) and not Bets.refill(b))
assert(Bets.open(b) and Bets.refill(b) and not Bets.refill(b))
assert(Bets.add(b, 8) and not Bets.repeatLast(b) and b.stakes[1] == 0 and #b.undo == 1)
check(b, 50000, 50000)

-- Independently tally every physical pocket, then check its advertised return and every reel pair.
local ids = {[1]=1, [2]=2, [5]=3, [10]=4, Payday=5, ["Pink Slip"]=6, ["The Vault"]=7, ["Blast Off"]=8}
local pays = {1,2,5,10,12,20,20,20}
for id, n in ipairs({19,13,7,4,2,1,1,1}) do assert(Bets.counts[id] == n) end
local pair = Reels.new()
for symbol=1,Reels.symbols do
    for reward=1,Reels.multipliers do
        assert(Reels.start(pair, symbol, reward))
        Reels.update(pair, Reels.duration)
        for sector=1,Reels.pockets do
            local outcome = Reels.outcome(sector)
            local id = ids[outcome]
            local factor = outcome == pair.feature and pair.value or 1
            local returned = 10 * (1 + pays[id] * factor)
            b = Bets.new()
            assert(Bets.select(b, 1) and Bets.add(b, 9) and Bets.add(b, 10))
            assert(Bets.lock(b) and Bets.settle(b, sector, Reels.resolve(pair, sector), landed(sector)))
            local receipt = b.receipt
            assert(receipt.id == id and receipt.factor == factor and receipt.sector == sector)
            assert(receipt.returned == returned and receipt.net == returned - 80)
            check(b, 99920 + returned, 80)
        end
    end
end

-- Only the revealed safe can pay. A boost multiplies profit, never the returned chip.
b = Bets.new()
assert(Bets.add(b,7) and Bets.lock(b))
local safe=landed(31)
safe.landed=false
assert(not Bets.settle(b,31,25,safe) and not Bets.settle(b,31,1,landed(19)))
safe.landed, safe.prize=true,200
assert(not Bets.settle(b,31,25,safe))
safe.values[62]=200
assert(Bets.settle(b,31,25,safe) and b.receipt.safe==62)
assert(b.receipt.returned==500*5001 and not Bets.settle(b,31,25,safe))
b=Bets.new()
b.balance=math.maxinteger
assert(not Bets.add(b,7))

-- The physical collector decides the prize. No provisional, duplicate or
-- cross-cabinet credits, including at the largest possible match.
b=Bets.new()
assert(Bets.add(b,6) and Bets.lock(b))
local drop=landed(10)
drop.landed=false
assert(not Bets.settle(b,10,25,drop) and not Bets.settle(b,10,25))
assert(not Bets.settle(b,10,1,landed(31)) and not Bets.settle(b,31,1,drop))
drop.landed,drop.prize=true,100
assert(not Bets.settle(b,10,25,drop))
drop.values[9]=100
assert(Bets.settle(b,10,25,drop) and b.receipt.tray==9 and b.receipt.returned==500*2501)
assert(not Bets.settle(b,10,25,drop))
b=Bets.new()
b.balance=math.maxinteger
assert(not Bets.add(b,6))

-- Exercise real reload state bounds with many edits and many completed rounds.
b = Bets.new()
assert(Bets.select(b, 1))
for i=1,100 do assert(Bets.add(b, 1)) end
assert(#b.undo == 64)
for i=1,64 do assert(Bets.undo(b)) end
assert(not Bets.undo(b))
check(b, 99640, 360)
assert(Bets.clear(b))
local expected = b.balance
for round=1,3000 do
    local sector = 1 + round % 48
    assert(Bets.add(b, 1) and Bets.lock(b) and #b.undo == 0)
    assert(Bets.settle(b, sector, 1, landed(sector)))
    expected = expected + (Reels.outcome(sector) == 1 and 10 or -10)
    assert(#b.history == math.min(21,round) and b.history[1].sector == sector)
    assert(Bets.open(b))
    check(b, expected, 0)
end
assert(b.history[21].sector == 1 + (3000 - 20) % 48 and b.round == 3001)
print("Crazy Wheel credits passed 3840 reel and pocket combinations and 3000 consecutive rounds")
