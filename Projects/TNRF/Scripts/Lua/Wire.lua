-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/Wire.lua
--  Description: The Worcester Wire front page, local desks and newspaper reader on both devices.
-- =====================================================================================================================

local stories=require("WireStories")
local localDesk=require("WireLocal")
local html=require("DeskView").html
local Wire={}
local sections={
    {"home","Home"},{"news","News"},{"sport","Sport"},{"events","What's On"},{"traffic","Traffic"},
    {"food","Food"},{"homes","Homes"},{"community","Letters"},{"classifieds","Classifieds"},
    {"weather","Weather"},{"account","My Wire"}
}
local pages={}
for _,pair in ipairs(sections) do pages[pair[1]]=pair[2] end
local sponsors={"onlyvans","mealdealers","rightmoan","divine"}
local function box(class,body)
    return '<div class="'..class..'">'..body..'</div>'
end
local function hit(c,url,class,body)
    return '<div class="wwhit '..class..'" '..c.attr("go:"..url)..'>'..body..'</div>'
end
local function photo(c,i)
    if i==1 then return c.img("wire-lights"):gsub("%.png$", ".jpg") end
    return c.photo(stories[i].photo)
end
local function picture(c,i,style)
    return '<img class="'..style..'" src="'..photo(c,i)..'"/>'
end
local function go(c,path,label,class)
    return c.link("go:wire/"..path,label,class or "wwtext")
end
local function heading(c,text)
    return box("wwrule",c.esc(text))
end
local function ad(c,i)
    local src=c.img("wire-ads"):gsub("%.png$", ".jpg")
    local xy=((i-1)%2)*576+2 .." "..math.floor((i-1)/2)*384+2
    return hit(c,sponsors[i],"wwadvert",box("wwpaid","ADVERTISEMENT")..
        '<img class="wwad" src="'..src..'" rect="'..xy..' 572 380"/>')
end

local function header(c,current)
    local small=c.mobile
    local weather=hit(c,"wire/weather","wwweather",
        box("wwsun",box("wwcloud",""))..box("wwdegrees","8°C")..
        (small and "" or box("wwweathertext","Worcester<br/>Light rain")))
    local front=c.attr("go:wire")
    local reader=small and go(c,"menu","Menu","wwmenu") or box("wwreader",
        go(c,"account","My Wire","wwlogin")..go(c,"account",c.data.wwLetter and "Subscribed" or "Subscribe","wwsub"))
    local nav={}
    for i,v in ipairs(sections) do
        if i<=9 and (not small or i<=4) then
            nav[#nav+1]=go(c,v[1],v[2],current==v[2] and "wwtab wwactive" or "wwtab")
        end
    end
    if not small then nav[#nav+1]=go(c,"menu","More +","wwtab") end
    local ticker=""
    if c.page=="home" then
        local text=c.data.diStaff and "Heaven denies leak after internal film emerges" or
            c.data.shBook2 and "Tenant books a viewing of his own flat" or
            c.data.shCrumbs and "Bakery parts with an actual crumb. Trading suspended" or
            "City buys second traffic cone after 14 years of talks"
        local story=c.data.diStaff and 1 or c.data.shBook2 and 4 or c.data.shCrumbs and 6 or 5
        if small then text=stories[story].short end
        ticker=hit(c,"wire/"..story,"wwline wwticker",box("wwbreaking","BREAKING")..
            box("wwstrap",c.esc(text))..(small and "" or box("wwlate","WEDNESDAY    /    LATE EDITION")))
    end
    if not small and c.page=="home" then
        ticker=box("wwline weTicker",ticker..hit(c,"wire/7","wePlus",box("wePlusTag","SPORT")..
            box("wePlusTitle","Keeper booked for moving his Corsa   ›")))
    end
    return html("wire-header",{weather=weather,front=front,logo=c.img("wire-name"),reader=reader,
        nav=table.concat(nav),ticker=ticker})
end

local function meta(c,i)
    local v=stories[i]
    return (v.ago=="Just in" and v.ago or v.ago.." ago").."    /    "..(#v.comments+(c.data["prwire"..i] and 2 or 0)).." comments"
end
local function teaser(c,i,style)
    local v=stories[i]
    return hit(c,"wire/"..i,style,picture(c,i,"wwthumb")..
        box("wwblurb",box("wwtag",c.esc(v.section))..box("wwsmalltitle",c.esc(v.short))..
        box("wwmeta",c.esc(meta(c,i)))))
end
local function strip(c,ids)
    local list={}
    for _,i in ipairs(ids) do list[#list+1]=teaser(c,i,"wwcard") end
    return box("wwstrip",table.concat(list))
end
local function letter(c)
    return box("wwletter",box("wwtag","THE NIGHT SHIFT")..box("wwsmalltitle","Get the late edition")..
        box("wwsummary",c.data.wwLetter and "Signed up. We have told the neighbours." or
        "All the news you missed while looking for the news under an advert.")..
        c.link("newsletter",c.data.wwLetter and "Unsubscribe" or "Send me the headlines","wwbutton"))
end
local function popular(c,exclude)
    local rows={heading(c,"Most read")}
    for _,i in ipairs({4,11,10,3,2,1}) do
        if i~=exclude and #rows<6 then
            rows[#rows+1]=hit(c,"wire/"..i,"wwrank",box("wwnumber",#rows)..
                box("wwranktitle",c.esc(stories[i].short)))
        end
    end
    return table.concat(rows)
end
local function rail(c,n)
    return box("wwrail",ad(c,(n-1)%4+1)..popular(c,n)..letter(c)..ad(c,(n+1)%4+1))
end

-- The desktop late edition keeps the news desk and the display ads beside the lead.
local function banner(c,lower)
    local y=lower and 302 or 2
    local src=c.img("wire-specials"):gsub("%.png$", ".jpg")
    return hit(c,lower and "mealdealers" or "wire/pane","weBanner",
        '<img class="weBill" src="'..src..'" rect="2 '..y..' 1196 296"/>')
end

local function bulletin(c)
    local trending=c.temp.wireTrending
    local function tab(key,label,active)
        return c.link(key,label,active and "weTab weOn" or "weTab")
    end
    local tabs=tab("latest","Latest news",not trending)..tab("top","Most read",trending)
    local rows={box("weTabs",tabs)}
    for n,i in ipairs(trending and {11,10,19,23} or {25,2,15,4}) do
        local v=stories[i]
        local label=trending and ("No. "..n) or v.ago
        rows[#rows+1]=hit(c,"wire/"..i,"weBrief",picture(c,i,"weSquare")..
            box("weBriefCopy",box("weBrow",c.esc(v.section).."    /    "..label)..box("weBriefTitle",c.esc(v.short))))
    end
    return box("weDesk",table.concat(rows))
end

local function lateEdition(c)
    local v=stories[1]
    local lead=hit(c,"wire/1","weLead",'<img class="weRiver" src="'..photo(c,1)..'" rect="0 0 960 470"/>'..
        box("weExclusive","EXCLUSIVE")..box("weMainTitle",c.esc(v.title))..box("weSummary",c.esc(v.deck))..
        box("weCredit","By "..v.writer.."     /     "..meta(c,1)))
    local desk=bulletin(c)
    local ads=box("weAds",ad(c,1)..banner(c,false)..banner(c,true))
    local top=box("weColumns",lead..desk..ads)
    local more=box("weLinks",box("weNow","IN FOCUS")..
        go(c,"3","The missing minute","weTopic")..go(c,"22","Free parking","weTopic")..
        go(c,"10","Gull crisis","weTopic")..go(c,"classifieds","Small ads","weTopic")..
        go(c,"28","Corrections","weTopic"))
    local feed={strip(c,{11,19,23}),heading(c,"Sport"),strip(c,{7,8,10}),
        heading(c,"Eating out"),strip(c,{16,17,18}),heading(c,"What's on"),strip(c,{12,13,14}),
        heading(c,"Around the city"),strip(c,{3,5,6})}
    local side=ad(c,4)..popular(c,1)..ad(c,3)..letter(c)..ad(c,2)
    return box("wwline",top..more..box("wwspread",box("wwmain",table.concat(feed))..box("wwrail",side)))
end

local function pane(c)
    local pick=c.temp.pane
    local prices={"£86.00 for the pane. £450 to get the bloke off your landing who’s explaining how to fit it.",
        "Your policy excludes acts of God. Good news, our Dave went to school with the lad. He’ll have a word.",
        "That’s a bay window, love. We put that in last Thursday."}
    local advert=box("weSponsor",banner(c,false))
    local choices=c.link("pane1","A football","wwoption")..c.link("pane2","A small luminous bloke","wwoption")..
        c.link("pane3","It just sticks out a bit","wwoption")
    return box("wwline wwspread",box("wwmain",heading(c,"Advertisement   /   Pane Relief")..advert..
        box("wwsmalltitle","What came through your window?")..choices..
        (pick and box("wwlost",prices[pick]) or "")..go(c,"classifieds/4","Read a customer testimonial   ›"))..
        box("wwrail",ad(c,3)))
end

local function front(c)
    local v=stories[1]
    local lead=c.attr("go:wire/1")
    local cards=strip(c,{2,4,11})
    local extra={}
    if c.mobile then
        cards=ad(c,1)..heading(c,"Latest headlines")..cards
        extra[1]=popular(c,1)..letter(c)
    end
    local side=c.mobile and "" or rail(c,1)
    for _,row in ipairs({{"Sport",7,8,10},{"Eating out",15,16,17},{"What's on",12,13,14},{"Around the city",3,5,6}}) do
        extra[#extra+1]=heading(c,row[1])..strip(c,{row[2],row[3],row[4]})
        if c.mobile and row[2]==7 then extra[#extra+1]=ad(c,2) end
    end
    return html("wire-front",{lead=lead,hero=photo(c,1),flash="EXCLUSIVE",title=v.title,deck=v.deck,
        meta=meta(c,1),strip=cards,rail=side,rest=box("wwline",table.concat(extra))})
end

local function listing(c,label)
    local entries={}
    for i,v in ipairs(stories) do
        if v.section==label or label=="All stories" or (label=="Saved stories" and c.data["wwSaved"..i]) then
            entries[#entries+1]=teaser(c,i,"wwrow")
        end
    end
    local feed=heading(c,label)..(#entries==0 and box("wwsummary","Save an article to read it here on either device.") or table.concat(entries))
    return box("wwline wwspread",box("wwmain",feed)..(c.mobile and "" or rail(c,2)))
end
local function poll(c,i)
    local v=stories[i]
    local choice=c.data["prwire"..i.."v"]
    local yes=v.yes+(choice==1 and 1 or choice==2 and -1 or 0)
    local function vote(n,label,pct)
        if choice then label=(n==choice and "You voted " or "")..label.."   "..pct.."%" end
        return c.link("vote"..n,label,n==choice and "wwvote wwselected" or "wwvote")
    end
    return box("wwpoll",box("wwtag","HAVE YOUR SAY")..box("wwsmalltitle",c.esc(v.poll))..
        box("wwflex",vote(1,"Yes",yes)..vote(2,"No",100-yes)))
end
local function thread(c,i)
    local v=stories[i]
    local reply=v.replies[c.data["prwire"..i]]
    local function comment(user,text)
        return box("wwcomment",box("wwuser",c.esc(user))..box("wwsummary",c.esc(text)))
    end
    local rows={heading(c,"Reader comments"),comment(v.comments[1][1],v.comments[1][2])}
    if reply then
        rows[3]=box("wwindent",comment("Marcel",reply[1])..comment(v.comments[1][1],reply[2])..
            c.link("undo","Withdraw reply","wwtext"))
    else
        rows[3]=box("wwindent",box("wwtag","REPLY AS MARCEL")..c.link("say1",v.replies[1][1],"wwoption")..
            c.link("say2",v.replies[2][1],"wwoption"))
    end
    for j=2,#v.comments do rows[#rows+1]=comment(v.comments[j][1],v.comments[j][2]) end
    return table.concat(rows)
end

local function article(c,i)
    local v=stories[i]
    local saved=c.data["wwSaved"..i]
    local buttons=c.link("keep",saved and "Saved" or "Save","wwtool")..c.link("clip",c.data.file1=="wire"..i..".txt" and "In Files" or "Download","wwtool")
    local enlarge=c.attr("go:wire/photo/"..i)
    local body={}
    for j,text in ipairs(v.body) do
        body[#body+1]=box("wwcopy",c.esc(text))
        if j==1 then body[#body+1]=c.link("go:"..v.link,v.cta.."   ›","wwcross") end
        if j==3 and c.mobile then body[#body+1]=ad(c,1+i%4) end
    end
    if i==1 then
        body[#body+1]=hit(c,"divine/staff","wwlost",box("wwtag","LOST AND FOUND")..
            "Six gold rings on elastic. Leave the tag marked BINGO attached. Reward in the next life."..box("wwtext","Contact Celestial Dispatch   ›"))
    end
    local feedback=poll(c,i)..thread(c,i)
    local side=c.mobile and "" or rail(c,i%4+1)
    local notes={[1]=c.data.diStaff and "Celestial Dispatch denies leak. We asked how they got our number.",
        [4]=c.data.shBook2 and "Local tenant books viewing of own flat. Estate agent to bring spare keys.",
        [6]=c.data.shCrumbs and "Bakery parts with actual crumb. Trading suspended."}
    return html("wire-story",{section=v.section.."    /    Worcester",title=v.title,deck=v.deck,who="By "..v.writer.."   /   "..(v.ago=="Just in" and v.ago or v.ago.." ago"),
        buttons=buttons,enlarge=enlarge,image=photo(c,i),caption=i==1 and "The six lights over the Severn   /   Artist’s impression" or v.caption,
        update=notes[i] and box("wwlost",notes[i]) or "",copy=table.concat(body),poll=feedback,thread="",rail=side,
        related=box("wwline",heading(c,"Up next")..strip(c,{i%#stories+1,(i+1)%#stories+1,(i+2)%#stories+1}))})
end
local function menu(c)
    local entries={heading(c,"Explore the Wire")}
    for _,v in ipairs(sections) do entries[#entries+1]=go(c,v[1],v[2],"wwoption") end
    entries[#entries+1]=go(c,"all","All stories","wwoption")
    return box("wwline",table.concat(entries))
end
function Wire.draw(c)
    c.photo=function(k) return (c.mobile and "../Desktop/" or "").."art/wire/"..k..".jpg" end
    local i=tonumber(c.page)
    local big=tonumber(c.page:match("^photo/(%d+)$"))
    local current=stories[i] and stories[i].section or pages[c.page]
    local mast=header(c,current)
    local body
    if stories[i] then body=article(c,i)
    elseif stories[big] then body=box("wwline",go(c,big,"‹   Back to article","wwoption")..picture(c,big,"wwcover"))
    elseif c.page=="menu" then body=menu(c)
    elseif c.page=="account" then body=box("wwline",letter(c))..listing(c,"Saved stories")
    elseif c.page=="weather" or c.page=="community" or c.page:match("^classifieds") then
        body=box("wwlocalwrap",localDesk.draw(c))
    elseif c.page=="home" then body=c.mobile and front(c) or lateEdition(c)
    elseif c.page=="pane" then body=pane(c)
    else body=listing(c,current or "All stories") end
    return box((not c.mobile and c.page=="home") and "ww weEdition" or "ww",mast..body..box("wwfoot",go(c,"home","Front page","wwbottom")..go(c,"all","All stories","wwbottom")..go(c,"menu","Sections","wwbottom"))..box("wwcredits","Archive and illustrative photography   /   Credits in Desktop/art/wire/credits.txt"))
end
function Wire.act(c,a)
    if a:sub(1,6)=="local_" then return localDesk.act(c,a) end
    local i=tonumber(c.page)
    local v=stories[i]
    local d=c.data
    if a=="top" or a=="latest" then c.temp.wireTrending=a=="top"
    elseif a:match("^pane[123]$") then c.temp.pane=tonumber(a:sub(5))
    elseif a=="newsletter" then
        d.wwLetter=not d.wwLetter
        if d.wwLetter then c.notice("The Night Shift",stories[1].title..". Plus, the strangest pub quiz in the county.","wire/11") end
    elseif v then
        local key="prwire"..i
        if a=="vote1" or a=="vote2" then d[key.."v"]=a=="vote1" and 1 or 2
        elseif a=="say1" or a=="say2" then d[key]=a=="say1" and 1 or 2
        elseif a=="undo" then d[key]=nil
        elseif a=="keep" then d["wwSaved"..i]=not d["wwSaved"..i]
        elseif a=="clip" and d.file1~="wire"..i..".txt" then
            c.download("wire"..i..".txt",v.title.."\n"..v.writer.."\n\n"..table.concat(v.body,"\n\n")..
                (i==1 and "\n\nClassified ad. Lost six rings, tag BINGO." or ""))
            c.notice("Worcester Wire","Saved to Files. "..v.short,"wire/"..i)
        end
    end
end
return Wire

