-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/ShopVans.lua
--  Description: OnlyVans local classifieds, seller enquiries, inspections, credit quotes and guestbook.
-- =====================================================================================================================

local P=require("ShopPrint")
local box,hit=P.box,P.hit
local Vans={}

-- The watch keys also drive Barry's profile and Debbie's forum post.
local ads={
    {"Wet in Worcester","A Transit, single owner",675,"bluevan","Mick",6,"98,410","1997","Diesel","Diglis",
     "Damp inside. Doors open both ways. Gets through a surprising amount of rubber. Formerly the council pool vehicle.",
     "Is that a pool in the back?","Yes. We've had a lot of rain. Buyer to supply own lifeguard.",
     "Fitted a plug last week to keep the water out. It's keeping it in.","flood","wire/classifieds/3","Furniture to match"},
    {"Long wheelbase looking for fun","Former milk round",1100,"whitevan","VHS_Viv",14,"32,054","1998","Electric","St John's",
     "Runs on batteries. Can go all night provided your idea of all night is 14 minutes round the back of the Co-op.",
     "Is the mileage genuine?","Absolutely. Our apprentice put the numbers on himself.",
     "Advisory on the reverse alarm. It keeps asking people if they want any eggs.","street","plenty/p1","More about Viv"},
    {"Barry's massive hose","Pressure washer with free van",40,"redvan","Barry, 63",1,"86,000","2006","Diesel","Warndon",
     "Spares or repair. Wife says it has to go. Pressure washer has no pressure. Van makes an expensive noise when you think about turning it on.",
     "Still available, Barry?","Sadly yes. Someone offered me a tortoise. I already have his brother.",
     "Can't test the side door. Please remove the hose first. Same advisory since 2017.","road","mumsthreat/2","Wife's version"},
    {"Filthy weekend away","Camper conversion",2490,"camper","Dave",7,"112,970","1988","Petrol","Blackpole",
     "One mattress, two gas rings, four separate civil claims. Last MOT carried out by my eldest. Beautiful handwriting for six.",
     "Any service history?","We had a lovely little service when the previous owner went.",
     "Tester drew a purple cat in the box marked major defects. Read into that what you will.","pub","plenty/p4","Meet Dave"},
    {"White van, very discreet","Mobile surveillance unit",395,"whitevan","KevWR1",4,"14,612","2002","Petrol","Dines Green",
     "One-way glass, kettle, radio scanner. Lettering on side says Normal Van. Comes with ladder glued on for credibility.",
     "Can I come and have a look?","You did on Tuesday. Blue hoodie. You went to the bakery afterwards.",
     "The brake test was filmed from three angles and sold back to me on a DVD.","market","chatter/8","Check his references"},
    {"Looking for a quick unload","Ex delivery fleet",260,"redvan","Darren",2,"218,190","2004","Diesel","WR1",
     "Four owners since breakfast. Boot contains 62 undelivered parcels. Van is parked in a safe place. See if you can work it out from the photo.",
     "Does it have sat nav?","Yes. It thinks everyone's in the river. One time it was right.",
     "Rear tyres worn through. Front tyres are waiting for a neighbour to sign for them.","river","parcel","Where is my parcel?"}
}

local function link(c,path,label)
    return c.link("go:"..path,label,"ovLink")
end
local function tag(c,a,label,on)
    return c.link(a,label,on and "ovSelected" or "ovTab")
end
local function mast(c)
    local count=0
    for i=1,#ads do if c.data["shWatch"..i] then count=count+1 end end
    local digits=""
    for num in tostring(1000037+count):sub(2):gmatch(".") do digits=digits..box("ovDigit",num) end
    local counter=box("ovCounter",box("ovSmall","VISITORS")..box("ovRow",digits))
    local word=hit(c,"go:onlyvans","ovWord","Only<span class=\"ovGold\">Vans</span><span class=\"ovDot\">.co.uk</span>")
    local sponsor=not c.mobile and c.ad("dating","ovPartner") or ""
    local nav=tag(c,"go:onlyvans","Showroom",c.page=="home")..tag(c,"go:onlyvans/watching","Watching ("..count..")",c.page=="watching")..
        tag(c,"go:onlyvans/club","Guestbook",c.page=="club")
    if not c.mobile then nav=nav..tag(c,"go:bank/home","Finance")..tag(c,"go:parcel/home","Parts tracking") end
    return box("ovMast",word..sponsor..counter)..box("ovNav",nav)..P.alert(c)
end

local function gallery(c)
    local t=c.temp
    local watch=c.page=="watching"
    local filter=tag(c,"all","All",not t.ovFilter)..tag(c,"cheap","Under £500",t.ovFilter=="cheap")..
        tag(c,"diesel","Diesel",t.ovFilter=="diesel")
    local lead=box("ovToolbar",box("ovHot",watch and "WATCH LIST" or "HOT SINGLES IN YOUR AREA")..box("ovRow",filter))
    local results={}
    for i,v in ipairs(ads) do
        if (not watch or c.data["shWatch"..i]) and
            (not t.ovFilter or (t.ovFilter=="diesel" and v[9]=="Diesel") or (t.ovFilter=="cheap" and v[3]<500)) then
            local sale="onlyvans/"..i
            local thumbnail=hit(c,"go:"..sale,"ovPic",c.photo(v[4],"ovThumb")..box("ovSticker","£"..v[3]))
            local desc=link(c,sale,v[1])..box("ovSpecs",v[8].."  /  "..v[9].."  /  "..v[7].." mi")..
                box("ovSeller",c.portrait(v[6],"ovAvatar")..box("ovText",v[5].."<br/>"..v[10]))
            results[#results+1]=box("ovCard",thumbnail..box("ovListing",desc))
        end
    end
    if #results==0 then
        results[1]=box("ovCopy","Nothing here. We can show you something in a different colour.")..
            c.link("all","Clear filters","ovBtn")..link(c,"onlyvans","View all adverts")
    end
    local grid=box("ovGrid",table.concat(results))
    local rail=box("ovRail",box("ovHot","DEALER OF THE WEEK")..
        hit(c,"go:onlyvans/3","ovDeal",c.portrait(1,"ovBarry")..box("ovText","BARRY<br/>0 sold<br/>1 dispute"))..
        link(c,"wire/classifieds/1","Also in the Wire")..box("ovHot","SINGLES")..c.ad("divine","ovOnSide")..
        link(c,"onlyvans/club","Sign our guestbook"))
    return lead..box("ovPage",grid..rail)
end

local function ad(c)
    local i=P.index(c,ads)
    local v,t,d=ads[i],c.temp,c.data
    local alt=t.ovScene==i
    local image=alt and P.localPhoto(c,v[15],"ovHero") or c.photo(v[4],"ovHero")
    local gallery=hit(c,"photo","ovPic",image..box("ovSticker","£"..v[3]))
    local more=box("ovRow",c.link("photo",alt and "1. Vehicle" or "2. Location","ovBtn")..
        c.link("go:onlyvans/"..(i%#ads+1),"Next van >>","ovBtn"))
    local left=box("ovGallery",gallery..more..box("ovSmall","NO PAYMENTS BY CHEQUE, IOU OR LIVESTOCK"))
    local right=box("ovHot","ADVERT   /   WV000"..i)..
        box("ovSeller",c.portrait(v[6],"ovAvatar")..box("ovText",v[5].."   /   "..v[10].."<br/>"..v[2]))..
        box("ovCopy",v[11])..box("ovSpecs",v[7].." miles   /   "..v[8].."   /   "..v[9])..
        box("ovRow",c.link("watch",d["shWatch"..i] and "Unwatch" or "Watch","ovBtn")..
        c.link("mot","MOT","ovBtn")..c.link("finance","Finance","ovBtn"))
    if t.ovTool==i then
        right=right..P.badge("ovTest","ovQuote",v[14])
    elseif t.ovTool==-i then
        local term=t.ovTerm or 12
        right=right..P.badge("ovTest","ovQuote",box("ovText","Pay "..c.money(math.ceil(v[3]*149/term)).." a month for "..term.." months. Total "..c.money(math.ceil(v[3]*149/term)*term)..".")..
            box("ovRow",c.link("term","Change term","ovBtn")..link(c,"bank","Bank")))
    end
    right=right..c.link("query",v[12],"ovLink")
    if t.shReply==i then right=right..P.badge("ovChat","ovQuote",v[13]) end
    if i==3 then right=right..link(c,"chatter/6","Seller profile") end
    right=right..link(c,v[16],v[17])
    return box("ovTitle",v[1])..box("ovPage",left..box("ovInfo",right))..c.ad("parcel","ovStrip")
end

local notes={
    {"Debbie H","Is it possible to remove a user, and can you come round and do it please x"},
    {"Mick","Big shout out to the bloke who supplied my tow bar. If you could pop back to the roundabout there's a little caravan there we need to have a chat about."},
    {"Admin","Sorry about yesterday. We have found the missing full stop in the finance calculator. Congratulations to the bloke from Bromyard who now owns the business."}
}
local messages={
    {"Is this site secure?","Yes. The password is in a sealed envelope under my keyboard."},
    {"Is Barry still available?","He is now. Debbie's had the locks changed."},
    {"How do I unsubscribe?","You've joined the mailing list. Welcome aboard!"}
}
local function club(c)
    local s=box("ovTitle","Sign our guestbook")
    for _,row in ipairs(notes) do s=s..box("ovQuote",box("ovSpecs",row[1])..row[2]) end
    if c.data.ovPosted then
        local a=messages[c.data.ovPosted]
        if a then s=s..box("ovQuote","Marcel   /   "..a[1].."<br/>Admin   /   "..a[2]) end
        s=s..c.link("eraseNote","Delete my entry","ovBtn")
    else
        for i,row in ipairs(messages) do s=s..c.link("post"..i,row[1],"ovLink") end
    end
    return s..c.ad("dating","ovStrip")
end
function Vans.draw(c)
    local header=mast(c)
    local body=c.page=="club" and club(c) or tonumber(c.page) and ad(c) or gallery(c)
    return box("ov",header..body..box("ovFooter","OnlyVans 2004   /   Best viewed at work when your boss is on lunch"))
end
function Vans.act(c,a)
    local i=P.index(c,ads)
    local t,d=c.temp,c.data
    local j=tonumber(a:match("^post([123])$"))
    if a=="query" then t.shReply=i c.reveal("ovChat")
    elseif a=="watch" then
        d["shWatch"..i]=not d["shWatch"..i]
        if d["shWatch"..i] then
            c.notice("OnlyVans","Price alert! "..ads[i][2].." is exactly the same price as when you looked.","onlyvans/"..i)
        end
    elseif a=="photo" then t.ovScene=t.ovScene~=i and i or nil
    elseif a=="mot" then t.ovTool=t.ovTool~=i and i or nil c.reveal("ovTest")
    elseif a=="finance" then t.ovTool=t.ovTool~=-i and -i or nil c.reveal("ovTest")
    elseif a=="term" then t.ovTerm=t.ovTerm==36 and 12 or (t.ovTerm or 12)+12
    elseif a=="cheap" or a=="diesel" then t.ovFilter=a
    elseif a=="all" then t.ovFilter=nil
    elseif j and not d.ovPosted then
        d.ovPosted=j
        c.notice("OnlyVans Webmaster",messages[j][2],"onlyvans/club")
    elseif a=="eraseNote" then d.ovPosted=nil end
end
function Vans.index(add)
    for i,v in ipairs(ads) do
        add("onlyvans/"..i,v[1],v[2].."  /  £"..v[3],v[5].." "..v[10])
    end
end
return Vans
