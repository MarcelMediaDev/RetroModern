-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/OddSingles.lua
--  Description: Fictional singles directory, compatibility quiz and in-game messages.
-- =====================================================================================================================

local Love={}
local members={
    {"VHS_Viv",47,"Violet",14,"St John's","I still tape the telly. Looking for someone to rewind with.",
        "What did you record last?", "Can I come round?",
        "A documentary on infidelity. Recorded over our wedding. There was room at the end for the weather.",
        "Bit forward. Try pressing pause. No, the other one.",
        "sloptube/loophole","Viv's home video","A night in with a tracking problem."},
    {"KevWR1",32,"Kev",4,"Diglis","Drone pilot. Own teeth. Looking for someone who won't say ‘have you tried turning it off’.",
        "Lost anything lately?", "Nice drone.",
        "Blue thing over the river? That's not mine. Just wanted the attention.",
        "Cheers. It's a photo of the box. The actual drone's in a tree.",
        "wire/25","My interview in the Wire","Couples' aerial photography. Must bring a ladder."},
    {"HotSingleGlaze",38,"Lee",2,"Warndon","Here to meet the right person and beat any genuine written quote on a conservatory.",
        "What do you do for fun?", "My window's just gone.",
        "Conservatories.", "Oh Christ, another one. Did it have wings?",
        "rightmoan","Browse potential clients","Wine, music, a no-obligation survey."},
    {"BingoDave",59,"Dave",7,"Barbourne","Divorced. Own a small video channel, a large saucepan and half a dog.",
        "Half a dog?", "Tell me about your videos.",
        "Alternate weekends. The dog got the house.",
        "Someone at work keeps marking stuff confidential. Saves me ages thinking up titles.",
        "sloptube/leak","See Dave's channel","Meat raffle, then yours if you've got a freezer."},
    {"MandyInMalvern",51,"Mandy",9,"Malvern","NO timewasters, NO couples, NO men holding fish. I'm an angler and I can tell it's the same fish.",
        "Nice catch.", "Coffee?",
        "It's a tench. His name's Colin. He's got more matches than me.",
        "Saturday. Bring a flask. Don't speak until you see the float go under.",
        "wire/8","Colin's cricket career","A quiet weekend by the canal. Only Colin may speak."},
    {"BapsOfSteel",36,"Sal",12,"The canal","Liveaboard baker. Lovely buns. Sorry to disappoint but I really do mean bread.",
        "Where shall we meet?", "Do you deliver?",
        "Outside the boat. Monday Worcester. Tuesday Gloucester. Wednesday depends entirely on the weir.",
        "Yes, if you live under a bridge.",
        "sloptube/quay","Come aboard","A picnic. I'll bring the office."},
    {"PointlessPete",42,"Peter",6,"Little London","Reached the final with my ex. We still share custody of the glass thing.",
        "What was the question?", "Tell me something obscure.",
        "Name a vegetable. She said courgette. I said I wanted a divorce.",
        "I sell the little plastic bits on the ends of shoelaces. Overheads are fucking tiny.",
        "wire/11","My quiz team","Pub quiz. I have a table booked for six unless the appeal is upheld."},
    {"SofaKingSad",28,"Lou",15,"City centre","Optimistic letting agent with a sunny disposition. Would suit professional couple.",
        "Free tonight?", "Any pets?",
        "£35 admin. £600 deposit. Two references. My mum will want to see a payslip.",
        "No, but a man put a hat on a spaniel at the viewing and introduced it as his daughter.",
        "sloptube/balcony","Take the tour","Dinner for two, bills excluded."},
    {"SpareKey",31,"Fran",10,"Blackpole","Nurse. Just done three nights. Anyone who says ‘nice little lie in’ is going in the clinical waste.",
        "How was work?", "Breakfast?",
        "Patient called me an angel. Management counted that as my pay rise.",
        "Yes please. If my eyes shut don't panic. Just keep cutting it into smaller bits.",
        "mealdealers","Send emergency chips","A quiet drive. Radio off. No talking. I'll do the snoring."},
    {"GoneHalfFive",44,"Terry",8,"Droitwich","Happily divorced. Picking up the rest of my stuff on Friday. Do you have a van?",
        "I've got two arms.", "I know a bloke.",
        "Nice. How are they on spiral staircases? Reckon we can get a hot tub down?",
        "If it's Barry tell him the piano was already like that.",
        "onlyvans","Help me move","A romantic trip to the tip. They know me by name."},
    {"ColdFeet",54,"Jan",16,"Powick","Paid for a wedding. Groom's done a runner. Choice of chicken or vegetarian. Need a name by six.",
        "Chicken.", "Vegetarian.",
        "Lovely. The vows start at one. Don't say anything about the marquee, Dad's still shaking.",
        "Brilliant. We've got forty kilos of risotto and nowhere to put it. Wear something loose.",
        "divine","Book a service","A little do. Just us and a hundred and forty witnesses."},
    {"RailReplacement",29,"Ali",3,"Shrub Hill","Reasonably punctual. Good connections. Frequently misunderstood by people with bikes.",
        "Meet at Foregate?", "Do you drive?",
        "Yes. Platform one. If I'm not there at seven can you please keep an eye on the board?",
        "I did. Then they put me in charge of announcements. I miss the steering wheel.",
        "sloptube/train","Dad's finest moment","A rail ale trail, subject to engineering works."}
}
local function box(style,body) return '<div class="'..style..'">'..body..'</div>' end
local function go(c,url,label,style) return c.link("go:plenty/"..url,label,style or "popLink") end
local function member(c,i)
    local m=members[i]
    local state=c.data["date"..i] and "REPLIED" or c.data["fav"..i] and "FAVOURITE" or "ONLINE"
    return '<div '..c.attr("go:plenty/p"..i)..' class="popCard">'..
        box("popPhoto",c.portrait(m[4],"popPic")..box("popState",state))..
        box("popUser",m[1])..box("popPlace",m[2].." • "..m[5])..'</div>'
end

local function profile(c,i)
    local m=members[i]
    local body=box("popH",m[1])..box("popPlace",m[2].." • "..m[5].." • Last seen just now")..
        box("popBio",m[6])..box("popStrong","My perfect date")..box("popBio",m[13])..
        c.link("fav"..i,c.data["fav"..i] and "Remove favourite" or "+ Favourite","popBtn")..
        go(c,"p"..(i%#members+1),"Next single >>","popBtn")
    local head=box("popDetail",c.portrait(m[4],"popFace")..box("popText",body))
    local a=c.data["date"..i]
    local mail=box("popBar","Private messages")
    if a==1 or a==2 then
        mail=mail..box("popMine","You   /   "..m[6+a])..box("popReply",m[3].."   /   "..m[8+a])..
            c.link("go:"..m[11],m[12],"popLink")
        if c.data["stood"..i] then
            mail=mail..box("popReply",m[3].."   /   Brilliant. You're the first one to ask. I'll just clear it with my other half.")
        else mail=mail..c.link("ask"..i,"Ask out","popBtn") end
    else
        mail=mail..box("popBio","One free icebreaker. All messages are read by our Linda.")..
            c.link("wink"..i.."1",m[7],"popChoice")..c.link("wink"..i.."2",m[8],"popChoice")
    end
    return box("popSpread",head..box("popMail",mail))
end

local questions={
    {"Your ideal first date?","Pub garden","Car park round the back"},
    {"Are you financially stable?","I've got points on my card","My card's frozen"},
    {"What do you bring to a relationship?","A sense of humour","My own extension lead"}
}
local function quiz(c)
    local q=c.temp.pop or ""
    if #q==3 then
        local i=tonumber(q,2)+1
        return box("popQuiz",box("popH","100% compatible!")..member(c,i)..
            box("popBio","We've matched you on postcode, stamina and tolerance for the smell of damp.")..
            c.link("retry","I want a second opinion","popBtn"))
    end
    local row=questions[#q+1]
    return box("popQuiz",box("popBar","Love Calculator   /   "..(#q+1).." of 3")..box("popH",row[1])..
        c.link("quiz0",row[2],"popChoice")..c.link("quiz1",row[3],"popChoice"))
end

function Love.draw(c)
    local i=tonumber(c.page:match("^p(%d+)$"))
    local inbox,faves=0,0
    for j=1,#members do
        if c.data["date"..j] then inbox=inbox+1 end
        if c.data["fav"..j] then faves=faves+1 end
    end
    local page=c.page
    local frame=box("popMast",box("popBrand","Plenty<span>of</span>Piss")..
        box("popSlogan","WHERE THE THIRSTY MEET")..
        (c.mobile and "" or box("popAdvert",c.ad("glazing","popBanner"))))..
        box("popNav",go(c,"home","Singles","popTab")..go(c,"inbox","Mail ("..inbox..")","popTab")..
        go(c,"favs","Faves ("..faves..")","popTab")..go(c,"quiz","Love test","popTab"))
    local body
    if members[i] then body=profile(c,i)
    elseif page=="quiz" then body=quiz(c)
    else
        local list={}
        for j,v in ipairs(members) do
            if (page=="inbox" and c.data["date"..j]) or (page=="favs" and c.data["fav"..j]) or
               (page=="younger" and v[2]<40) or (page=="older" and v[2]>=40) or
               (page~="inbox" and page~="favs" and page~="younger" and page~="older") then list[#list+1]=member(c,j) end
        end
        local links=go(c,"home","Everyone","popFilter")..go(c,"younger","Under 40","popFilter")..
            go(c,"older","40+","popFilter")
        if #list==0 then list[1]=box("popBio","It's quiet in here. Pick a profile, send a message or add a favourite.") end
        local grid=box("popDeck",box("popBar",page=="favs" and "My favourites" or page=="inbox" and "My messages" or "Hot singles in Worcestershire")..
            box("popFilters",links)..box("popGrid",table.concat(list)))
        local side=box("popNote",box("popBar","Member of the week")..c.portrait(7,"popDave")..
            go(c,"p4","BingoDave, 59")..box("popBio","‘Divorced. Small video channel. Large saucepan. Half a dog.’"))..
            box("popNote",box("popBar","Linda's dating tips")..box("popBio","Always meet in public. If he brings an EPC certificate, he's showing you a flat.")..
            go(c,"quiz","Try the Love Calculator"))
        body=box("popSpread",grid..box("popSide",side))
    end
    return box("popOuter",box("pop",frame..body..(c.mobile and c.ad("glazing","popBanner") or "")..
        box("popFoot","18+   •   001872 visitors   •   Best viewed at 800 x 600   •   Webmaster wanted")))
end

function Love.act(c,a)
    local who,line = a:match("^wink(%d+)([12])$")
    local i=tonumber(who or a:match("^fav(%d+)$") or a:match("^ask(%d+)$"))
    local d=c.data
    if members[i] then
        local m=members[i]
        if line and not d["date"..i] then
            d["date"..i]=tonumber(line)
            c.notice(m[1],m[8+tonumber(line)],"plenty/p"..i)
        elseif a=="ask"..i and d["date"..i] then d["stood"..i]=true
        elseif a=="fav"..i then d["fav"..i]=not d["fav"..i] end
    elseif a=="retry" then c.temp.pop=""
    elseif a:match("^quiz[01]$") and #(c.temp.pop or "")<3 then c.temp.pop=(c.temp.pop or "")..a:sub(-1) end
end
function Love.index(add)
    for i,v in ipairs(members) do
        add("plenty/p"..i,v[1],v[5].."  /  "..v[6],v[3])
    end
end
return Love
