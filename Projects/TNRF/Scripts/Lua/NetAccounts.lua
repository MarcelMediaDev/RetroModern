-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/NetAccounts.lua
--  Description: Mild Panic banking and ParcelForceful tracking for Gander on both devices.
-- =====================================================================================================================
local Ledger=require("ShopLedger")
local Print=require("ShopPrint")
local box,hit=Print.box,Print.hit
local Accounts={}

local function row(body) return box("bpRow",body) end
local function label(text) return box("bpMuted",text) end
local function title(text) return box("bpTitle",text) end
local function panel(body) return box("bpPanel",body) end
-- Earlier purchases are part of Marcel's opening statement. Live entries always come first.
local previous={
    {"Crumbs Club",-340,"The loyalty card has now cost more than the biscuits.","go:crumbs","Visit bakery"},
    {"RetroModern",8500,"Expense claim approved. You described a kebab as thermal paste.","go:chatter","Tell the world"},
    {"MealDealers",-1549,"Order delivered to a flat with the same number, in a different city.","go:mealdealers","Order again"},
    {"OnlyVans",-299,"Recurring payment for emails about a Transit with lovely eyes.","go:onlyvans","View adverts"}
}
local function recent(d)
    local entries={}
    for i=1,6 do
        if d["shSum"..i] then entries[#entries+1]={d["shTo"..i],d["shSum"..i]} end
    end
    for _,purchase in ipairs(previous) do
        if #entries<6 then entries[#entries+1]=purchase end
    end
    return entries
end

local function bank(c)
    local d,p=c.data,c.page
    local function pill(a,text) return c.link(a,text,"bpPill") end
    local function link(a,text) return c.link(a,text,"bpLink") end
    local function pair(left,right)
        return box("bpGrid",box("bpLeft",left)..box("bpRight",right))
    end
    -- Keep the first confirm action on the account and card pages.
    local freeze=(p=="home" or p=="help" or p=="card") and
        pill("freeze",d.shopFrozen and "Thaw card" or "Freeze card") or ""
    local function tab(path,text)
        return c.link("go:bank/"..path,text,p==path and "bpTab bpCurrent" or "bpTab")
    end
    local brand=hit(c,"go:bank","bpBrand",box("bpSymbol","m!")..box("bpLogoText","Mild Panic"))
    local nav=c.service and "" or box("bpNav",tab("home","Overview")..tab("card","Cards")..tab("pot","Savings")..tab("help","Help"))
    local profile=hit(c,"go:bank/help","bpProfile",box("bpDot","")..box("bpSecure","Secure")..box("bpAvatar","MR"))
    local header=box("bpHeader",box("bpBar",brand..(c.mobile and "" or nav)..profile)..(c.mobile and nav or ""))
    local function plastic()
        local skin=d.shopFrozen and 4 or d.bpSkin or 1
        local rings=""
        for j=0,6 do
            rings=rings..'<div class="bpRing" style="right:'..(j*8-(c.mobile and 58 or 72))..'px; top:'..(-92+j*3)..'px;"></div>'
        end
        local graphic=rings..box("bpWord","Mild Panic")..box("bpChip",box("bpContact",""))..
            box("bpDigits",d.shopFrozen and "FROZEN" or "•••• 0412")..box("bpDisk","")..box("bpOverlap","")
        return hit(c,"go:bank/card","bpPlastic bpSkin"..skin,graphic)
    end
    local function hero()
        local cash=box("bpEyebrow","Current account")..box("bpValue",c.money(d.balance))..
            box("bpStatus",d.shopFrozen and "Card frozen" or "Available to spend")
        return box("bpHero",row(box("bpCash",cash)..plastic())..box("bpActions",freeze..pill("go:bank/pot","Move money")))
    end
    local function savings()
        local pot=d.mpPot or 0
        local goal=d.bpTarget or 5000
        local percent=math.min(100,math.floor(pot*100/goal))
        local meter='<div class="bpMeter"><div style="width:'..percent..'%;"></div></div>'
        local amounts=row(box("bpTotal",c.money(pot))..label("of "..c.money(goal)))
        return panel(row(title("Emergency fund")..link("goal","Change goal"))..amounts..meter..
            label(percent==100 and "Fully funded. Go on, have an emergency." or
            (goal==5000 and "One medium-sized emergency" or goal==10000 and "Two trips to the Big Tesco" or "A pint in London"))..
            row(pill("stash","Put £5 aside")..(pot>=500 and pill("return5","Take £5 back") or "")))
    end
    local entries=recent(d)
    local function activity()
        local feed=row(title("Transactions")..link("statement","Statement"))
        for i,v in ipairs(entries) do
            local plus=v[2]>=0
            local icon=box("bpMerchant bpLogo"..((i-1)%4+1),c.esc(v[1]:sub(1,1)))
            local name=box("bpPayee",c.esc(v[1])..label(v[3] and "Last week" or "Today"))
            local amount=box(plus and "bpCredit" or "bpDebit",(plus and "+" or "")..c.money(v[2]))
            feed=feed..hit(c,"go:bank/entry"..i,"bpEntry",icon..name..amount)
        end
        return panel(feed)
    end
    local function feedback()
        return box("bpSurvey",title("How are we doing?")..(d.shRated and
            "Thanks for the five stars. Collect your integrity from any branch still open." or
            "Our boss has bet us a fiver you hate us. Give us five stars and you can have it."..
            row(pill("one","1 star")..pill("five","5 stars"))))
    end
    local function dispute()
        return d.shScam and not d.shRefund and box("bpAlert",title("Was this you?")..
            "PARCE1FORCEFUL took £1.49. Look at the L. Now look at the 1."..row(pill("refund","Dispute charge"))) or ""
    end
    local function advice()
        return panel(title("Avoid courier fraud").."Darren will never ask for a redelivery fee. Darren has never attempted a second delivery."..
            row(pill("go:parcel","Track a parcel")..link("go:parcel/help","Fraud help")))
    end
    local body
    local i=tonumber(p:match("^entry([1-6])$"))
    if p=="pot" then
        body=pair(savings()..panel(title("Instant access").."Your savings earn 0% interest, compounded daily."..
            label("Current account  •  "..c.money(d.balance))..row(pill("go:bank","Back to account"))),activity())
    elseif p=="help" then
        body=pair(dispute()..panel(title("Lost your card?").."Freeze it until you’ve checked yesterday’s jeans."..
            row(freeze..link("go:bank/card","Card settings")))..advice(),feedback()..
            panel(title("Talk to a human").."Our last one left on Friday. You can still read our terrible reviews."..
            row(pill("go:mumsthreat","Read reviews"))))
    elseif p=="card" then
        body=pair(hero()..panel(title("Choose a finish")..
            label(d.shopFrozen and "Thaw your card to see your colour." or ({"Hot flush","Cold sweat","Mild nausea"})[d.bpSkin or 1])..
            row(pill("skin1","Coral")..pill("skin2","Blue")..pill("skin3","Lime"))),dispute()..advice()..feedback())
    elseif i and entries[i] then
        local e=entries[i]
        body=pair(dispute()..panel(label("CLEARED   /   •••• 0412")..title(c.esc(e[1]))..box("bpTotal",c.money(e[2]))..
            (e[3] or "This transaction has been added to your current account statement.")..
            row(pill(e[4] or "go:bank/help",e[5] or "Something wrong?")..link("go:bank","Done"))),activity())
    else
        local main=hero()..dispute()
        if c.mobile then body=main..activity()..savings()..feedback()
        else body=pair(main..savings()..feedback(),activity()..advice()) end
    end
    return box("bpSite",header..Print.alert(c)..box("bpContent",body..label("Mild Panic Bank   /   Your money. Our little secret.")))
end

local function bankAct(c,a)
    local d=c.data
    if a=="freeze" then d.shopFrozen=not d.shopFrozen
    elseif a=="goal" then d.bpTarget=({[5000]=10000,[10000]=1500,[1500]=5000})[d.bpTarget or 5000]
    elseif a=="skin1" or a=="skin2" or a=="skin3" then d.bpSkin=tonumber(a:sub(5))
    elseif a=="stash" and Ledger.post(c,-500,"Emergency fund") then d.mpPot=(d.mpPot or 0)+500
    elseif a=="return5" and (d.mpPot or 0)>=500 then
        d.mpPot=d.mpPot-500
        Ledger.post(c,500,"Emergency withdrawal")
    elseif a=="statement" then
        local rows={"MILD PANIC   /   0412","Available   "..c.money(d.balance),"Savings   "..c.money(d.mpPot or 0)}
        for _,entry in ipairs(recent(d)) do rows[#rows+1]=entry[1].."    "..c.money(entry[2]) end
        c.download("statement.txt",table.concat(rows,"\n"))
        Ledger.note(c,"Statement saved to Files. Try not to open it before bed.")
    elseif a=="one" then Ledger.note(c,"Thank you. Your review is in our special bin.")
    elseif a=="five" and not d.shRated then
        Ledger.post(c,500,"Independent review")
        d.shRated=true
    elseif a=="refund" and d.shScam and not d.shRefund then
        Ledger.post(c,149,"Fraud refund")
        d.shRefund=true
        c.notice("Mild Panic","£1.49 returned. No legitimate courier will ever say please.","bank/home")
    end
end

local function parcel(c)
    local d,p=c.data,c.page
    local step=({pending=1,arrived=2,collected=3})[d.delivery] or 0
    local reference=step>0 and "WR1-000"..(d.shOrder or 1) or "WR1-404"
    local function action(a,text) return c.link(a,text,"pxAction") end
    local function link(path,text) return c.link("go:"..path,text,"pxLink") end
    local function buttons(body) return box("pxRow",body) end
    local function head(text) return box("pxHead",text) end
    local function hint(text) return box("pxHint",text) end
    local function card(content) return box("pxCard",content) end
    local function columns(left,right)
        return box("pxGrid",box("pxLeft",left)..box("pxRight",right))
    end
    local function brand()
        local mark=box("pxMark","»")..box("pxWord",'Parcel<span class="pxPurple">Forceful</span>')
        local tabs=c.service and "" or link("parcel","Track")..link("parcel/driver",c.mobile and "Driver" or "Your driver")..link("parcel/help","Help")
        return box("pxBar",hit(c,"go:parcel","pxName",mark)..box("pxTabs",tabs))
    end
    local function driver()
        local identity=c.portrait(2,"pxFace")..box("pxBio",hint("YOUR DRIVER")..head("Darren  •  WR1"))
        if p~="driver" then return card(buttons(identity)..action("go:parcel/driver","Meet Darren   ›")) end
        return card(buttons(identity)..
            "Darren knows Worcester like the back of his hand. He’s had the postcode written on it since Tuesday."..
            head("98% delivery rate")..hint("Includes roofs and some ambitious throws.")..
            buttons(link("wire/weather","Road conditions")..link("onlyvans/6","His van")))..
            card(head("Message Darren")..action("chat1","How far away are you?")..action("chat2","Did you knock?")..
            action("chat3","Why is my parcel wet?")..
            (c.temp.pxReply and Print.badge("pxReply","pxReply",c.temp.pxReply) or ""))
    end
    local function scam()
        if d.shScam then
            return card(head(d.shRefund and "Refund complete" or "You paid a fake courier.")..
                action("go:bank",d.shRefund and "See refund" or "Dispute with Mild Panic"))
        elseif d.pfReported then
            return card(head("Advert reported").."Our fraud team has asked the advertiser to investigate itself.")
        end
        return box("pxSponsored",hint("SPONSORED   /   PARCE1FORCEFUL")..head("We have your package.")..
            "Dear beloved occupier. Kindly pay £1.49 now or we will return it to the sea."..
            buttons(action("scam","Pay £1.49")..c.link("report","Report","pxLink")))
    end
    local function help()
        local faqs={
            {"Where is my parcel?","Check your front door, your neighbour’s front door and, if the wind’s picked up, the Malverns."},
            {"What does ‘attempted’ mean?","Our driver slowed down sufficiently to read several house numbers."},
            {"How do I refuse delivery?","Stand at your door and wait for it. Nothing puts Darren off like eye contact."},
            {"What is a safe place?","A dry location on your property. The maximum roof pitch is now 35 degrees."}
        }
        local list=head("Delivery questions")
        for i,v in ipairs(faqs) do
            local open=c.temp.pxFAQ==i
            list=list..c.link("faq"..i,(open and "–  " or "+  ")..v[1],"pxQuestion")..(open and box("pxAnswer",v[2]) or "")
        end
        return card(list..action("go:parcel","Back to tracking"))
    end
    local function map()
        local roads=""
        for _,x in ipairs({12,36,68,87}) do roads=roads..'<div class="pxRoad" style="left:'..x..'%;"></div>' end
        for _,y in ipairs({31,69}) do roads=roads..'<div class="pxStreet" style="top:'..y..'%;"></div>' end
        local pin=step==1 and 37 or step>1 and 70 or 15
        return box("pxMap",box("pxPark","")..box("pxRiver","")..roads..box("pxCanal","")..box("pxSiding","")..box("pxCourt","")..
            box("pxBlock","")..box("pxPath","")..box("pxStop","")..box("pxDepot","Foregate St")..
            box("pxTown","Worcester")..box("pxArea","WR1")..
            '<div class="pxPin" style="left:'..pin..'%;">»</div>')..hint("Route illustration   /   Driver position approximate")
    end
    local function track()
        local trail=""
        local stages={"Out for delivery","At your door","Collected"}
        local status=step==0 and "Darren is on his break" or stages[step]
        local options
        if step==0 then
            options="Nothing in transit. Darren is using the downtime to reverse into the other van."..
                buttons(action("go:mealdealers","Order food")..link("crumbs","Claim rewards"))
        else
            for i,v in ipairs(stages) do
                trail=trail..box(i<=step and "pxDone" or "pxWait",box("pxStep",i)..box("pxStepName",v))
            end
            options=box("pxItem",c.esc(d.shopItem or "Order").."   /   "..c.money(d.shopCost or 0))..trail
            if step==1 then
                options=options..hint("PREFERRED SAFE PLACE")..buttons(action("safe1","Front door")..action("safe2","In the Severn"))
            elseif step==2 then
                options=options..head("Collect from your front door.")
            elseif d.shRating then
                options=options..(d.shRating==1 and "Darren disputes your review. You are now in arbitration with a bicycle." or
                    "Thanks. The driver has rated you considerably lower.")
            else
                options=options..hint("RATE YOUR DELIVERY")..buttons(action("rate1","1 star")..action("rate5","5 stars"))
            end
            if step>1 then options=options..action("proof","Save proof of delivery") end
        end
        return card(hint((step>0 and "YOUR SHIPMENT   /   " or "SAMPLE ROUTE   /   ")..reference)..head(status)..options)
    end
    local function hero()
        local field=hit(c,"go:parcel/track","pxSearch",box("pxCode",reference)..box("pxLocate","Track   ›"))
        local form=box("pxForm",box("pxKicker","TRACK &amp; TRACE   /   WORCESTER")..
            box("pxTitle","Where the hell is it?")..field..
            box("pxSub",step==0 and "No active parcels. Try our sample route." or "Latest delivery   •   "..c.esc(d.shopItem or "Order")))
        local van='<img class="pxVan" src="'..c.img("pf-van"):gsub("%.png$", ".jpg")..'"/>'
        return box("pxHero",form..van)
    end
    local body
    if p=="driver" then body=columns(driver(),track()..card(map()))
    elseif p=="help" then
        body=columns(help()..driver(),card(head("Beware of fake fees")..
            "We never request money by message. Look for numbers pretending to be letters."..
            action("go:bank/help","Help from my bank"))..scam())
    elseif p=="track" then body=columns(track()..card(map()),driver()..scam())
    else
        body=hero()..columns(track()..scam(),driver()..card(head("Something fishy?")..
            "We don’t charge redelivery fees. We just don’t redeliver."..action("go:parcel/help","Fraud and FAQs")))
    end
    return box("pxSite",brand()..Print.alert(c)..body..box("pxEnd","ParcelForceful   /   We left it somewhere."))
end
local function parcelAct(c,a)
    local d=c.data
    local q=tonumber(a:match("^faq([1-4])$"))
    local msg=tonumber(a:match("^chat([1-3])$"))
    if q then
        if c.temp.pxFAQ==q then c.temp.pxFAQ=nil else c.temp.pxFAQ=q end
    elseif msg then
        c.temp.pxReply=({"Darren   /   Two minutes mate. Just got to do Droitwich, Birmingham and the other half of Wales.",
            "Darren   /   Yeah. Blue door, little brass lion, dog in the window. Is yours not a garden centre?",
            "Darren   /   My trousers are dry, so if anything the parcel has done its job."})[msg]
        c.reveal("pxReply")
    elseif a=="proof" and (d.delivery=="arrived" or d.delivery=="collected") then
        c.download("delivery.txt","PARCELFORCEFUL   /   WR1-000"..(d.shOrder or 1).."\n"..(d.shopItem or "Order")..
            "\nDelivered to front door.\nSigned for by FRONT DOOR.\nDriver   /   Darren")
        Ledger.note(c,"Delivery proof saved to Files.")
    elseif a=="scam" and not d.shScam and not d.pfReported and Ledger.post(c,-149,"PARCE1FORCEFUL") then d.shScam=true
    elseif a=="report" then d.pfReported=true
    elseif a=="safe1" then Ledger.note(c,"Front door confirmed.")
    elseif a=="safe2" then Ledger.note(c,"River unavailable. Defaulting to front door.")
    elseif (a=="rate1" or a=="rate5") and d.delivery=="collected" and not d.shRating then
        d.shRating=a=="rate1" and 1 or 5
    end
end

function Accounts.draw(c) return c.site=="bank" and bank(c) or parcel(c) end
function Accounts.act(c,a)
    c.temp.shopNote=nil
    if c.site=="bank" then bankAct(c,a) else parcelAct(c,a) end
end
return Accounts
