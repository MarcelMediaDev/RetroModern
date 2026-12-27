-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/ShopMeals.lua
--  Description: MealDealers kitchen menus, customer reviews and tab-local checkout with charges in pence.
-- =====================================================================================================================

local P=require("ShopPrint")
local box,hit=P.box,P.hit
local Meals={}

local kitchens={
    {"Cluck Off","Blackpole","1.7","Our chicken is locally sourced. We know exactly which roundabout.","Mick",6},
    {"Korma Chameleon","Lowesmoor","3.2","Five restaurants, one kitchen. If you've had the Italian, you've had the Indian.","KevWR1",4},
    {"The Midnight Tin","St John's","4.8","Helping people eat over the sink in the dark since 1893.","Keith",8}
}
local menu={
    {"Chicken burger",699,"Two buns. One former pedestrian.","chicken",1,
     "Comes with lettuce, a little pot of witness protection sauce and an anonymous note asking you to drop the whole thing."},
    {"A big fucking chip",349,"Serves four. Lengthways.","chip",1,
     "Our most popular side. Having trouble getting it through the door? Get someone to stand upstairs and shout left a bit."},
    {"Diet tap water",149,"Less water. Same tap.","water",1,
     "We pass it through seven filters on the way to your feed. The drink comes straight out of the hose behind the bins."},
    {"Ghost kitchen special",899,"Five local restaurants in the same shed.","curry",2,
     "Chef's choice. Our chef would like to be a train driver but his mum's already bought him the trousers."},
    {"Garlic bread?",399,"It's the future. The bread arrives tomorrow.","garlic",2,
     "Seven slices and a loose clove for the walk home. Guaranteed to end a date or extend a tenancy dispute."},
    {"Emotional support naan",495,"For one. It knows.","naan",2,
     "Arrives warm, says you've done enough today and lies there holding the curry together while you have a little cry."},
    {"Break-up cookies",750,"One for each month he wasted.","cookies",3,
     "Two large cookies. On longer relationships we send a bag of flour and let you work through it at your own pace."},
    {"Whole biscuit",1200,"Equivalent to 38,000 loyalty points.","biscuit",3,
     "Keith scoops these out of the crumb machine before anything financial can happen to them. Ask him for a receipt. Watch his face."},
    {"Glass of night water",199,"With one bit floating in it.","water",3,
     "Poured at bedtime, left on a bedside table until just right. You can have a fresh one but then you'll have to get up."}
}
local fees={{"Delivery",349},{"Service fee",199},{"Small order fee",250},{"Restaurant support",99},{"Darren's wellbeing",125},{"Fee processing fee",49}}
local reviews={
    {"Debbie H",9,"The chip caught on the door frame. My Barry put it on the roof rack and it's gone now.","wire/classifieds/1","See the van"},
    {"Darren",2,"Restaurant lovely. Didn't appreciate being charged £1.25 for my own wellbeing.","linkedout/5","View driver"},
    {"BingoDave",7,"Me and the dog split the garlic bread. Wife got the garlic. Bit messy since court.","plenty/p4","Meet Dave"},
    {"VHS_Viv",14,"Tried the night water. Had to rewind it as there was something on it.","plenty/p1","Meet Viv"}
}
local function entry(label,value)
    return box("mdEntry",box("mdLabel",label)..box("mdValue",value))
end
local function basket(c)
    local t=c.temp
    local sum,count,items=0,0,""
    for j,v in ipairs(menu) do
        local q=t["shQ"..j] or 0
        if q>0 then
            sum,count=sum+v[2]*q,count+q
            items=items..entry(q.." × "..v[1],c.money(q*v[2]))
        end
    end
    if count==0 then return 0,0,"" end
    local small=sum<1500
    for j,v in ipairs(fees) do
        if j~=3 or small then
            sum=sum+v[2]
            items=items..entry(v[1],c.money(v[2]))
        end
    end
    if t.mealDaz then
        sum=sum+200
        items=items..entry("DAZ creator offer",c.money(200))
    end
    if t.shTip then
        sum=sum+200
        items=items..entry("Darren's tip",c.money(200))
    end
    return sum,count,items
end
local function photo(c,n,cls)
    local file=c.img("md-food"):gsub("%.png$", ".jpg")
    local w,h=472,262
    if cls=="takeFeast" then
        if c.mobile then w=342 else h=206 end
    elseif cls=="takeCover" then
        h=c.mobile and 214 or 166
    elseif cls=="takePhoto" and c.mobile then h=214 end
    local x,y=(n-1)%3*480+(480-w)//2,(n-1)//3*270+(270-h)//2
    return '<img class="'..cls..'" src="'..file..'" rect="'..x..' '..y..' '..w..' '..h..'"/>'
end
local plates={1,2,false,3,false,4,5}
local function plate(c,i,cls)
    return plates[i] and photo(c,plates[i],cls) or c.photo(menu[i][4],cls)
end

local function head(c,total,count)
    local brand=hit(c,"go:mealdealers","takeLogo",box("takeMark",box("takeHandle","")..box("takeGrin",""))..
        box("takeWord",'Meal<span class="takeOrange">Dealers</span>'))
    local place=c.mobile and "" or c.link("go:mealdealers/area","Deliver now   •   Worcester WR4   ›","takePlace")
    local links=c.mobile and "" or c.link("go:parcel/home","Track order","takeText")..
        c.link("go:mealdealers/reviews","Reviews","takeText")..c.link("go:mealdealers/deals","Offers","takeText")
    local cart=c.link("go:mealdealers/bag",count>0 and "Bag  ("..count..")    "..c.money(total) or "My bag   0","takeBlack")
    return box("takeBar",brand..place..links..cart)..P.alert(c)
end
local function controls(c,i)
    local q=c.temp["shQ"..i] or 0
    local step=q>0 and c.link("sub"..i,"−","takeLess")..box("takeCount",q) or ""
    return box("takeAdjust",box("takePrice",c.money(menu[i][2]))..step..
        (q<5 and c.link("add"..i,q>0 and "+" or "Add +","takeAdd") or box("takeLimit","Max")))
end
local function receipt(c,total,count,items)
    local t=c.temp
    local bill=box("takeLine",box("takeTitle","Your bag")..(count>0 and c.link("empty","Clear","takeText") or ""))
    if count>0 then
        bill=bill..items..box("mdTotal",entry("Total",c.money(total)))..
            box("takeLine",c.link("tip",t.shTip and "No tip" or "Tip £2",t.shTip and "takeBlack" or "takePlace")..
            c.link("pay","Pay "..c.money(total),"takePay"))
        if t.shGuilt then
            bill=bill..P.badge("checkTip","mdPrompt",c.link("confirm","I understand Darren has children","mdWarning"))
        end
    else
        bill=bill..box("takeRow",c.portrait(2,"takeFace")..box("takeCopy","Empty. Darren has already set off, so do hurry up."))
    end
    return box("takeBill",bill..box("takeLine",c.link("go:bank/home","Bank","takeText")..
        c.link("go:parcel/home","Track order","takeText")))
end
local function save(c,i)
    return c.link("keep"..i,c.data["mealKeep"..i] and "Saved" or "Save",c.data["mealKeep"..i] and "takeKept" or "takeSave")
end
local function card(c,i)
    local v=menu[i]
    local art=hit(c,"go:mealdealers/"..i,"takeArt",plate(c,i,"takePhoto"))
    return box("takeCard",art..save(c,i)..box("takeBody",c.link("go:mealdealers/"..i,v[1],"takeName")..
        box("takeDetail",v[3])..controls(c,i)))
end
local function back(c)
    return c.link("go:mealdealers","‹ Back to all food","takeBack")
end
local function detail(c,i)
    local v=menu[i]
    local k=kitchens[v[5]]
    local promo=i==2 and "go:wire/classifieds/2" or v[5]==3 and "go:crumbs" or "go:mealdealers/reviews"
    local label=i==2 and "Have you witnessed a chip theft?" or v[5]==3 and "Try the Crumbs Club" or "Read customer reviews"
    local article=box("takeLine",c.link("go:mealdealers/store"..v[5],k[1].."   ›","takeText")..save(c,i))..
        box("takeHeadline",v[1])..box("takeCopy",v[6])..controls(c,i)..c.link(promo,label,"takeBack")
    local nextDish=i%3==0 and i-2 or i+1
    local item=menu[nextDish]
    local extra=box("takeReview",hit(c,"go:mealdealers/"..nextDish,"takeMini",plate(c,nextDish,"takeThumb"))..
        box("takeGrow",c.link("go:mealdealers/"..nextDish,item[1],"takeName")..controls(c,nextDish)))
    return back(c)..box("takeProduct",plate(c,i,"takePlate")..box("takeAbout",article))..
        box("takeExtra","People who bought this also regretted")..extra
end
local function customers(c)
    local out=back(c)..box("takeHeadline","Unfiltered reviews")
    for i,r in ipairs(reviews) do
        local yes=c.data["mdYes"..i]
        local copy=box("takeName",r[1])..box("takeCopy",r[3])..
            box("takeLine",c.link("helpful"..i,yes and "Helpful +1" or "Helpful",yes and "takeBlack" or "takePlace")..
            c.link("go:"..r[4],r[5],"takeText"))
        out=out..box("takeReview",c.portrait(r[2],"takeFace")..box("takeGrow",copy))
    end
    return out
end
local times={"15–25","25–40","10–15"}
local function store(c,j)
    local k=kitchens[j]
    local first=j*3-2
    local name="go:mealdealers/store"..j
    local art=hit(c,name,"takeArt",plate(c,first,"takeCover")..box("takeETA",times[j].." min")..
        box("takeFlag",({"MOST ORDERED","2 FOR THE PRICE OF 3","OPEN ALL NIGHT"})[j]))
    local rating=box("takeScore",k[3].." / 5")
    return box("takeCard",art..box("takeBody",box("takeRow",c.link(name,k[1],"takeName takeGrow")..rating)..
        box("takeSub",k[2].."   •   £3.49 delivery")..c.link(name,"View menu   ›","takeMenu")))
end
local function grid(c,list,draw)
    local out,row={},{}
    for n,j in ipairs(list) do
        row[#row+1]=draw(c,j)
        if #row==(c.mobile and 1 or 3) or n==#list then
            out[#out+1]=box("takeGrid",table.concat(row))
            row={}
        end
    end
    return table.concat(out)
end
local function nav(c)
    local out={}
    for j,path in ipairs({"home","store1","store2","store3","saved"}) do
        local name=({"All","Chicken","Curry","Dessert","Saved"})[j]
        out[j]=c.link("go:mealdealers/"..path,name,c.page==path and "takeBlack" or "takePlace")
    end
    return box("takeNav",table.concat(out))
end
local function kitchen(c,n)
    local k=kitchens[n]
    return nav(c)..box("takeLine",box("takeHeadline",k[1])..
        c.link("go:mealdealers/reviews",k[3].." / 5","takeScore"))..
        box("takeSub",k[2].."   •   "..times[n].." min   •   £3.49 delivery")..
        box("takeReview",c.portrait(k[6],"takeFace")..box("takeCopy",k[5].."   /   "..k[4]))..
        grid(c,{n*3-2,n*3-1,n*3},card)
end
local function deal(c)
    return hit(c,"go:mealdealers/deals","takeVoucher",box("takeVoucherTag","CREATOR OFFER")..
        box("takeBig","£2 EXTRA")..box("takeSmall","Use code DAZ at checkout")..box("takeCode","Claim offer   ›"))
end
local function home(c)
    local hero=hit(c,"go:mealdealers/1","takeHero",
        box("takePitch",box("takeLabel","MIDNIGHT MENU")..box("takeShout",c.mobile and "Cluck me,<br/>it's late." or "Cluck me, it's late.")..
        (c.mobile and "" or box("takeTagline","Blackpole fried chicken. Open till the police arrive."))..
        box("takeCTA","Order for £6.99   ›"))..photo(c,6,"takeFeast"))
    local lead=box("takeBanner",hero..(c.mobile and "" or deal(c)))
    local town=box("takeRow",box("takeTitle","Open near you")..c.link("go:mealdealers/area","Worcester WR4   ›","takeArea"))
    return lead..nav(c)..town..grid(c,{1,2,3},store)..(c.mobile and deal(c) or "")..
        box("takeTitle","Most ordered tonight")..grid(c,{1,4,7,2,6,8},card)..
        c.link("go:mealdealers/reviews","Read customer reviews   ›","takeBack")
end
local function area(c)
    local out=back(c)..box("takeHeadline","Delivery to Worcester WR4")..
        box("takeCopy","We've assigned your entire postcode to Darren. If you see him, tell him his wife rang.")
    for j,k in ipairs(kitchens) do
        out=out..hit(c,"go:mealdealers/store"..j,"takeReview",c.portrait(k[6],"takeFace")..
            box("takeGrow",box("takeName",k[1])..box("takeSub",k[2].."   •   "..times[j].." minutes")))
    end
    return out..c.link("go:linkedout/5","Meet your driver","takeBack")
end
local function deals(c)
    return (c.page=="bag" and "" or back(c))..box("takePromo",box("takeLabel","DASHCAMDAZ   /   EXCLUSIVE")..
        box("takeHeadline","£2 extra. For him.")..box("takeCopy","Everyone else gets a discount. You've got a creator to support. Add £2 to this order to help Daz pay off that burger.")..
        box("takeLine",c.link("daz",c.temp.mealDaz and "Remove £2" or "Add £2 with DAZ","takeBlack")..
        c.link(c.service and "go:sloptube/drive" or "go:sloptube","Watch Daz   ›","takeText")))
end
local function saved(c)
    local list={}
    for i=1,#menu do if c.data["mealKeep"..i] then list[#list+1]=i end end
    return nav(c)..box("takeHeadline","Your favourites")..(#list>0 and grid(c,list,card) or
        box("takeCopy","Tap Save on any dish. We'll keep it here until you get paid.")..back(c))
end
function Meals.draw(c)
    local total,count,items=basket(c)
    local body
    if c.page=="bag" then
        local edit=""
        for i,v in ipairs(menu) do
            if (c.temp["shQ"..i] or 0)>0 then edit=edit..box("takeEdit",box("takeName",v[1])..controls(c,i)) end
        end
        body=box("takeCheck",back(c)..receipt(c,total,count,items)..edit..deals(c))
    elseif c.page=="home" then
        body=home(c)
    else
        local i=tonumber(c.page)
        local j=tonumber(c.page:match("^store([123])$"))
        local main=menu[i] and detail(c,math.floor(i)) or j and kitchen(c,j) or c.page=="reviews" and customers(c) or
            c.page=="deals" and deals(c) or c.page=="area" and area(c) or c.page=="saved" and saved(c) or home(c)
        if c.service and c.page=="deals" then
            main=main..box("takeRow",box("takeTitle","Daz ordered from"))..store(c,1)
        end
        body=box("takeSplit",box("takeMain",main)..(c.mobile and "" or box("takeSide",receipt(c,total,count,items)..c.ad("crumbs","mdAd"))))
    end
    if c.page=="home" and not c.mobile and count>0 then body=body..box("takeCheck",receipt(c,total,count,items)) end
    return box("take",head(c,total,count)..box("takePage",body)..box("takeFoot",
        c.link("go:mealdealers","MealDealers","takeText")..c.link("go:mealdealers/reviews","Reviews","takeText")..
        c.link("go:parcel/home","Track","takeText")..c.link("go:bank/home","Bank","takeText")))
end
local function empty(t)
    for i=1,#menu do t["shQ"..i]=nil end
    t.shTip,t.shGuilt,t.mealDaz=false,false,false
end
function Meals.act(c,a,shop)
    local t,d=c.temp,c.data
    local j=tonumber(a:match("^add(%d)$") or a:match("^sub(%d)$"))
    local saveId=tonumber(a:match("^keep(%d)$"))
    local r=tonumber(a:match("^helpful(%d)$"))
    local storeId=a:match("^kitchen([123])$")
    if menu[j] then
        local key="shQ"..j
        t[key]=math.max(0,math.min(5,(t[key] or 0)+(a:sub(1,3)=="add" and 1 or -1)))
        t.shGuilt=false
    elseif storeId then c.go("mealdealers/store"..storeId)
    elseif menu[saveId] then d["mealKeep"..saveId]=not d["mealKeep"..saveId]
    elseif a=="daz" then t.mealDaz,t.shGuilt=not t.mealDaz,false
    elseif reviews[r] then d["mdYes"..r]=not d["mdYes"..r]
    elseif a=="empty" then empty(t)
    elseif a=="tip" then t.shTip,t.shGuilt=not t.shTip,false
    elseif a=="pay" or (a=="confirm" and t.shGuilt) then
        local total,count=basket(c)
        if count==0 then return end
        if shop.pending(d) then shop.note(c,"Collect your last order first. Darren's only got one bag.") return end
        if not t.shTip and a=="pay" then t.shGuilt=true c.reveal("checkTip") return end
        if not shop.post(c,-total,"MealDealers") then return end
        local name
        for i,v in ipairs(menu) do
            if (t["shQ"..i] or 0)>0 then
                local business=kitchens[v[5]][1]
                if name and name~=business then name="Mixed bag" break end
                name=business
            end
        end
        empty(t)
        local contents=name.." • "..count.." item"..(count==1 and "" or "s")
        c.notice("MealDealers",contents.." • "..c.money(total)..". Darren has taken the stairs personally.","parcel/home")
        shop.ship(c,contents,total)
    end
end
function Meals.index(add)
    for i,v in ipairs(menu) do
        add("mealdealers/"..i,v[1],kitchens[v[5]][1].."  /  "..v[3],kitchens[v[5]][2])
    end
end
return Meals
