-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/ShopBakery.lua
--  Description: Crumbs Club biscuit counter, rewards, tea break challenge, quiz and membership on both devices.
-- =====================================================================================================================

local P=require("ShopPrint")
local box,hit=P.box,P.hit
local Bakery={}
local rewards={
    "Lick the window to begin.","A promising start.","The baker can see you.","He's on the phone.",
    "He's pointing at the screen.","A regional manager has arrived.","She's brought a solicitor.",
    "There is a meeting about you.","The bakery has stopped production.","All the staff are watching.","You've fucking bankrupted us."
}
local questions={
    {"Your tea's gone cold. What now?",{"Microwave the mug","Drink it anyway","Take it to HR"}},
    {"A stranger asks you to watch their bag.",{"Learn its routine","Give it a little wave","Ask if it's single"}},
    {"You open a tin of biscuits. Inside...",{"A smaller tin","A sewing kit","Dad's ashes"}}
}
local results={
    {"The Custody Cream","You get the children alternate weekends and the rich tea every Wednesday. The dog has chosen to stay with the solicitor."},
    {"The Hobknob","Everybody's pleased to see you until you start explaining what hops go into your homebrew. There are four of you in the cupboard, all called Simon."},
    {"The Digestive","You cannot stand mess, noise or people. Your ideal evening involves one of the above from a safe distance with the curtains open."},
    {"The Jammy Bastard","The teabag splits and somehow the council sends you six hundred quid. Don't do the lottery again. You've done enough."}
}
local editions={
    {"The Earl of Shortbread","biscuit","Three generations. One tray.",
     "Our founder put the first batch in the oven in 1893. His grandson finally worked out which switch was the fan last summer. The family are delighted with the colour.",
     "Estate of the Earl   /   Contains traces of estate."},
    {"The Chocolate Chip","cookies","Single origin. Single chip.",
     "A pack of six and one chocolate chip. Where is it? In many ways that's the whole point of a family. In some ways it's why mine don't speak.",
     "A costly mistake on line four. Now a tradition."},
    {"The Worcester Dunk","biscuit","By appointment to one household.",
     "The first biscuit with a designated lifeguard. Keith was very good at the interview. We now understand his Bronze Medallion was a chocolate coin.",
     "Maximum immersion time depends on Keith."}
}
editions[4]={"The Custody Cream","custard","Two halves. One bitter dispute.",
    "We tried to separate the biscuit amicably. Then somebody brought a knife to mediation. The cream now lives with its nan in Droitwich.",
    "Alternate weekends. Best kept apart."}
editions[5]={"The Hobknob","oat","Small batch. Big opinions.",
    "Hand-rolled oats, Belgian chocolate and an unsolicited explanation of why your boiler is making that noise. If left in the tin too long it starts a podcast.",
    "Pairs well with the sound of its own voice."}
editions[6]={"The Jammy Bastard","jam","Real fruit. Allegedly.",
    "A heart of raspberry jam between two very expensive biscuits. We’ve been trying to discontinue it for eleven years. It’s on the board now.",
    "Winner of its own employee raffle."}
local facts={
    {"Butter, sugar, a stiff upper lip","English breakfast","2.4 seconds"},
    {"Brown sugar, a rumour of cocoa","Builder’s tea","1.7 seconds"},
    {"Malted wheat, Worcester rain","Two sugars","Ask Keith"},
    {"Vanilla, legal fees","Two separate cups","Every other Sunday"},
    {"Oats, milk chocolate, hot air","Black coffee","Until interrupted"},
    {"Raspberry, generational wealth","Champagne","Never worked a day"}
}
local frames={hero="2 1 1532 507",mobile="566 4 968 503",logo="1 588 381 381",
    mug="388 516 376 504",keith="772 516 376 504",plus="1156 516 376 504"}
local function art(c,k,style)
    local rect=frames[k]
    if not rect then
        local n=k-1
        rect=string.format("%d %d 502 330",n%3*512+5,n//3*341+5)
    end
    local src=c.img(frames[k] and "cc-club" or "cc-range"):gsub("%.png$", ".jpg")
    return '<img class="'..style..'" src="'..src..'" rect="'..rect..'"/>'
end
local function title(s) return box("ccTitle",s) end
local function label(s) return box("ccLabel",s) end
local function body(s) return box("ccCopy",s) end
local function line(s) return box("ccLine",s) end
local function note(s) return box("ccNote",s) end
local function button(c,a,s) return c.link(a,s,"ccBtn") end
local function go(c,path,s,style) return c.link("go:crumbs/"..path,s,style or "ccLink") end
local function split(a,b)
    return box("ccSplit",box("ccPlate",a)..box("ccInfo",b))
end
local function feature(c,path,key,heading,copy)
    return hit(c,"go:crumbs/"..path,"ccFeature",art(c,key,"ccWide")..
        box("ccPromo",box("ccName",heading.."  ›")..note(copy)))
end
local function nav(c)
    local mark=hit(c,"go:crumbs","ccLogo",art(c,"logo","ccBrand"))
    local routes=go(c,"range","Biscuits")..
        (c.mobile and go(c,"menu","Menu") or go(c,"dunk","Dunk Test")..go(c,"quiz","Biscuit Quiz")..
        go(c,"story","Our Story")..go(c,"ask","Ask Keith")..go(c,"plus","Crumbs Plus"))
    return box("ccHead",mark..routes..go(c,"card",(c.mobile and "Card   " or "My stamp card   ")..
        (c.data.shPoints or 0).."/10","ccBalance"))..P.alert(c)
end
local function menu(c)
    local links={}
    for i,v in ipairs({{"home","Clubhouse"},{"card","My stamp card"},{"range","The biscuit tin"},{"dunk","The Dunk Test"},
        {"quiz","Which biscuit are you?"},{"plus","Crumbs Plus"},{"ask","Ask Keith"},{"story","Our story"}}) do
        links[i]=go(c,v[1],v[2].."    ›","ccChoice")
    end
    return table.concat(links)..c.link("go:parcel","Track your delivery  ›","ccChoice")
end
local function home(c)
    local n=c.data.shPoints or 0
    local poster=art(c,c.mobile and "mobile" or "hero","ccBackdrop")
    local headline=box("ccHeadline","Ten stamps.<br/>One crumb.")
    local call=n==0 and button(c,"startcard","Get my first stamp  ›") or
        go(c,"card",n==10 and "Claim your crumb" or "Open my card  ›","ccBtn")
    local hero=box("ccHero",poster..box("ccIntro",headline..
        body("Collect ten stamps. We’ll post you one loose crumb.")..call))
    local banner=box("ccRibbon",c.mobile and "WORCESTER    •    EST. 1893    •    BATCH 047" or
        "BAKED IN WORCESTER      •      EST. 1893      •      HAND PICKED BY KEITH      •      FREE POSTAGE ON EVERY CRUMB")
    local offers=box("ccGrid",feature(c,"dunk",3,"The Dunk Test","One mug. One chance to get it out.")..
        feature(c,"range",6,"Inside the tin","Meet the six biscuits we can still legally name.")..
        feature(c,"quiz",2,"Which biscuit are you?","Three questions. A diagnosis for life."))
    local extra=box("ccHalf",hit(c,"go:crumbs/plus","ccAd",art(c,"plus","ccStub")..
        box("ccAdBody",label("MEMBERS ONLY")..box("ccName","Double the stamps.")..body("Same amount of crumb.")..box("ccAction","Explore Plus   ›")))..
        hit(c,"go:crumbs/ask","ccAd ccBlue",art(c,"keith","ccStub")..
        box("ccAdBody",label("CUSTOMER CARE")..box("ccName","Ask Keith.")..body("His shift ends in eight minutes.")..box("ccAction","Send an enquiry   ›"))))
    return hero..banner..box("ccWrap",offers..extra)
end
local function tin(c)
    local tiles={}
    for i,v in ipairs(editions) do
        tiles[i]=feature(c,"biscuit"..i,i,v[1],(c.data["ccLove"..i] and "In your favourites   /   " or "")..v[3])
    end
    return label("WORCESTER   /   THE COLLECTION")..title("Inside the tin.")..
        box("ccGrid",table.concat(tiles))
end
local function biscuit(c,i)
    local v,f=editions[i],facts[i]
    local photo=hit(c,"go:crumbs/biscuit"..(i%#editions+1),"ccPhoto",art(c,i,"ccWide"))
    local back=line(go(c,"range","‹   All biscuits")..go(c,"biscuit"..(i%#editions+1),"Next biscuit   ›"))
    local info=label("BATCH 0"..i.."    •    "..v[3])..title(v[1])..body(v[4])..
        box("ccFacts",note("Tasting notes   /   "..f[1])..note("Pair with   /   "..f[2])..note("Dunk time   /   "..f[3]))..
        line(button(c,"recipe","Download notes")..c.link("fave",c.data["ccLove"..i] and "Unsave" or "+ Save","ccLink"))
    return back..split(photo..note(v[5]),info)..go(c,"dunk","Put it to the test   ›")
end
local function card(c)
    local d=c.data
    local n=d.shPoints or 0
    local dots={}
    for i=1,10 do
        dots[i]=box(i<=n and "ccDisc ccInk" or "ccDisc",i<=n and "C." or i)
    end
    local ticket=box("ccTicket",label("MEMBER 000006    /    "..(d.shPlus and "PLUS" or "ORIGINAL"))..
        box("ccName",rewards[n+1])..box("ccStamps",table.concat(dots))..
        line(button(c,"stamp",n==10 and "Send my crumb" or d.shPlus and "Stamp twice" or "Add stamp")..
            box("ccName",n.." / 10"))..note(n==10 and "One crumb. Free delivery." or "One stamp per click. IT are on lunch."))
    local side=art(c,9,"ccWide")..label("THE REWARD    /    SHOWN LARGER THAN LIFE")
    local history=box("ccHistory",label("YOUR ACCOUNT")..body("Crumbs dispatched   /   "..(d.shCrumbs or 0))..
        c.link("go:parcel","Track a crumb  ›","ccLink")..go(c,"plus",d.shPlus and "Manage Plus" or "Get double stamps")..
        go(c,"dunk","Play for a bonus stamp"))
    return box("ccPass",box("ccCardSide",ticket)..box("ccPrize",side))..history
end
local function plus(c)
    local member=c.data.shPlus
    local request=c.temp.ccConfirm
    local actions
    if member then actions=button(c,"join","End membership")
    elseif request then actions=button(c,"join","Pay £4.99")..c.link("dismiss","Cancel","ccLink")
    else actions=button(c,"offer","Join for £4.99") end
    return split(art(c,"plus","ccPoster"),label("THE INNER TIN")..title(member and "You’re on the list." or "Double stamps. Same crumb.")..
        body("Get two stamps per click, a personal email from a man who has met a baker, and the warm glow of being in a database.")..
        box("ccFacts",note("£4.99 once per sign-up. No automatic renewal.")..
        note(member and "Ending membership gives up double stamps. No refund." or "Available balance   /   "..c.money(c.data.balance)))..
        line(actions..c.link("go:bank","Manage card","ccLink"))..go(c,"card","Open stamp card   ›"))
end
local function quiz(c)
    local d,t=c.data,c.temp
    local result=results[d.ccResult]
    local content,key
    if result then
        key=({4,5,3,6})[d.ccResult]
        content=label("YOUR RESULT")..title(result[1])..body(result[2])..
            line(button(c,"retake","Try again")..go(c,"biscuit"..key,"See your biscuit"))
    else
        key="mug"
        local stage=t.ccStage or 1
        local q=questions[stage]
        local actions={}
        for j,v in ipairs(q[2]) do actions[j]=c.link("choice"..j,v,"ccChoice") end
        content=label("QUESTION "..stage.." OF 3")..title("Which biscuit are you?")..body(q[1])..table.concat(actions)
    end
    return split(art(c,key,result and "ccWide" or "ccPoster"),content)
end
local letters={
    {"My sandwich was made of loyalty cards.","Brian, you were right. We weighed one of the sandwiches and it came to £18 off your next shop.",
        "We’ve moved the printer away from the bread slicer. Do keep the receipt. That bit’s ham.","wire/6","Read the investigation"},
    {"My crumb hasn’t arrived.","I’ve spoken to Darren. He says he put it through the letterbox sideways and heard it land.",
        "Have you hoovered? Right. I’ll put you through to Returns.","parcel","Track your parcel"},
    {"I found a whole biscuit.","Please step away from the packet. Is there anyone with you who can confirm what you’ve seen?",
        "My manager says that’s two crumbs stuck together and she’d like the other one back.","crumbs/card","Check your entitlement"},
    {"Is the factory hiring?","We need somebody to take the raisins out of the chocolate chip cookies. It’s a night job. You’ll need your own torch.",
        "The last bloke ate one to check. We’ve made him head of research.","linkedout/jobs","Look at vacancies"}
}
local function ask(c)
    local t=c.temp
    local list={}
    for i,v in ipairs(letters) do
        list[i]=c.link("ask"..i,v[1],i==t.ccAsk and "ccChoice ccChosen" or "ccChoice")
    end
    local letter=letters[t.ccAsk]
    local reply=""
    if letter then
        local response=t.ccMore and body(letter[3])..c.link("go:"..letter[4],letter[5].."   ›","ccLink") or
            c.link("followup","And what do I do now?   ›","ccLink")
        reply=P.badge("ccMessage","ccMail",label("KEITH   /   CUSTOMER CARE")..body(letter[2])..response)
    end
    return split(art(c,"keith","ccPoster"),label("WORCESTER   /   HEAD OFFICE")..title("Ask Keith.")..table.concat(list)..reply)
end
local function story(c)
    local timeline={
        {"1893","The first batch.","Florence opens a little shop in Worcester. Her husband says it’ll never take off. This is the last recorded occasion on which anyone asks him."},
        {"1976","The great melt.","The chocolate comes off 30,000 digestives in the heat. By lunchtime we’re the county’s biggest supplier of plain biscuits."},
        {"Today","We used to make a whole biscuit.","I started as a Saturday boy. They gave me a dustpan, pointed at the floor and said that’s your department."..
            " Twenty years later I get an email from London. ‘Keith, you’ve been sweeping up our fastest growing product. How quickly can you get the hoover bag back?’ Tuesday. I knew the bloke who did our bins."}
    }
    local n=c.temp.ccYear or 1
    local entry=timeline[n]
    local tabs={}
    for i,v in ipairs(timeline) do tabs[i]=c.link("year"..i,v[1],n==i and "ccBtn" or "ccLink") end
    return split(art(c,({8,5,"keith"})[n],n==3 and "ccPoster" or "ccWide"),
        label("OUR STORY   /   SINCE 1893")..line(table.concat(tabs))..title(entry[2])..body(entry[3])..
        go(c,"ask","Ask Keith about the sandwiches   ›"))
end

-- Time is tab-local. The one-time reward is checked against the shared book on release.
local function game(c)
    local t=c.temp
    local elapsed=t.ccElapsed or 0
    local phase=t.ccPhase
    local caption=({running="Lift in the green!",early="Still dry.",late="Gone to the bottom.",win="Perfect dunk!"})[phase] or "The Dunk Test."
    local message=({early="Keith says you’ve just shown a biscuit a cup of tea.",late="Keith’s got the spoon. Give him a minute.",
        win=t.ccWon and "You earned a bonus stamp. Keith’s asked for a video review." or "Textbook. Keith refuses to pay out twice."})[phase]
    local text=message or "Start the dunk. Lift the biscuit when the marker reaches the green strip."
    local progress=math.floor(97*math.min(elapsed/3,1))
    local meter=box("ccMeter",box("ccGreen","")..'<div class="ccNeedle" style="left:'..progress..'%;"></div>')
    if phase=="win" and not t.ccWon and not c.data.ccBonus then
        text="Full card! Claim your crumb before playing for the bonus."
    end
    local play=c.link("dunk",phase=="running" and "Lift it!" or phase and "Try again" or "Start dunk","ccBtn ccPlay")
    return split(art(c,phase=="late" and 7 or 3,"ccWide"),label("TEA BREAK   /   WR1")..title(caption)..
        box("ccRules",text)..meter..line(play..go(c,"card","My stamps"))..
        note(c.data.ccBonus and "Bonus claimed. Play again for glory." or "Win a bonus stamp once per book."))
end
local function play(t,d)
    if t.ccPhase~="running" then
        t.ccElapsed,t.ccPhase,t.ccWon=0,"running",false
    elseif t.ccElapsed<1.8 then t.ccPhase="early"
    elseif t.ccElapsed>=2.4 then t.ccPhase="late"
    else
        t.ccPhase="win"
        if not d.ccBonus and (d.shPoints or 0)<10 then
            d.ccBonus,d.shPoints,t.ccWon=true,(d.shPoints or 0)+1,true
        end
    end
end
function Bakery.tick(c,dt)
    local t=c.temp
    if c.page~="dunk" or t.ccPhase~="running" then return false end
    local before=t.ccElapsed
    t.ccElapsed=math.min(3,before+dt)
    if t.ccElapsed==3 then t.ccPhase="late" return true end
    return math.floor(before*15)~=math.floor(t.ccElapsed*15)
end
local pages={menu=menu,card=card,range=tin,quiz=quiz,story=story,plus=plus,ask=ask,dunk=game}
function Bakery.draw(c)
    local i=tonumber(c.page:match("^biscuit([1-6])$"))
    local content
    -- Keep the same input target for starting and lifting with Enter or a pad.
    if c.page=="dunk" then content=game(c) end
    local head=nav(c)
    if i then
        content=biscuit(c,i)
    elseif not content then
        content=(pages[c.page] or home)(c)
    end
    if pages[c.page] or i then content=box("ccWrap",content) end
    local foot=box("ccFooter",go(c,"menu","Menu")..go(c,"card","My card")..go(c,"story","Our story")..go(c,"ask","Ask Keith"))
    return box("cc",head..content..foot)
end
function Bakery.act(c,a,shop)
    local d,t=c.data,c.temp
    local pick=tonumber(a:match("^choice([123])$"))
    local edition=tonumber(a:match("^edition([1-6])$"))
    local num=tonumber(c.page:match("^biscuit([1-6])$")) or 1
    if a=="startcard" then
        if not d.shPoints or d.shPoints==0 then d.shPoints=d.shPlus and 2 or 1 end
        c.go("crumbs/card")
    elseif a=="dunk" and c.page=="dunk" then play(t,d)
    elseif a=="offer" then t.ccConfirm=true
    elseif a=="dismiss" then t.ccConfirm=nil
    elseif a=="fave" then d["ccLove"..num]=not d["ccLove"..num]
    elseif a:match("^year[123]$") then t.ccYear=tonumber(a:sub(-1))
    elseif a:match("^ask[1234]$") then
        t.ccAsk,t.ccMore=tonumber(a:sub(-1)),false
        c.reveal("ccMessage")
    elseif a=="followup" then t.ccMore=true c.reveal("ccMessage")
    elseif a=="join" then
        t.ccConfirm=nil
        if d.shPlus then
            d.shPlus=false
            shop.note(c,"Membership ended. The baker will forget you shortly.")
        elseif shop.post(c,-499,"Crumbs Plus") then
            d.shPlus=true
            c.notice("Crumbs Plus","I met a baker in 2007. Neither of us has spoken about it until now.   - Keith","crumbs/story")
            shop.note(c,"Welcome to Plus. Don't tell the people in the other queue.")
        end
    elseif a=="stamp" then
        if d.shPoints==10 then
            if shop.pending(d) then shop.note(c,"Collect your other delivery first. The letterbox is full.") return end
            d.shCrumbs,d.shPoints=(d.shCrumbs or 0)+1,0
            shop.ship(c,"One loose crumb",0)
        else
            d.shPoints=math.min(10,(d.shPoints or 0)+(d.shPlus and 2 or 1))
        end
    elseif pick and not d.ccResult then
        local stage=t.ccStage or 1
        t.ccScore=(stage==1 and 0 or t.ccScore)+(pick-1)*stage
        if stage==3 then
            d.ccResult=1+t.ccScore%#results
            t.ccStage=nil
            c.notice("Keith, Crumbs Club","You are "..results[d.ccResult][1]..". Please list that on your CV.","crumbs/quiz")
        else t.ccStage=stage+1 end
    elseif a=="retake" then
        d.ccResult,t.ccStage=nil,nil
    elseif edition then c.go("crumbs/biscuit"..edition)
    elseif a=="recipe" then
        local e=editions[num]
        c.download("Crumbs-"..num..".txt",e[1].."\n"..e[3].."\n"..e[4].."\n"..e[5].."\nNose   "..facts[num][1].."\nTea   "..facts[num][2].."\nPalate   The roof of your mouth.\nFinish   Hasn't he already?")
        shop.note(c,"Keith's tasting notes are in Files on your PC.")
    end
end
return Bakery
