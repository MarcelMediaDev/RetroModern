-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/WireLocal.lua
--  Description: The Wire's small ads, neighbourhood forecasts and readers' letters. Replies arrive in Gander Post.
-- =====================================================================================================================

local Local = {}

local function box(style, contents)
    return '<div class="wwlocal'..style..'">'..contents..'</div>'
end

local function response(id, contents)
    return '<div class="wwlocalQuote" id="wwlocal'..id..'">'..contents..'</div>'
end

local function photo(c, key, width)
    return '<img src="'..c.photo(key)..'" width="'..width..'" height="'..math.floor(width*9/16)..'"/>'
end

local function link(c, url, label)
    return c.link("go:"..url, label, "wwlocalLink")
end

local function tab(c, action, label, active)
    return c.link("local_"..action, label, active and "wwlocalSelected" or "wwlocalTab")
end

local function columns(c, main, side)
    if c.mobile then return main..side end
    return box("Columns", box("Main", main)..box("Side", side))
end

-- The numbers on the adverts are also their permanent addresses and save keys.
local ads = {
    {title="Pressure washer. Van included.", area="Warndon", name="Barry, 63", price="£40", image="van",
     copy="Will split if you can get the hose out. Shut it in the side door in 2017. Van's done 86,000 miles. Hose has done roughly the same.",
     extra="Relisted today at my wife's insistence. Any more offers of livestock and I will get the police involved again.",
     ask="Will you take £30?", reply="For thirty quid I'll point the hose at you and my wife will push the van.",
     other="Could I see it running?", answer="You can see a video of it running. Mum's in the background. Lovely to hear her voice.",
     site="onlyvans/3", label="Check the original OnlyVans listing"},
    {title="Witness to an incident with a chip", area="Diglis", name="P. Dobson", price="Reward", image="gull", wanted=true,
     copy="White male, possibly grey on top, stole my dinner and shat down my shirt. Police have been very good since we sorted out the description.",
     extra="I'd settle for the CCTV. My daughter says it's going round her sixth form with the music from Jaws.",
     ask="Was it a gull?", reply="Fucking hell. Are you the bloke they sent round on Tuesday?",
     other="Was it just one chip?", answer="Yes. Look at the size of the bastard on the menu.",
     site="mealdealers", label="See the chip at Cluck Off"},
    {title="Half a beer garden", area="Diglis", name="The Rusty Barge", price="£80", image="flood",
     copy="Four picnic benches, two heaters and an A-board. Last seen heading towards Upton. Buyer collects.",
     extra="A family from Powick will finish their Sunday lunch on it at about two. They know what's happening.",
     ask="Can you deliver?", reply="Depends where you live. Go and stand on the bridge and wave.",
     other="Does it get much sun?", answer="It's south facing about once every forty seconds.",
     site="wire/4", label="Read our property coverage"},
    {title="Man to come round and say no", area="St John's", name="Janet", price="£15/hr", image="flats", wanted=true,
     copy="Got a bloke coming round to quote for a conservatory and I'm terrible at saying no. Last time I ended up with a conservatory.",
     extra="I'm on the third floor. It hangs over the car park. They've had to paint a big yellow box under it.",
     ask="No.", reply="Perfect. Half past three. Bring a chair, love.",
     other="Is his name Lee?", answer="Yes. His dating profile says he wants to settle down. That was the first quote.",
     site="plenty/p3", label="Meet HotSingleGlaze"},
    {title="Window seat, bills included", area="Foregate Street", name="Ian Lettings", price="£625 pcm", image="station",
     copy="Enjoy the buzz of city living in this recently vacated one-bed. I've personally just told the bloke to get up.",
     extra="Communal loos. Lovely high ceilings over most of it. References essential. Platform alterations may apply.",
     ask="Can I keep a dog?", reply="No trouble at all as long as he's behind the yellow line.",
     other="Can you do a viewing?", answer="You've missed the 18.43. Next one's a bus.",
     site="rightmoan/4", label="Arrange a viewing on Rightmoan"},
    {title="Spare minute, any condition", area="College Green", name="KevWR1", price="Cash", image="cathedral", wanted=true,
     copy="Short on my timesheet after the clock went funny. Will accept six lots of ten seconds. No dealers.",
     extra="Please stop messaging to tell me I've spent longer than that writing this. I'm on the fucking clock.",
     ask="I've got a second.", reply="Cheers. Can you hang on till I get a jar?",
     other="Can you claim it back?", answer="They've asked for the exact time it went missing. Clever bastards.",
     site="wire/3", label="Follow the missing minute"},
    {title="Half a dog, alternate weekends", area="Blackpole", name="BingoDave", price="Swap", image="pitch",
     copy="Need someone to swap this Saturday for the following one. Taking a woman to the cinema. Dog knows her husband.",
     extra="Photo shows where he was standing when I went to get my phone. Comes with a lead and the other half of the dog.",
     ask="What's his name?", reply="Dave. Bit of a hiccup there. We both came into the marriage with the name.",
     other="How did you meet her?", answer="My profile said I had a big following. She thought I meant online.",
     site="plenty/p4", label="Look up Dave's personal ad"},
    {title="Six landing lights", area="Riverside", name="Night porter", price="Found", image="clouds", wanted=true,
     copy="Six small blue and pink lights found hovering outside reception just before midnight. One had a tiny satchel.",
     extra="They're off again now but one left a form. Please describe your form. Everyone's saying it's theirs.",
     ask="Was there a seal?", reply="Gold. Still warm. Someone's crossed out 'winner' and put 'subject'.",
     other="Did they sign in?", answer="Just the one. Name of Gabriel. Under purpose of visit he's put 'alleged'.",
     site="wire/1", label="See the latest sightings"}
}

local function save(c, i)
    return c.link("local_save"..i, c.data["wwSave"..i] and "Unsave" or "Save", "wwlocalSave")
end

local function advert(c, i)
    local a = ads[i]
    local title = box("Lead", box("Price", a.price)..box("Heading", c.esc(a.title)))
    local ref = box("Meta", a.area.."   /   Ref. 47"..i.."   /   "..a.name)
    local left = title..ref..photo(c, a.image, c.mobile and 346 or 730)..
        box("Copy", c.esc(a.copy))..box("Copy", c.esc(a.extra))..link(c, a.site, a.label)
    local right = box("Bar", "Contact "..a.name)
    if i==1 and c.data.shWatch3 then
        right = right..box("Quote","Barry recognises you from OnlyVans. He's put the kettle on.")
    end
    local choice = c.data["wwAsk"..i]
    if choice then
        right = right..box("By", "YOU ASKED")..box("Copy", choice==1 and a.ask or a.other)..
            box("By", "REPLY   /   "..a.name)..response("Reply", choice==1 and a.reply or a.answer)..
            link(c,"gander/mail","Open Gander Post")
    else
        right = right..box("Copy", "Send an enquiry as Marcel")..
            c.link("local_ask1", a.ask, "wwlocalAction")..c.link("local_ask2", a.other, "wwlocalAction")
    end
    right = right..box("Nav", save(c, i)..link(c, "wire/classifieds", "All small ads"))..
        box("Bar", "Next advert")..link(c, "wire/classifieds/"..(i%#ads+1), ads[i%#ads+1].title)
    return columns(c, left, right)
end

local function classifieds(c)
    local i = tonumber(c.page:match("^classifieds/(%d)$"))
    if i and ads[i] then return advert(c, i) end
    local mode = c.temp.wwFilter or 1
    local tabs = {}
    for n,label in ipairs({"All ads","For sale","Wanted","Saved"}) do
        tabs[n] = tab(c, "filter"..n, label, mode==n)
    end
    local list = {}
    for n,a in ipairs(ads) do
        if mode==1 or (mode==2 and not a.wanted) or (mode==3 and a.wanted) or (mode==4 and c.data["wwSave"..n]) then
            local url = "wire/classifieds/"..n
            local attr = c.attr("go:"..url)
            local heading = box("By", a.area.."   /   "..(a.wanted and "WANTED" or "FOR SALE"))..
                box("Title", c.esc(a.title))..box("Price", a.price)
            local preview = '<div class="wwlocalPreview" '..attr..'>'..photo(c, a.image, c.mobile and 126 or 208)..
                box("Brief", heading)..'</div>'
            list[#list+1] = box("Listing", preview..box("Copy", c.esc(a.copy))..
                box("Nav", link(c, url, "Read advert")..save(c, n)))
        end
    end
    if #list==0 then list[1] = box("Copy","No saved ads. Press Save on an advert to keep it here on both devices.") end
    local lead = box("Yellow", box("Heading","Small ads")..box("Sub","Buy, sell and fall out with your neighbours since 1896"))
    return lead..box("Tabs",table.concat(tabs))..box("Classified",table.concat(list))..
        box("Legal","Advertisements are accepted in good faith. That is the full extent of our checks.")
end

local stations = {
    {"Worcester","bridge","Light rain",8, 5, "SW 12 mph", {82,78,62,45,52,31},
     "Gaps in the cloud from two. If you see bins floating past, let us know which colour. We're still on last week's rota."},
    {"St John's","street","Mostly dry",7, 6, "W 6 mph", {12,18,22,37,46,62},
     "We've moved the gauge out from under the pub awning. Figures for the last eleven years are under review."},
    {"Diglis","river","Heavy rain",9, 4, "S 19 mph", {99,96,91,90,96,100},
     "Our weather camera has a lovely view of a trout. A second camera is on order."}
}

local reports = {
    {"Raining", "We can hear it on the roof. Lovely to get a second source.", "wire/weather"},
    {"Dry", "Thanks. Would you mind stepping outside and doing that again?", "wire/weather"},
    {"Flying lights", "Our weather man says those are stars. Our news desk says he'll be getting his P45.", "wire/1"}
}

local function weather(c)
    local area = c.temp.wwArea or 1
    local s = stations[area]
    local tabs, bars = {}, {}
    for i,station in ipairs(stations) do tabs[i] = tab(c,"area"..i,station[1],area==i) end
    for i,rain in ipairs(s[7]) do
        local bar = '<div class="wwlocalRain" style="height:'..rain..'px;"></div>'
        local hour = i==1 and "Now" or "0"..(i-2)..".00"
        bars[i] = box("Hour", box("Percent",rain.."%")..box("Track",bar)..box("HourText",hour))
    end
    local now = box("Conditions",box("Cloud",photo(c,s[2],c.mobile and 154 or 355))..
        box("Reading",box("Degrees",s[4].."°C")..box("Condition",s[3])..box("Feels","Feels like "..s[5].."°C")..
        box("Feels",s[6])))
    local left = now..box("Forecast",s[8])..box("By","CHANCE OF RAIN")..box("Chart",table.concat(bars))
    local report = c.data["wwReport"..area]
    local counts = {87,4,5}
    local right = box("Bar","Weather watch")..box("Copy","What can you see in "..s[1].."?")
    for n,item in ipairs(reports) do
        right = right..c.link("local_report"..n, item[1].."   /   "..(counts[n]+(report==n and 1 or 0)),
            report==n and "wwlocalVoted" or "wwlocalAction")
    end
    if reports[report] then
        right = right..response("Weather", reports[report][2])
        if report==3 then right = right..link(c, "wire/1", "See what flew over the Severn") end
    end
    right = right..box("Bar","Travel desk")..link(c,"wire/2","Bus services tonight")..
        link(c,"wire/classifieds/3","River conditions at the pub")
    return box("Heading","Local forecast")..box("Tabs",table.concat(tabs))..columns(c,left,right)
end

local letters = {
    {"I was the other bollard","Name withheld, Foregate Street","street",
     "Sir, I'm the man in the hi-vis standing next to the cone on page three. I'd like a bloody apology. My wife cut that picture out and framed it for the hall.",
     "We apologise to Mr Tubb. His request for anonymity arrived just as we went to press.", "wire/5","Read the original report"},
    {"To the lady who held my place","Sheila, WR1","bus",
     "I forgot my purse and had to nip home. When I got back the lady had saved my seat, nipped home herself, had twins and sent one of them back to wait for me. He's a lovely lad.",
     "We'd love to hear from the other twin. There's a seat free.", "wire/2","Our search for the last bus"},
    {"One owner from new","Debbie H, Warndon","van",
     "My husband Barry has spent £32.50 on polish to sell a van for £40. We have now had a phone call from a man who'd like the hose. Barry drove round to show him. £11 diesel.",
     "Barry says diesel comes out of a different envelope.", "mumsthreat/2","Join Debbie's discussion"},
    {"Let the bloody woman finish","Pat, Diglis","river",
     "I was the woman on the bridge. It was my first fag in nine years. If the Almighty saw fit to wait until I'd finished, perhaps your photographer could have done the same.",
     "Pat's husband reads the sports pages only. We have taken this into account.", "wire/1","Read the eyewitness account"},
    {"A correction to your correction","Viv, Worcester","cathedral",
     "In last week's corrections you stated that I'd taped over my wedding with a programme about divorce. It was about infidelity. I taped over the divorce with the snooker.",
     "We are happy to put the record straight. Viv has asked us to leave the tab on.", "plenty/p1","Meet Viv"}
}

local events = {
    {"THU   /   19.30","Quiz at the Barge","Teams of six. If you know the name of the dog, don't shout it out again, Dave.",
     "You're on table four. The answer to the tie-breaker is 1976. Please ignore this if you're playing."},
    {"FRI   /   18.00","Lost property evening","A chance to see what was in the bag you lost on the bus, now beautifully arranged on a tombola.",
     "Bring a pound and a photo of the item. You get three goes if it's a wedding ring."},
    {"SUN   /   10.00","Sponsored silence","The city's loudest men will attempt a sponsored silence in aid of a quieter city. Come early.",
     "Event cancelled. Someone mentioned parking."}
}

local function community(c)
    local left = box("Heading","Letters to the editor")..box("Sub","The views below are the readers' own. We checked twice.")
    local counts = {63,152,406,9,147}
    for i,v in ipairs(letters) do
        local count = counts[i]
        local vote = c.data["wwAgree"..i]
        local title = box("TitleLine",photo(c,v[3],c.mobile and 90 or 135)..box("Brief",box("Title",v[1])..box("By",v[2])))
        left = left..box("Letter",title..box("Copy",v[4])..box("Quote","Ed.   "..v[5])..
            c.link("local_agree"..i,(vote and "Agreed" or "Agree").."   /   "..(vote and count+1 or count),
                vote and "wwlocalVoted" or "wwlocalSave")..link(c,v[6],v[7]))
    end
    local side = box("Bar","What's on this week")..photo(c,"pub",346)
    for i,v in ipairs(events) do
        local booked = c.data["wwEvent"..i]
        side = side..box("Letter",box("By",v[1])..box("Title",v[2])..box("Copy",v[3])..
            (booked and response("Event"..i,v[4]) or c.link("local_event"..i,"Send details to my inbox","wwlocalAction")))
    end
    return columns(c,left,side)
end

function Local.draw(c)
    local content
    if c.page=="weather" then content=weather(c)
    elseif c.page=="community" then content=community(c)
    else content=classifieds(c) end
    return box("Page",content)
end

function Local.act(c, action)
    local op, digit = action:match("^local_([a-z]+)([1-9])$")
    if not op then return end
    local n = tonumber(digit)
    local data = c.data
    if op=="save" and ads[n] then
        data["wwSave"..n] = not data["wwSave"..n]
    elseif op=="filter" and n<=4 then
        c.temp.wwFilter=n
    elseif op=="area" and stations[n] then
        c.temp.wwArea=n
    elseif op=="ask" and n<=2 then
        local id = c.page:match("^classifieds/(%d)$")
        local a = id and ads[tonumber(id)]
        if a and not data["wwAsk"..id] then
            data["wwAsk"..id]=n
            c.notice("Ref. 47"..id.."   /   "..a.name, n==1 and a.reply or a.answer, "wire/"..c.page)
            c.reveal("wwlocalReply")
        end
    elseif op=="report" and reports[n] then
        local key = "wwReport"..(c.temp.wwArea or 1)
        if not data[key] then c.notice("Wire Weather",reports[n][2],reports[n][3]) end
        data[key]=n
        c.reveal("wwlocalWeather")
    elseif op=="agree" and letters[n] then
        data["wwAgree"..n] = not data["wwAgree"..n]
    elseif op=="event" and events[n] and not data["wwEvent"..n] then
        data["wwEvent"..n] = true
        c.notice(events[n][2],events[n][1].."   /   "..events[n][4],"wire/community")
        c.reveal("wwlocalEvent"..n)
    end
end
return Local
