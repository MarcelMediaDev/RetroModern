-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/ShopHomes.lua
--  Description: Rental search and galleries, viewings and a flatshare calculator on RightMoan.
-- =====================================================================================================================

local P=require("ShopPrint")
local box,hit=P.box,P.hit
local Homes={}

-- The original five listing numbers are referenced by old bookmarks and the paper.
local offers={
    {"Riverside landing",995,"Diglis, Worcester","hall","lounge","river","0 beds   /   2 front doors",
     "Beautifully presented space between two flats. Both tenants pass through to get to work. Previous occupant left a periscope for when the Severn comes in.",
     "Is there allocated parking?","Two moorings at high tide. Do you own your own anchor?","wire/4","Local flood report"},
    {"Executive one-bed",1450,"Sheriff Street, Worcester","studio","room","flats","1 bed   /   Third floor",
     "Dedicated workspace. Tenant works nights. Please excuse the man in the chair. He does come out if you press the right button.",
     "Why is my flat on here?","Our software listed it when it detected a ten-minute gap in your tenancy between bank transfers.","wire/classifieds/4","Meet the neighbours"},
    {"Cathedral views",780,"College Green, Worcester","ledge","flat","cathedral","1 ledge   /   No chain   /   No rail",
     "Light and airy. No roof. The pigeons are sitting tenants and have made their position quite clear. First photo shows the view looking in through the next window.",
     "Do the pigeons have to stay?","They are the guarantors.","wire/3","Check the local clock"},
    {"Railway conversion",625,"Foregate Street, Worcester","room","hall","station","1 bench   /   Platform level",
     "Wake up to the smell of coffee and the sound of a man announcing a bus replacement service. Check out by the first train. Interior photos are of our office.",
     "When can I move in?","Phase one is available now. Phase two is currently approaching Droitwich Spa.","wire/2","Transport connections"},
    {"Period keep",2850,"Beyond the bypass","keep","lounge","clouds","14 beds   /   Moat   /   EPC F",
     "Charming gatehouse included. A curse prevents removal of the sitting monarch. Electric only. First month's rent plus a male heir.",
     "Is it furnished?","Yes. Bring a sheet for the rack. Council tax band has been under siege since Sunday.","divine","Make an appointment upstairs"},
    {"Detached starter home",1295,"St John's, Worcester","half","damp","street","2 beds   /   Garden   /   Pets welcome",
     "The left half detached at about twenty past three on Tuesday. Since then the kitchen has enjoyed far more natural light and one of the neighbours has stopped complaining.",
     "Is the work insured?","Yes, all our photos are backed up in the cloud.","wire/weather","Check for high winds"},
    {"Quiet room for one",510,"Blackpole, Worcester","damp","room","market","Room   /   Bills included",
     "Would suit young professional, ideally a surveyor. Wall changes colour according to the season. Current tenant has identified five species new to the county.",
     "Has the damp been treated?","We took it out for dinner on Friday.","plenty/p3","Get a quote for the windows"},
    {"Cottage with parking",1195,"Little Malvern","roses","beams","road","1 bed   /   Private drive",
     "A rare chance to live in the background of your nan's favourite jigsaw. Please keep the curtains open. A lady in Wigan has been stuck on that bit since Easter.",
     "Can you get a van up there?","Yes. Getting it back down is an entirely separate instruction.","onlyvans","Check vehicle access"},
    {"Waterside apartment",1375,"Diglis Basin, Worcester","marina","balcony","river","2 beds   /   Balcony   /   Lift",
     "Panoramic views across the marina. The agent has moved the wheelie bins for the photograph. Please be ready to help put them back after the viewing.",
     "Is that a private balcony?","As of this morning, yes. We took the adjoining bit of scaffolding down.","wire/4","Read the flood warning"},
    {"Victorian terrace",275000,"Barbourne, Worcester","terrace","kitchen","town","3 beds   /   Courtyard   /   Freehold",
     "Original tiles, cast-iron fireplace and the original owner. You’ll find him in the front room. The family thought it best to let the new people tell him.",
     "Is it vacant possession?","He goes to the bowls club on Thursdays. We can do completion then.","wire/classifieds","Furnish it locally"},
    {"Garden annexe",475,"St John’s, Worcester","shed","bulb","street","Studio   /   Garden   /   No bills",
     "An independent dwelling at the bottom of a family garden. Separate entrance via the side gate. A short walk to the bathroom, particularly if you take a run at the fence.",
     "Can I bring a pet?","You’ll need to check with the fox. He was here first.","onlyvans/1","Compare another studio"},
    {"Family semi",329950,"Claines, Worcester","semi","carpet","town","3 beds   /   Driveway   /   Freehold",
     "Sought-after school catchment. The previous owners have been divorced for eight years and continue to share the box room to keep their postcode.",
     "Why is it back on the market?","Youngest got her GCSEs on Thursday. They exchanged on Friday.","mumsthreat","Check the local schools"},
    {"One-bedroom narrowboat",69500,"Diglis, Worcester","boat","cabin","bridge","1 bed   /   42 feet   /   Mooring extra",
     "A lovely little starter home with an ever-changing outlook. Last seen at Upton. If you’re viewing from the towpath you will need to maintain a brisk walk.",
     "Will it come with a key?","Yes. The trick is getting it in as it goes past.","wire/weather","Find out which way the wind blows"},
    {"Former chapel",485000,"Malvern Hills","chapel","glass","clouds","4 beds   /   Vaulted ceilings   /   Freehold",
     "A remarkable conversion with original stained glass and a working bell. Previous owner now lives upstairs. His son may visit over Easter.",
     "Any restrictive covenants?","Ten. First three are mostly about the vendor.","divine/prayer","Contact the previous owner"},
    {"Loft space",685,"The Tything, Worcester","attic","room","street","1 bed   /   All bills   /   Height limit",
     "A characterful top floor room. Our photographer is six foot two and did the whole shoot lying down. Excellent for anyone who’s been told to keep a low profile.",
     "Will a double bed fit?","It’s already in. We built the roof round it.","mealdealers","Order a very flat dinner"}
}

-- Original listings 1 to 8 keep their IDs. Each branch has a different voice.
local teams={
    {"Duncan","Duncan &amp; Sons",3,"I started this business with my two boys. They’re seven and nine, so most of the conveyancing falls to me.",
     "We’ve had twelve offers already. Four from people who have actually seen it."},
    {"Viv","Keyhole Estates",14,"I’ve sold houses in Worcester for 26 years. Some of them I’ve sold 26 times. We call that repeat business.",
     "I can take it to the owner. It’s my husband. He’s on the other end of this sofa."},
    {"Barry","Gavel &amp; Sons",1,"We sell everything from the smallest studio to the largest detached home. Occasionally it’s two photographs of the same property.",
     "That’s very cheeky. I’ve put it in writing and popped it on the fridge."}
}
local areas={"Worcester & nearby","City centre","Riverside","Suburbs","Malvern Hills"}
local zones={3,2,2,2,4,4,4,5,3,4,4,4,3,5,2}
local beds={0,1,0,0,14,2,0,1,2,3,0,3,1,4,1}
local branches={1,1,3,3,2,2,1,2,1,2,1,3,3,2,1}
local featured={8,10,9,11,12,13,5,15,1,2,14,4,6,7,3}
local function sale(i) return offers[i][2]>10000 end
local function pounds(n)
    local digits=tostring(math.floor(n))
    return "£"..(#digits>3 and digits:sub(1,-4)..","..digits:sub(-3) or digits)
end
local function price(i)
    return pounds(offers[i][2])..(sale(i) and "" or " pcm")
end
local function title(s) return box("rmTitle",s) end
local function words(s) return box("rmWords",s) end
local function small(s) return box("rmSmall",s) end
local function link(c,path,label,style) return c.link("go:rightmoan/"..path,label,style or "rmLink") end
local function btn(c,a,label,other) return c.link(a,label,other and "rmGhost" or "rmButton") end
local function row(s) return box("rmRow",s) end
local function wrap(s) return box("rmWrap",s) end
local function panel(s) return box("rmPanel",s) end
local function tag(s) return box("rmTag",s) end
local rect={
    panorama="1 2 1534 289", sky="624 1 910 336", mark="1040 702 470 184", name="1042 885 484 118",
    roses="2 348 508 326",terrace="516 348 504 326",marina="1028 348 504 326",
    parents="3 687 504 333",sell="516 687 504 333"
}
local other={}
for n,key in ipairs({"beams","kitchen","balcony","canal","half","shed","bulb","keep",
    "semi","carpet","boat","cabin","attic","chapel","glass","ledge"}) do
    rect[key]=string.format("%d %d 376 246",(n-1)%4*384+4,(n-1)//4*256+5)
    other[key]=true
end
local function art(c,key,style)
    if not rect[key] then return c.photo(key,style) end
    local src=c.img(other[key] and "rm-homes" or "rm-local"):gsub("%.png$", ".jpg")
    return '<img class="'..style..'" src="'..src..'" rect="'..rect[key]..'"/>'
end
local function photo(c,i,n,style)
    local o=offers[i]
    if n==3 then return P.localPhoto(c,o[6],style) end
    return art(c,o[n+3],style)
end
local function saved(c,i)
    return c.link("fav"..i,c.data["shFav"..i] and "Saved" or "+ Save","rmSave")
end
local function header(c)
    local logo=hit(c,"go:rightmoan","rmLogo",art(c,"mark","rmMark")..art(c,"name","rmName"))
    local main=c.mobile and "" or link(c,"buy","Buy")..link(c,"rent","Rent")..link(c,"sell","Sell")..
        link(c,"agents","Find an agent")..link(c,"guide","Moving advice")
    local my=link(c,"saved","Saved")..(c.mobile and "" or link(c,"viewings","Viewings"))..
        link(c,"menu",c.mobile and "Menu" or "MR","rmAvatar")
    return box("rmHead",logo..main..box("rmPush","")..my)
end
local function ad(c,sell)
    return hit(c,"go:rightmoan/"..(sell and "sell" or "parents"),"rmAdvert",
        art(c,sell and "sell" or "parents","rmFill")..box("rmOffer",sell and "Get a cash offer  ›" or "Check your eligibility  ›"))
end
local function card(c,i)
    local o,d=offers[i],c.data
    return box("rmTile",hit(c,"go:rightmoan/"..i,"rmThumb",photo(c,i,1,"rmFill")..
        box("rmRibbon",d["shBook"..i] and "VIEWING" or sale(i) and "FOR SALE" or "TO RENT")..
        box("rmSticker",price(i)))..box("rmPad",link(c,i,o[1],"rmCardName")..small(o[3])..
        row(box("rmTag",beds[i]==0 and "Studio" or beds[i].." bed")..saved(c,i))))
end
local function section(c,s,a,label)
    return row(title(s)..box("rmPush","")..c.link(a,label,"rmLink"))
end
local function areaPicker(c)
    if not c.temp.rmPicker then return "" end
    local list={}
    for i,name in ipairs(areas) do list[i]=c.link("area"..i,name,"rmChoice") end
    return P.badge("rmAreas","rmChoices",table.concat(list))
end
local function home(c)
    local t=c.temp
    local hero=box("rmHero",art(c,c.mobile and "sky" or "panorama","rmSky")..
        box("rmIntro",box("rmBill","Find your next move.")..box("rmPitch","Or just see what the neighbours paid.")..
        box("rmSearch",c.link("picker",areas[t.rmArea or 1].."    +","rmField")..
            link(c,"rent","To rent","rmRent")..link(c,"buy","For sale","rmBuy"))))
    local start=t.rmSlide or 1
    local n=c.mobile and 1 or 3
    local tiles={}
    for k=0,n-1 do tiles[k+1]=card(c,featured[(start+k-1)%#featured+1]) end
    if not c.mobile then tiles[4]=box("rmTile",ad(c,false)..small("ADVERTISEMENT")) end
    local top=section(c,c.mobile and "Just added" or "Just added in Worcester","slide","Next  ›")
    local more=section(c,"Under £1,000","go:rightmoan/deals","See all  ›")..
        box("rmGrid",card(c,1)..card(c,7)..card(c,15)..box("rmTile",ad(c,true)))
    return hero..wrap(areaPicker(c)..top..box("rmGrid",table.concat(tiles))..
        (c.mobile and ad(c,false) or "")..more..panel(tag("LOCAL KNOWLEDGE")..title("What your letting agent meant")..
        words("“An up-and-coming area.”   The police helicopter has been round twice.")..link(c,"guide","Read the phrasebook  ›")))
end
local function agent(c,n)
    local a=teams[n]
    return hit(c,"go:rightmoan/agent"..n,"rmAgent",c.portrait(a[3],"rmFace")..
        box("rmWho",box("rmCardName",a[1])..small(a[2])))
end
local function compare(c,ids)
    local start=(c.temp.rmPair or 0)%#ids+1
    local a,b=ids[start],ids[start%#ids+1]
    local function pair(one,two)
        return box("rmPair",box("rmHalf",one)..box("rmHalf",two))
    end
    local function thumb(i)
        return hit(c,"go:rightmoan/"..i,"rmComparePic",photo(c,i,1,"rmFill")..box("rmCardName",offers[i][1]))
    end
    local function initial(i)
        local n=offers[i][2]
        return sale(i) and pounds(n/10).." deposit" or pounds(n*12*5/52).." deposit"
    end
    local function visit(i)
        return c.data["shBook"..i] and "Viewing at "..(c.data["rmTime"..i] or "09.00") or "No viewing"
    end
    local controls=btn(c,"compare","Close",true)..(#ids>2 and btn(c,"nextpair","Next pair") or "")
    return panel(row(controls)..pair(thumb(a),thumb(b))..pair(price(a),price(b))..
        pair(offers[a][7],offers[b][7])..pair(initial(a),initial(b))..pair(visit(a),visit(b))..
        small("Illustration based on five weeks’ rent or a 10% deposit to buy."))
end

local function find(c)
    local t,d,p=c.temp,c.data,c.page
    local personal=p=="saved" or p=="viewings"
    local branch=tonumber(p:match("^agent([123])$"))
    local buying=p=="buy"
    local deals=p=="deals"
    local cap=t.shCheap and (buying and 300000 or 1000)
    local ids={}
    for _,i in ipairs(featured) do
        local o=offers[i]
        local allowed=p=="saved" and d["shFav"..i] or p=="viewings" and d["shBook"..i] or
            branch and branches[i]==branch or deals and o[2]<1000 or
            (p=="rent" or p=="buy") and sale(i)==buying and (not cap or o[2]<cap)
            and (not t.rmnBeds or beds[i]>=1)
            and (not t.rmArea or t.rmArea==1 or zones[i]==t.rmArea)
        if allowed then ids[#ids+1]=i end
    end
    if t.rmnAsc then table.sort(ids,function(a,b) return offers[a][2]<offers[b][2] end) end
    local label=({saved="Saved homes",viewings="My viewings",deals="Under £1,000",buy="For sale",rent="To rent"})[p] or "Agent listings"
    local lead=""
    if branch then
        lead=panel(agent(c,branch)..words(teams[branch][4])..link(c,"agents","All branches  ›"))
    elseif not personal and not deals then
        lead=box("rmFilters",c.link("picker",areas[t.rmArea or 1].."  +","rmLoc")..
            btn(c,"cheap",t.shCheap and (buying and "Under £300k" or "Under £1k") or "Max price +",not t.shCheap)..
            btn(c,"beds",t.rmnBeds and "1+ beds" or "Beds +",not t.rmnBeds)..
            link(c,buying and "rent" or "buy",buying and "To rent" or "For sale"))..areaPicker(c)
    end
    lead=lead..section(c,label.." ("..#ids..")","order",t.rmnAsc and "Recommended" or "Lowest price")
    if p=="saved" and #ids>1 then
        if t.rmCompare then return wrap(lead..compare(c,ids)) end
        lead=lead..row(btn(c,"compare","Compare saved homes"))
    end
    local rows={}
    for _,i in ipairs(ids) do
        local o=offers[i]
        local status=d["shBook"..i] and ("Booked  /  "..(d["rmTime"..i] or "09.00")) or teams[branches[i]][2]
        local pic=hit(c,"go:rightmoan/"..i,"rmListArt",photo(c,i,1,"rmFill")..box("rmRibbon",sale(i) and "FOR SALE" or "TO RENT"))
        local copy=row(box("rmPrice",price(i))..saved(c,i))..link(c,i,o[1],"rmCardName")..small(o[3])..
            box("rmFacts",o[7])..box("rmSnippet",o[8]:match("^[^.]+")..".")..small(status)
        rows[#rows+1]=box("rmListing",pic..box("rmSummary",copy))
    end
    if #ids==0 then
        rows[1]=panel(title(personal and "Nothing here yet." or "No matches")..
            words(personal and "Open a listing to save it or arrange a viewing." or "Have you tried being born earlier?")..
            (personal and link(c,"home","Browse homes") or btn(c,"clear","Reset filters")))
    end
    local side=branch and "" or panel(tag("LOCAL EXPERT")..agent(c,1)..words(teams[1][4])..
        link(c,"agents","Meet all three agents  ›"))
    side=side..ad(c,buying)..c.ad("onlyvans","rmWide")
    return wrap(lead..box("rmSplit",box("rmList",table.concat(rows))..box("rmSide",side)))
end

local function money(c,i)
    local t,o=c.temp,offers[i]
    if sale(i) then
        local pc=t.rmDeposit or 10
        local deposit=o[2]*pc/100
        local term=t.rmTerm or 25
        local r=.05/12
        local payment=(o[2]-deposit)*r/(1-(1+r)^(-12*term))
        return panel(title("Mortgage calculator")..row(btn(c,"deposit",pc.."% deposit",true)..btn(c,"term",term.." years",true))..
            box("rmPrice",pounds(payment).." a month")..words("Deposit "..pounds(deposit).."  /  5% fixed for this illustration.")..
            link(c,"parents","Need help from Mum & Dad?  ›"))
    end
    local mates=t.shTenants or 1
    return panel(title("Split the rent")..row(btn(c,"less","−",true)..btn(c,"more",mates.." sharing   +"))..
        box("rmPrice",c.money(math.ceil(o[2]*100/mates)).." each")..
        words("Per month. "..(mates>beds[i] and "Someone’s getting very familiar with the sofa." or "Bills and emotional labour excluded."))..
        c.link("go:bank","Check your balance  ›","rmLink"))
end
local function detail(c)
    local i=P.index(c,offers)
    local o,d,t=offers[i],c.data,c.temp
    local n=t.rmnImage==i and t.rmnFrame or 1
    local heading=row(link(c,sale(i) and "buy" or "rent","‹  Results")..box("rmPush","")..
        c.link("sheet","Download details","rmLink")..link(c,i%#offers+1,"Next  ›"))
    local gallery=hit(c,"picture","rmGallery",photo(c,i,n,"rmFill")..box("rmRibbon",o[1])..
        box("rmSticker",n.." / 3   "..({"Property","Inside","Local area"})[n]))
    local thumbs={}
    for j=1,3 do thumbs[j]=hit(c,"frame"..j,j==n and "rmSelected" or "rmFrame",photo(c,i,j,"rmFill")) end
    local who=branches[i]
    local question=t.shAsk==i
    local appointment=d["shBook"..i]
    local intro=row(box("rmPrice",price(i))..saved(c,i))..title(o[1])..words(o[3])..box("rmFacts",o[7])..agent(c,who)
    local booking=appointment and box("rmGood","Viewing tomorrow at "..(d["rmTime"..i] or "09.00")) or
        row(small("Tomorrow")..c.link("time",(t.rmTime or "09.00").."  ›","rmLink"))
    local controls=row(btn(c,"book",appointment and "Cancel visit" or "Book viewing")..btn(c,"ask",question and "Close" or "Ask agent",true))
    local reply=""
    if question then
        local answer=t.rmAskPrice and teams[who][5] or o[10]
        reply=P.badge("rmnChat","rmChat",box("rmYou",t.rmAskPrice and "Would they take half?" or o[9])..
            box("rmReply",teams[who][1].."   /   "..answer)..c.link("haggle",t.rmAskPrice and o[9] or "Would they take half?","rmLink"))
    end
    local left=box("rmLeft",gallery..box("rmThumbs",table.concat(thumbs)))
    local right=box("rmRight",panel(intro..booking..controls..reply))
    local description=panel(title("Agent’s description")..words(o[8])..c.link("go:"..o[11],o[12].."  ›","rmLink"))
    return wrap(heading..box("rmSplit",left..right)..box("rmSplit",box("rmLeft",description..c.ad("glazing","rmWide"))..
        box("rmRight",money(c,i))))
end
local function services(c)
    local p,t=c.page,c.temp
    if p=="menu" then
        local rows={}
        for _,v in ipairs({{"rent","Homes to rent"},{"buy","Homes for sale"},{"saved","Saved homes"},{"viewings","My viewings"},
            {"agents","Find an agent"},{"sell","Get a valuation"},{"parents","Bank of Mum & Dad"},{"guide","Moving advice"}}) do
            rows[#rows+1]=link(c,v[1],v[2].."    ›","rmChoice")
        end
        return panel(title("My Rightmoan")..table.concat(rows))
    elseif p=="agents" then
        local list={}
        for n,v in ipairs(teams) do list[n]=panel(agent(c,n)..words(v[4])..link(c,"agent"..n,"View properties  ›")) end
        return section(c,"Meet the agents","go:rightmoan/rent","To rent  ›")..table.concat(list)
    elseif p=="parents" or p=="sell" then
        local parents=p=="parents"
        local question=parents and "How do your parents answer the phone?" or "What condition is your shed in?"
        local choices=parents and {"Hello, darling.","How much this time?","We’ve moved."} or
            {"Watertight","You can see daylight","It’s a pile of wood"}
        local answers=parents and {"Approved in principle. Your brother gets the same amount. Please tell him it was his idea.",
            "Mum says £20. Dad says you owe him £20. Congratulations on paying off a loan.",
            "Application declined. We’ve listed their house. You can take a look if you like."} or
            {"£74,995. We’ll market it as a coach house. Can you lose the lawnmower?",
             "£109,500. South-facing skylight. Tell the buyer the bucket is a water feature.",
             "£164,000. Cleared plot with materials on site. We’ve booked a photographer for Tuesday."}
        local tip=parents and t.rmParents or (not parents and t.rmSell)
        local actions={}
        for i,v in ipairs(choices) do actions[i]=c.link("quote"..i,v,"rmChoice") end
        local result=tip and P.badge("rmAnswer","rmChat",words(answers[tip])..link(c,parents and "12" or "11","See related property  ›")) or ""
        return box("rmSplit",box("rmLeft",art(c,parents and "parents" or "sell","rmFill"))..
            box("rmRight",panel(title(question)..table.concat(actions)..result)))
    end
    local list={}
    for _,v in ipairs({{"Ideal for commuters","The train announces itself in your bedroom. So does the replacement bus.",4},
        {"Scope to extend","In its current state you’ll need to sleep with the door open.",11},
        {"Character features","The bathroom carpet has been listed separately by Historic England.",12},
        {"A stone’s throw from the water","Someone has to go and fetch that stone every February.",1},
        {"Chain free","The previous owner has taken it with the anchor.",13}}) do
        list[#list+1]=panel(title("“"..v[1].."”")..words(v[2])..link(c,v[3],"See an example  ›"))
    end
    return box("rmSplit",box("rmLeft",title("The estate agent phrasebook")..table.concat(list))..
        box("rmRight",ad(c,false)..c.ad("glazing","rmWide")))
end
function Homes.draw(c)
    local p=c.page
    local head=header(c)
    local body
    if p=="home" then body=home(c)
    elseif offers[tonumber(p)] then body=detail(c)
    elseif p=="rent" or p=="buy" or p=="saved" or p=="viewings" or p=="deals" or p:match("^agent[123]$") then body=find(c)
    elseif p=="agents" or p=="guide" or p=="parents" or p=="sell" or p=="menu" then body=wrap(services(c))
    else body=home(c) end
    return box("rmSite",head..P.alert(c)..body..box("rmFooter",link(c,"home","Home")..link(c,"menu","My Rightmoan")..
        link(c,"guide","Advice")..c.link("go:wire","News","rmLink")))
end
function Homes.act(c,a,shop)
    local i=P.index(c,offers)
    local d,t=c.data,c.temp
    local j=tonumber(a:match("^fav(%d+)$"))
    local frame=tonumber(a:match("^frame([123])$"))
    local area=tonumber(a:match("^area([12345])$"))
    local quote=tonumber(a:match("^quote([123])$"))
    if a=="picture" or frame then
        t.rmnFrame=frame or ((t.rmnImage==i and t.rmnFrame or 1)%3+1)
        t.rmnImage=i
    elseif a=="save" or offers[j] then
        local key="shFav"..(j or i)
        d[key]=not d[key]
    elseif a=="ask" then
        t.shAsk,t.rmAskPrice=t.shAsk~=i and i or nil,false
        if t.shAsk then c.reveal("rmnChat") end
    elseif a=="haggle" then t.rmAskPrice=not t.rmAskPrice c.reveal("rmnChat")
    elseif a=="book" then
        local key="shBook"..i
        local time=t.rmTime or "09.00"
        if not d[key] then
            for k=1,#offers do
                if d["shBook"..k] and (d["rmTime"..k] or "09.00")==time then
                    shop.note(c,"Already viewing "..offers[k][1].." at "..time..". Choose another time.")
                    return
                end
            end
        end
        d[key]=not d[key]
        d["rmTime"..i]=d[key] and time or nil
        if d[key] then
            c.notice("Rightmoan",offers[i][1].." tomorrow at "..time..". "..(i==2 and "Let yourself in and act surprised." or
                "Bring ID and a reference from your unborn children."),"rightmoan/"..i)
        end
        shop.note(c,d[key] and "Viewing confirmed. Check your inbox." or "Viewing cancelled. Duncan keeps the petrol money.")
    elseif a=="time" then t.rmTime=({["09.00"]="12.30",["12.30"]="17.45",["17.45"]="09.00"})[t.rmTime or "09.00"]
    elseif a=="sheet" then
        local o=offers[i]
        c.download("Property-"..i..".txt",table.concat({o[1],o[3],price(i),o[7],o[8],"Agent   /   "..teams[branches[i]][1]},"\n"))
        shop.note(c,"Property details saved to Files.")
    elseif a=="less" then t.shTenants=math.max(1,(t.shTenants or 1)-1)
    elseif a=="more" then t.shTenants=math.min(12,(t.shTenants or 1)+1)
    elseif a=="deposit" then t.rmDeposit=(t.rmDeposit or 10)%30+5
    elseif a=="term" then t.rmTerm=(t.rmTerm or 25)==35 and 15 or (t.rmTerm or 25)+5
    elseif a=="compare" then t.rmCompare,t.rmPair=not t.rmCompare,0
    elseif a=="nextpair" then t.rmPair=(t.rmPair or 0)+1
    elseif a=="slide" then t.rmSlide=((t.rmSlide or 1)+(c.mobile and 1 or 3)-1)%#featured+1
    elseif a=="picker" then t.rmPicker=not t.rmPicker if t.rmPicker then c.reveal("rmAreas") end
    elseif area then t.rmArea,t.rmPicker=area,false c.go("rightmoan/"..c.page)
    elseif quote then
        if c.page=="parents" then t.rmParents=quote else t.rmSell=quote end
        c.reveal("rmAnswer")
    elseif a=="cheap" then t.shCheap=not t.shCheap
    elseif a=="beds" then t.rmnBeds=not t.rmnBeds
    elseif a=="order" then t.rmnAsc=not t.rmnAsc
    elseif a=="saved" then c.go(c.page=="saved" and "rightmoan" or "rightmoan/saved")
    elseif a=="clear" then t.shCheap,t.rmnBeds,t.rmnAsc,t.rmArea,t.rmPicker=nil,nil,nil,nil,nil end
end
function Homes.index(add)
    for i,v in ipairs(offers) do add("rightmoan/"..i,v[1],v[3].."  /  "..price(i),v[8]) end
end
return Homes
