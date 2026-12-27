-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/ShopPrint.lua
--  Description: Shared local paths, notices and image hit targets in Worcester's online shops.
-- =====================================================================================================================

local P={}
function P.box(style,html)
    return '<div class="'..style..'">'..html..'</div>'
end
function P.hit(c,action,style,html)
    return '<div class="'..style..'" '..c.attr(action)..'>'..html..'</div>'
end
function P.badge(id,style,html)
    return '<div id="'..id..'" class="'..style..'">'..html..'</div>'
end
function P.alert(c)
    local n=c.temp.shopNote
    if n and n.site==c.site and n.page==c.page then return P.badge("shopNote","shAlert",c.esc(n.message)) end
    return ""
end
function P.index(c,items)
    local i=tonumber(c.page)
    return i and items[i] and math.floor(i) or 1
end
function P.localPhoto(c,key,style)
    return '<img class="'..style..'" src="'..c.img("wire/"..key):gsub("%.png$", ".jpg")..'"/>'
end
return P
