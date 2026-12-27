-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/NetShop.lua
--  Description: Dispatch local classifieds, dining, rental and bakery pages through the shared ledger.
-- =====================================================================================================================

local Shop={}
local ledger=require("ShopLedger")
local pages={
    rightmoan=require("ShopHomes"),crumbs=require("ShopBakery"),
    onlyvans=require("ShopVans"),mealdealers=require("ShopMeals")
}
function Shop.draw(c) return pages[c.site].draw(c) end
function Shop.act(c,a)
    c.temp.shopNote=nil
    pages[c.site].act(c,a,ledger)
end
function Shop.tick(c,dt)
    if c.site=="crumbs" then return pages.crumbs.tick(c,dt) end
end
return Shop
