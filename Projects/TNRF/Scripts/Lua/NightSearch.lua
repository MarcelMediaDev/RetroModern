-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/NightSearch.lua
--  Description: Offline Gander directory and article index built from the playable sites.
-- =====================================================================================================================
local Search={}
local desk=require("PressDesk")
local stories=require("WireStories")

-- Build once when the flat loads. Only public content enters the search engine.
function Search.build(sites)
    local index={}
    local function add(path,title,summary,tags)
        index[#index+1]={path,title,summary,(path.." "..title.." "..summary.." "..(tags or "")):lower()}
    end
    for _,v in ipairs(sites) do add(v[1],v[2],v[5],v[6]) end
    for i,v in ipairs(stories) do add("wire/"..i,v.title,v.deck,v.writer.." "..v.section) end
    for i,v in ipairs(desk.offended) do add("offended/"..i,v[2],v[1],v[4]) end
    require("PressMums").index(add)
    for i,v in ipairs(desk.chatter) do add("chatter/"..i,v[2],v[5],v[3]) end
    for i,v in ipairs(desk.linkedout) do add("linkedout/"..i,v[2],v[3],v[4]) end
    for i,v in ipairs(desk.jobs) do add("linkedout/job"..i,v[1],v[2].."  /  "..v[3],v[4]) end
    require("ShopHomes").index(add)
    require("ShopVans").index(add)
    require("ShopMeals").index(add)
    require("OddVideo").index(add)
    require("OddSingles").index(add)
    add("wire/classifieds","The small ads","Buy, sell or swap with the good people of Worcester.")
    add("wire/weather","Worcester weather","Find the forecast for your neighbourhood.","rain flood")
    add("bank/pot","Emergency fund","Start saving with Mild Panic.")
    add("parcel/driver","Meet Darren","The man currently holding your dinner.")
    add("crumbs/quiz","Biscuit quiz","Discover where you stand in the biscuit tin.")
    add("discredit/calculator","Entitlement calculator","See what a miracle could cost you.")
    add("discredit/appointment","Book an appointment","Universal Discredit can fit you in.")
    add("divine/jobs","Heaven is hiring","Apply for a celestial posting.")
    add("divine/prayer","Submit a prayer","For urgent enquiries, please hold.")
    add("mealdealers/deals","MealDealers offers","Worcester midnight meal deals and vouchers.")
    add("bank/card","Manage your card","Freeze your Mild Panic card or change its finish.")
    add("parcel/track","Track your parcel","Find out what Darren has done with your delivery.")
    add("divine/confess","Express confession","Get a personalised penance in three clicks.")
    add("divine/tracking","Track your prayers","Review replies from our West Midlands office.")
    require("DebtSite").index(add)
    return index
end

function Search.find(index,query,limit,emit)
    local terms={}
    for word in query:lower():gmatch("%w+") do terms[#terms+1]=word end
    local count=0
    for _,entry in ipairs(index) do
        local match=true
        for _,word in ipairs(terms) do
            if not entry[4]:find(word,1,true) then match=false break end
        end
        if match then
            emit(entry[1],entry[2],entry[3])
            count=count+1
            if count==limit then break end
        end
    end
end
return Search
