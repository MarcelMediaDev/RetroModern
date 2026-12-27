-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Scripts/Lua/DebtLedger.lua
--  Description: Keep the desktop's Crazy Wheel reservations and settlements in the current checkpoint.
-- =====================================================================================================================

local Book = require("WebBook")
local Ledger = {}

-- Ticket order follows Bets.lua. The desktop independently prices the
-- committed stops from Reels.lua before accepting the guest's receipt.
local pockets = {
    8,1,3,2,4,1,2,1,3,6,1,2,
    1,4,2,1,3,1,5,2,1,3,1,2,
    1,2,3,1,2,1,7,4,1,2,1,3,
    2,1,4,5,1,2,1,3,1,2,1,2
}
local symbols = {5,4,7,3,6,2,8,1}
local multipliers = {2,3,5,4,8,12,15,20,25,10}
local maximum = {1,2,5,10,50,100,200,100}
local options = {1,1,1,1,1,1,108,3}
local empty, opening = "0,0,0,0,0,0,0,0", 100000
local invalid = "The table could not confirm this round. Reopen Crazy Wheel."

local function integer(n,lo,hi)
    return math.type(n)=="integer" and n>=lo and n<=hi
end

local function list(text,count,lo,hi)
    if type(text)~="string" or #text>count*20 then return end
    local values,total = {},0
    for token in text:gmatch("[^,]+") do
        local amount = math.tointeger(token)
        if not integer(amount,lo,hi) or amount>math.maxinteger-total then return end
        values[#values+1],total = amount,total+amount
    end
    if #values==count and table.concat(values,",")==text then return values,total end
end

local function credits(amount)
    -- WebBook limits numeric fields to 1e12. Large jackpots stay exact
    -- without changing the WEB1 format or touching Marcel's bank balance.
    return amount>1000000000000 and tostring(amount) or amount
end

local function commit(net,changes)
    local old = {}
    for k,v in pairs(changes) do
        old[k],net.data[k] = net.data[k],v
    end
    Book.commit(net)
    if not net.failed then return true end
    for k in pairs(changes) do net.data[k]=old[k] end
    return false,"Could not save this round. Reopen Crazy Wheel to resume."
end

local function nextRound(round,balance,last)
    return {cwRound=round,cwBalance=credits(balance),cwSeed=math.random(1,2147483646),
            cwLast=last,cwLocked=false,cwStakes=empty,cwPick=0,cwPocket=0,
            cwSymbol=0,cwMultiplier=0,cwAwards=""}
end

local function ticket(pocket,symbol,multiplier,awards)
    if not integer(pocket,1,#pockets) or not integer(symbol,1,#symbols)
        or not integer(multiplier,1,#multipliers) then return end
    local id = pockets[pocket]
    local choices = list(awards,options[id],1,maximum[id])
    if not choices or id<=4 and choices[1]~=maximum[id] then return end
    return id,choices,symbols[symbol]==id and multipliers[multiplier] or 1
end

-- One ticket index per settled stop, newest first. Older books have no
-- history, and bad display data must never prevent a valid settlement.
local function history(d)
    local h=d.cwHistory
    return type(h)=="string" and #h<=21 and not h:find("[^1-8]") and h or ""
end

-- One opening programme per browser session, shared with the guest and
-- phone. Keep it outside net.data so it cannot enter the saved ledger.
function Ledger.earlier(net)
    if net.cwEarlier then return net.cwEarlier end
    local stops={5,6,7,8}
    for i=5,21 do
        local n=math.random(43)
        stops[i]=n<=19 and 1 or n<=32 and 2 or n<=39 and 3 or 4
    end
    for i=#stops,2,-1 do
        local j=math.random(i)
        stops[i],stops[j]=stops[j],stops[i]
    end
    net.cwEarlier=table.concat(stops)
    return net.cwEarlier
end

local function open(net)
    local d = net.data
    if not d.cwRound then
        local ok,err = commit(net,nextRound(1,opening,empty))
        if not ok then return false,err end
    end
    local balance = math.tointeger(d.cwBalance)
    local _,total = list(d.cwStakes,8,0,math.maxinteger)
    if not integer(d.cwRound,1,1000000000000) or not integer(d.cwSeed,1,2147483646)
        or not integer(balance,0,math.maxinteger) or not total or total>math.maxinteger-balance
        or not list(d.cwLast,8,0,math.maxinteger) or type(d.cwLocked)~="boolean" then return false,invalid end
    if d.cwLocked then
        local id = ticket(d.cwPocket,d.cwSymbol,d.cwMultiplier,d.cwAwards)
        if not id or not integer(d.cwPick,0,options[id]==1 and 0 or options[id]) then return false,invalid end
    elseif total~=0 or d.cwPick~=0 then return false,invalid end
    rm.guest.send("cw.open",d.cwRound,balance+total,d.cwSeed,d.cwLocked,d.cwPick,d.cwStakes,d.cwLast,history(d),d.cwPocket,Ledger.earlier(net))
    return true
end

local function lock(net,balance,stakes,pocket,symbol,multiplier,awards)
    local d = net.data
    if d.cwLocked then
        if d.cwStakes==stakes and d.cwPocket==pocket and d.cwSymbol==symbol and
            d.cwMultiplier==multiplier and d.cwAwards==awards and math.tointeger(d.cwBalance)==balance then
            return true
        end
        return false,invalid
    end
    local values,total = list(stakes,8,0,math.maxinteger)
    local funds = math.tointeger(d.cwBalance)
    if not values or not integer(balance,0,math.maxinteger-total)
        or not ticket(pocket,symbol,multiplier,awards) then return false,invalid end
    -- A free refill is available only below the smallest chip.
    if balance+total~=funds and not (funds<10 and balance+total==opening) then return false,invalid end
    for i,n in ipairs(values) do
        if n%10~=0 or n>(math.maxinteger-balance)//(1+25*maximum[i]) then return false,invalid end
    end
    return commit(net,{cwLocked=true,cwBalance=credits(balance),cwStakes=stakes,cwPocket=pocket,
                       cwSymbol=symbol,cwMultiplier=multiplier,cwAwards=awards})
end

local function pick(net,index)
    local d = net.data
    local count = d.cwLocked and options[pockets[d.cwPocket]]
    if not count or count==1 or not integer(index,1,count) then return false,invalid end
    if d.cwPick==index then return true end
    if d.cwPick~=0 then return false,invalid end
    return commit(net,{cwPick=index})
end

local function settle(net,returned,balance,pocket,factor,base)
    local d = net.data
    if not d.cwLocked or d.cwPocket~=pocket then return false,invalid end
    local id,choices,boost = ticket(pocket,d.cwSymbol,d.cwMultiplier,d.cwAwards)
    local stakes,total = list(d.cwStakes,8,0,math.maxinteger)
    if not id or not stakes or boost~=factor then return false,invalid end
    local value = choices[#choices==1 and 1 or d.cwPick]
    if not value or value~=base then return false,invalid end
    local gain = 1+value*boost
    local held = math.tointeger(d.cwBalance)
    if stakes[id]>(math.maxinteger-held)//gain then return false,invalid end
    local paid = stakes[id]*gain
    if paid~=returned or held+paid~=balance then return false,invalid end
    local last = total>0 and d.cwStakes or d.cwLast
    local nextBook=nextRound(d.cwRound+1,held+paid,last)
    nextBook.cwHistory=tostring(id)..history(d):sub(1,20)
    return commit(net,nextBook)
end

local transitions = {["cw.lock"]=lock, ["cw.pick"]=pick, ["cw.settle"]=settle}
function Ledger.receive(p,name,round,...)
    local net = p.net
    if name=="cw.ready" then return open(net) end
    local step = transitions[name]
    if not step or not integer(round,1,1000000000000) or not net.data.cwRound then return false,invalid end
    if round<net.data.cwRound then
        -- A dropped acknowledgement can cause the guest to repeat the
        -- previous settlement. Its funds were already committed.
        if step==settle and round==net.data.cwRound-1 then rm.guest.send("cw.ack",round,"settle") end
        return true
    end
    if round~=net.data.cwRound then return false,invalid end
    local ok,err = step(net,...)
    if not ok then return false,err end
    rm.guest.send("cw.ack",round,name:sub(4))
    return true
end

return Ledger
