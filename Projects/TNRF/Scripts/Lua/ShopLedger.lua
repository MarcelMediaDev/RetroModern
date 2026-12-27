-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/ShopLedger.lua
--  Description: Shared account and parcel operations in the offline shops. Amounts are in pence.
-- =====================================================================================================================

local Ledger={}
local function note(c,message)
    c.temp.shopNote={site=c.site,page=c.page,message=message}
    c.reveal("shopNote")
end

-- The server-side equivalent is one shared ledger, even with two tabs or devices open.
local function post(c,amount,merchant)
    local d=c.data
    if amount<0 then
        if d.shopFrozen then
            note(c,"Card frozen. Thaw it at Mild Panic Bank before trying again.")
            return false
        end
        if d.balance+amount<0 then
            note(c,"Declined. Your bank has suggested a quiet night in.")
            return false
        end
    end
    d.balance=d.balance+amount
    for i=6,2,-1 do
        d["shTo"..i]=d["shTo"..(i-1)]
        d["shSum"..i]=d["shSum"..(i-1)]
    end
    d.shTo1,d.shSum1=merchant,amount
    return true
end
local function pending(d) return d.delivery=="pending" or d.delivery=="arrived" end
local function ship(c,item,cost)
    local d=c.data
    d.shopItem,d.shopCost,d.delivery=item,cost,"pending"
    d.shOrder=(d.shOrder or 0)+1
    d.shRating=nil
    c.go("parcel/home")
end

Ledger.post,Ledger.pending,Ledger.ship,Ledger.note=post,pending,ship,note
return Ledger
