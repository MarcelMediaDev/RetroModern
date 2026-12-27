-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/NetMedia.lua
--  Description: Shared Gander editorial photography, favicons and cross-site advertising.
-- =====================================================================================================================
local Media={}
local frames={}
local function atlas(asset,w,h,cols,keys,inset)
    local n=0
    for key in keys:gmatch("%S+") do
        frames[key]={asset,string.format('%d %d %d %d',n%cols*w+inset,n//cols*h+inset,w-inset*2,h-inset*2)}
        n=n+1
    end
end
atlas("net-press",384,216,4,"kettle parking dinner bath cat work meeting queue church crown beans football protest clouds angel rain",4)
atlas("net-shop",480,270,3,"lounge studio house damp room cottage flat hall whitevan redvan camper bluevan",5)
atlas("net-food",576,288,2,"chicken chip water curry garlic naan biscuit cookies",4)
atlas("net-gander",1200,400,1,"logo cards courier",6)
atlas("net-people",192,192,4,"p1 p2 p3 p4 p5 p6 p7 p8 p9 p10 p11 p12 p13 p14 p15 p16",3)
atlas("net-icons",128,128,4,"wire rightmoan crumbs chatter sloptube mealdealers bank parcel onlyvans linkedout mumsthreat offended plenty discredit divine gander",3)
atlas("net-banners",1088,272,1,"adbank adcrumbs adparcel addating",5)
atlas("wire-ads",576,384,2,"adonlyvans admealdealers adrightmoan addivine",3)
atlas("wire-specials",1200,300,1,"adglazing adchip",3)
local redirect={glazing="wire/pane",chip="mealdealers",dating="plenty"}

function Media.attach(c)
    c.photo=function(key,class)
        local frame=assert(frames[key],key)
        local src=c.img(frame[1]):gsub("%.png$", ".jpg")
        return '<img class="'..(class or "")..'" src="'..src..'" rect="'..frame[2]..'"/>'
    end
    c.portrait=function(i,class) return c.photo("p"..i,class) end
    c.ad=function(key,class)
        return '<div class="'..(class or "")..' netSponsor" '..c.attr("go:"..(redirect[key] or key))..'>'..
            c.photo("ad"..key)..'</div>'
    end
end
return Media
