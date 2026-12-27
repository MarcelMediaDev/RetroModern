-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/VaultTest.lua
--  Description: Check the committed prize wall, one-shot choice, timeout and reveal across show rates.
-- =====================================================================================================================

package.path = "Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;" .. package.path
local Vault = require("Vault")
assert(Vault.shuffle==9.35 and Vault.open==10 and Vault.lock==18 and Vault.reveal==19 and Vault.duration==28.5)

local function checkBoard(values)
    local counts = {[2]=10,[5]=20,[8]=10,[10]=20,[15]=8,[20]=14,[25]=8,
                    [30]=6,[40]=2,[50]=4,[75]=2,[100]=2,[150]=1,[200]=1}
    assert(#values==108)
    for _,n in ipairs(values) do
        assert(n<=Vault.maximum and math.type(n)=="integer")
        counts[n] = counts[n]-1
    end
    for _,n in pairs(counts) do assert(n==0) end
end

math.randomseed(365)
local idle = {}
for i=1,108 do idle[i]=Vault.display(i) end
checkBoard(idle)
local board = Vault.start()
checkBoard(board.values)
checkBoard(board.hidden)
assert(table.concat(board.values,",")~=table.concat(board.hidden,","))
local symbols = {}
for _,icon in ipairs(board.icons) do symbols[icon] = (symbols[icon] or 0)+1 end
assert(#board.icons==108)
for i=1,9 do assert(symbols[i]==12) end
local nextDraw = math.random()

-- Visit every safe on the same committed board. Waiting longer, hovering or
-- pressing twice must never change the result or consume the next draw.
local sum = 0
for i=1,108 do
    math.randomseed(365)
    local p = Vault.start()
    assert(not Vault.update(p,5.94) and not Vault.choose(p,i))
    assert(p.values[i]==board.values[i] and p.icons[i]==board.icons[i])
    assert(not Vault.update(p,.01) and not p.hidden and p.values[i]==board.hidden[i])
    assert(not Vault.update(p,.649) and not Vault.choose(p,i))
    local t = i%2==0 and 10 or 17.999
    assert(not Vault.update(p,t-p.elapsed))
    for _,bad in ipairs({0,-1,109,2.5,math.huge,0/0,"1",true,{}}) do
        assert(not Vault.choose(p,bad))
    end
    p.hover = 1+i%108
    assert(Vault.choose(p,i) and not Vault.choose(p,1+i%108))
    assert(not p.hover and not p.auto and p.pick==i and p.prize==board.hidden[i])
    assert(not Vault.update(p,18.999-p.elapsed) and not Vault.prize(p))
    assert(Vault.update(p,19-p.elapsed) and p.landed and Vault.prize(p)==board.hidden[i])
    assert(not Vault.update(p,20) and not Vault.choose(p,i) and p.elapsed==Vault.duration)
    assert(math.random()==nextDraw)
    sum = sum + Vault.prize(p)
end
assert(sum==108*20)

-- Simulate a script reload while covered. The new module receives the same
-- plain data, without asking the random generator for a new layout.
local p = Vault.start()
local default = p.fallback
local prize = p.hidden[default]
assert(not Vault.update(p,9.1))
package.loaded.Vault = nil
Vault = require("Vault")
assert(Vault.update(p,100) and p.pick==default and p.auto and Vault.prize(p)==prize)
assert(not Vault.update(p,1) and p.elapsed==Vault.duration)
assert(not Vault.prize(nil) and not Vault.prize({side=1,red=12,landed=true}))
p.prize = 0
assert(not Vault.prize(p))
p.prize,p.values[default] = prize,0
assert(not Vault.prize(p))

for _,hz in ipairs({10,30,60,144,240}) do
    p = Vault.start()
    local expected = p.hidden[p.fallback]
    local lock,reveal=math.ceil(14.6*hz),math.ceil(15.6*hz)
    for frame=1,23*hz do
        local paid = Vault.update(p,1/hz)
        assert(paid==(frame==reveal))
        assert(p.elapsed<.9 or p.elapsed>=4.3)
        assert(p.elapsed<23.85 or p.elapsed>=26.25)
        if frame<lock then assert(not p.pick)
        else assert(p.pick==p.fallback and p.auto and not Vault.choose(p,1)) end
        if frame<reveal then assert(not Vault.prize(p))
        else assert(Vault.prize(p)==expected) end
    end
    assert(p.elapsed==Vault.duration)
end
print("Vault passed all 108 safes, 20x mean, one reveal, timeout, reload and five show rates")
