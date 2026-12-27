-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/OddVideo.lua
--  Description: Local short-video catalogue, channels and local video player for SlopTube.
-- =====================================================================================================================

local Video={}
local function box(style,body) return '<div class="'..style..'">'..body..'</div>' end
local function go(c,path,label,style) return c.link("go:sloptube/"..path,label,style or "svnav") end
local function tile(c,path,style,body)
    return '<div class="'..style..'" '..c.attr("go:sloptube/"..path)..'>'..body..'</div>'
end

-- Original IDs remain addressable from Gander, the staff portal and other local sites.
local cuts={
    {"leak","Someone left the Divine Lottery running","BingoDave",7,"14K","Leaks",
        "I wanted the meat raffle results. Got this through my baby monitor. The baby is 31 and lives in Redditch.",
        "That is not the British Legion. We have a suspended ceiling.",
        "divine/staff","Dispatch log • Watch the final two seconds before Legal pulls it.",
        "Audit copy   /   DO NOT DISTRIBUTE","DISPATCH WORD   /   TURNIP"},
    {"train","The 23.06 was ON TIME. Dad cried.","ForegateFan94",3,"78","Travel",
        "Sorry about the shaking. Mum's on the platform. She went to meet my brother last Easter.",
        "The 23.06 was cancelled. This is Tuesday's 17.42.",
        "wire/23","Read the paper's investigation into punctuality.",
        "Worcester Foregate Street   /   23.06","CORRECTION   /   Tuesday's 17.42"},
    {"drive","We ordered a burger from the sky","DashcamDaz",2,"2.3K","Local",
        "They put the bright thing in bay two. It's been there since Thursday. Every so often they take it a straw.",
        "That's my bloody order. Two fries and an apparition. I've kept the receipt.",
        "mealdealers","Use code DAZ to add £2 to my order.",
        "Blackpole    /    dashcam 04","Please park up. Waiting on the wings."},
    {"office","I found my boss's boss's boss","BingoDave",7,"706","Leaks",
        "Got lost on my way back from the gents. HR have asked me to surrender my lanyard and my mortal form.",
        "He's been in that meeting since Leviticus.",
        "divine/jobs","Fancy a job upstairs? Literally anyone can apply.",
        "Floor 7   /   Executive washrooms","Sorry. Wrong omnipotent being."},
    {"flight","Six balls. One gate. Absolute scenes.","BingoDave",7,"9K","Leaks",
        "Sorry about the big letters. They were there in real life as well.",
        "This is why my council tax went up.",
        "wire/1","Look where the little blue bastard ended up.",
        "Departures   /   Wr1 via the firmament","Stand clear of the closing gates."},
    {"quay","I bought a house for £400. It moves.","CanalSal",12,"8.9K","Travel",
        "Two bedrooms at low tide. One bathroom wherever you fancy. No onward chain because we cut it.",
        "You have stolen a boat. I've rung somebody.",
        "rightmoan","Other properties with limited ground clearance.",
        "Diglis Basin    /    first viewing","The surveyor has fallen in."},
    {"loophole","One weird trick to get infinite wishes","VHS_Viv",14,"902","Leaks",
        "Recorded over my wedding to get this. The man I married is in both videos, which has raised questions.",
        "Could I wish for my car back? Do I need the log book?",
        "plenty/p1","See my personal ad. Please be legally alive.",
        "Rewind to Article I","Read the bit he's underlined."},
    {"local","Pub crawl speedrun • no pints any%","KevWR1",4,"41K","Local",
        "Told the missus it was a quick one. Took the drone to get a receipt. Footage rejected by the missus.",
        "You went past my local. I was waving a fucking chair.",
        "plenty/p2","Recently single. Not accepting feedback.",
        "City centre    /    £0 spent","I've been barred from the pavement."},
    {"balcony","My landlord just increased the rent mid-air","LettingLou",15,"7.1K","Local",
        "Another £180 a month for a river view. To see the river, remove this building and the one opposite.",
        "Those are my curtains. I found them on your inventory as an optional extra.",
        "rightmoan","See what £1,200 gets you in town.",
        "Third floor   /   available now","£40 holding deposit per wing."}
}
local P=require("ShopPrint")
local hit=P.hit
local function add(v) cuts[#cuts+1]=v end
add({"bridge","Egon's CyberBus vs a 164-year-old bridge","BridgeTok",5,"2.4M","Local",
    "The first interview with the only participant who hasn't been advised by a solicitor to shut up. Filmed after they peeled the bus off.",
    "We sent a replacement bus. Same height. Don't ask.","chatter/1","Read Egon's original launch post",
    "EXCLUSIVE   /   Foregate Bridge breaks its silence","BRIDGE   /   I was here first."})
add({"meal","I ordered a £1,000 burger at Blackpole","DashcamDaz",2,"881K","Food",
    "The burger was £4. The rest was surge pricing because the driver was already in the building.",
    "If you call that a tax write-off one more time I'm ringing your mum.","mealdealers","Recreate my financial mistake",
    "BLACKPOLE   /   £1,000 challenge","They forgot the fucking dip."})
add({"mooring","Worcester's most affordable canal view","LettingLou",15,"18K","Local",
    "Stunning waterfront property. Couples welcome provided one of you can tread water.",
    "You sold my mooring while I was at the dentist.","rightmoan","Find another red flag",
    "NEW IN   /   Waterfront living","The bench is a separate tenancy."})
local order={10,1,11,6,2,3,4,5,7,9,8,12}
local ids,thumb,channels={},{},{}
for i,v in ipairs(cuts) do
    ids[v[1]]=i
    channels[v[3]]=channels[v[3]] or i
end
for n,i in ipairs(order) do if n<=9 then thumb[i]=n end end
local function rect(c,key,x,y,w,h,style,png)
    local src=c.img(key)
    if not png then src=src:gsub("%.png$", ".jpg") end
    return '<img class="'..style..'" src="'..src..'" rect="'..x..' '..y..' '..w..' '..h..'"/>'
end
local function ico(c,i,style)
    return rect(c,"st-glyph",i%5*96,i//5*96,96,96,style or "stGlyph",true)
end
local function cover(c,i)
    local n=thumb[i]
    if n then return rect(c,"st-feed",(n-1)%3*480+4,(n-1)//3*270+4,472,262,"stPhoto") end
    if i==12 then return c.photo("house","stPhoto") end
    return rect(c,"slop-posters",(i-1)%3*320+1,(i-1)//3*180+1,318,178,"stPhoto")
end
local function row(s) return box("stRow",s) end
local function meta(s) return box("stMeta",s) end
local function title(s) return box("stTitle",s) end
local function link(c,p,label,style) return go(c,p,label,style or "stLink") end
local function length(i) return i>=11 and 6 or 8 end
local function clock(t) return string.format("%d:%02d",t//60,math.floor(t)%60) end
local function avatar(c,i)
    return c.portrait(cuts[i][4],"stAvatar")
end
local function header(c)
    local left=tile(c,"menu","stTouch",ico(c,5))..tile(c,"home","stBrand",ico(c,0,"stLogo")..box("stWord","SlopTube"))
    if c.mobile then
        return box("stHead",left..tile(c,"alerts","stTouch",ico(c,3))..tile(c,"search","stTouch",ico(c,2)))
    end
    return box("stHead",left..tile(c,"search","stSearch",box("stGrow","Search")..box("stLens",ico(c,2)))..
        link(c,"premium","Try Premium","stChip")..tile(c,"alerts","stTouch",ico(c,3))..
        tile(c,"library","stTouch",c.portrait(11,"stAccount")))
end
local menu={{"home","Home",1},{"short/drive","SlopShorts",11},{"following","Subscriptions",4},{"history","History",7},
    {"later","Watch later",12},{"liked","Liked videos",9},{"premium","Premium",0}}
local function nav(c)
    local out={}
    for j,t in ipairs(menu) do
        if j==4 then out[#out+1]=box("stRule","") end
        out[#out+1]=tile(c,t[1],c.page==t[1] and "stNav stCurrent" or "stNav",ico(c,t[3])..box("stGrow",t[2]))
    end
    out[#out+1]=box("stRule","")..title("Channels")
    for _,i in ipairs({1,10,3,6,8,9,2,7}) do
        out[#out+1]=tile(c,"by/"..cuts[i][1],"stNav",avatar(c,i)..box("stGrow",cuts[i][3]))
    end
    return table.concat(out)
end
local function bottom(c)
    local out={}
    for j,t in ipairs({{"home","Home",1},{"short/drive","Shorts",11},{"following","Subs",4},{"library","You",7}}) do
        out[j]=tile(c,t[1],"stMiniTab",ico(c,t[3])..box("stLabel",t[2]))
    end
    return box("stDock",table.concat(out))
end
local function card(c,i,compact)
    local v=cuts[i]
    local t=c.data["stTime"..v[1]] or 0
    local mark=t>0 and '<div class="stSeen" style="width:'..math.min(100,math.floor(t/length(i)*100))..'%;"></div>' or ""
    local thumbbox=tile(c,v[1],"stPic",cover(c,i)..box("stTime",clock(length(i)))..mark)
    local text=link(c,v[1],v[2],"stName")..link(c,"by/"..v[1],v[3],"stBy")..
        meta(v[5].." views   /   "..((i*7)%23+1).."h ago")
    if compact then return box("stNext",thumbbox..box("stGrow",text)) end
    return box("stCard",thumbbox..box("stUnder",tile(c,"by/"..v[1],"stWho",avatar(c,i))..box("stGrow",text)..
        tile(c,"details/"..v[1],"stDots",ico(c,6,"stTiny"))))
end
local function listing(c,list)
    if #list==0 then return box("stPad",title("Nothing here yet")..meta("Your algorithm has gone outside for a fag.")..link(c,"home","Back to home")) end
    local rows,line={},""
    for j,i in ipairs(list) do
        line=line..card(c,i,false)
        if c.mobile or j%3==0 or j==#list then rows[#rows+1]=box("stLine",line) line="" end
    end
    return table.concat(rows)
end
local function filters(c)
    local out={}
    for j,label in ipairs({"All","Local","Leaks","Travel","Food","SlopShorts","Watch later"}) do
        local path=({[1]="home",[6]="short/flight",[7]="later"})[j] or label:lower()
        out[j]=link(c,path,label,path==c.page and "stChip stSelected" or "stChip")
        if c.mobile and j==5 then break end
    end
    return box("stFilters",table.concat(out))
end
local function channel(c,i)
    local v=cuts[i]
    return box("stChannel",tile(c,"by/"..v[1],"stWho",avatar(c,i))..box("stGrow",link(c,"by/"..v[1],v[3],"stName")..
        meta((i*9+4).."K subscribers"))..c.link("sub",c.data["ssub_"..v[1]] and "Subscribed" or "Subscribe","stPill stSelected"))
end
local function search(c)
    local q=c.temp.stQuery or ""
    local keys=""
    for _,letters in ipairs({"qwertyuiop","asdfghjkl","zxcvbnm"}) do
        local line=""
        for l in letters:gmatch(".") do line=line..c.link("stkey_"..l,l:upper(),"stKey") end
        keys=keys..row(line)
    end
    return box("stPad",title(q.."|")..keys..row(c.link("stclear","Clear","stKey")..c.link("stspace","Space","stKey")..c.link("stdel","Delete","stKey")))
end
local function browse(c)
    local p=c.page
    if p=="menu" then return box("stPad",nav(c)) end
    local main=""
    local account=ids[p:match("^by/(%a+)$")]
    if account then main=box("stPad",title(cuts[account][3])..channel(c,channels[cuts[account][3]]))
    elseif p=="search" then main=search(c)
    elseif p=="premium" then
        return box("stPad",title("SlopTube Premium")..box("stHeadline","Pay us to stop doing the thing we do to you.")..
            box("stBlurb","Enjoy the same content without our ads. Creators will still spend half the video discussing a mattress.")..
            c.link("trial",c.data.stTrial and "Cancel free preview" or "Try ad-free viewing","stPill stSelected")..
            meta("Free in this book. We haven't worked out which of your parents pays for this.")..link(c,"home","Back to SlopTube"))
    elseif p=="alerts" then
        return box("stPad",title("Notifications")..link(c,"bridge","BridgeTok uploaded a statement from the bridge.")..
            link(c,"leak","BingoDave has appealed his ban from Heaven.")..link(c,"meal","DashcamDaz would like you to pay for his lunch."))
    else
        local labels={history="Watch history",later="Watch later",liked="Liked videos",following="Subscriptions",library="Your library"}
        main=labels[p] and box("stPad",title(labels[p])) or filters(c)
        if p=="library" then main=main..row(link(c,"history","History","stChip")..link(c,"later","Watch later","stChip")..link(c,"liked","Liked videos","stChip")) end
    end
    local list={}
    for _,i in ipairs(order) do
        local v=cuts[i]
        if p=="home" or p==v[6]:lower() or account and v[3]==cuts[account][3] or
            p=="search" and (v[2].." "..v[3].." "..v[6].." "..v[7]):lower():find(c.temp.stQuery or "",1,true) or
            p=="liked" and c.data["slike_"..v[1]] or p=="later" and c.data["slater_"..v[1]] or
            p=="following" and c.data["ssub_"..v[1]] or (p=="library" or p=="history") and c.data["stSeen"..v[1]] then list[#list+1]=i end
    end
    if p=="history" or p=="library" then table.sort(list,function(a,b) return c.data["stSeen"..cuts[a][1]]>c.data["stSeen"..cuts[b][1]] end) end
    if p=="history" and #list>0 then main=main..c.link("clearHistory","Clear history","stLink") end
    main=main..listing(c,list)
    if p=="home" then main=main..meta("Sponsored   /   Your chips have accepted all cookies.")..c.ad("chip","stSponsor") end
    if c.mobile then
        if not c.service then c.dock=bottom(c) end
        return main
    end
    return box("stLayout",box("stSide",nav(c))..box("stFeed",main))
end
local function selected(p) return ids[p] or ids[p:match("^%a+/(%a+)$")] end
local function state(c,i)
    local name=(c.page:match("^short/") and "reel_" or "film_")..cuts[i][1]
    if not c.temp[name] then
        local prior=c.data["stTime"..cuts[i][1]] or 0
        c.temp[name]={t=prior>=length(i) and 0 or prior,playing=false,ready=false}
    end
    return c.temp[name]
end
local function nextFilm(i)
    for j,n in ipairs(order) do if n==i then return order[j%#order+1] end end
end
local function start(c,f,i)
    if f.ended then f.t,f.ended=0,false end
    if not f.started then
        f.started=true
        local d=c.data
        d.stSeq=(d.stSeq or 0)+1
        d["stSeen"..cuts[i][1]]=d.stSeq
        if not c.page:match("^short/") and not d.stTrial and d.stSeq%3==1 and f.t==0 then
            f.ad=i==11 and 12 or 11
            f.ready=false
        end
    end
    f.playing=true
end
local function endAd(f)
    f.ad,f.t,f.ready,f.failed=nil,0,false,false
end
function Video.swipe(c,dy)
    local i=selected(c.page)
    if not i or not c.page:match("^short/") then return false end
    for j,n in ipairs(order) do
        if n==i then
            local dest=order[(j-1+(dy>0 and 1 or -1))%#order+1]
            return "sloptube/short/"..cuts[dest][1]
        end
    end
end
function Video.tick(c,dt)
    local i=selected(c.page)
    if not i or c.page:match("^by/") or c.page:match("^details/") then return false end
    local f=state(c,i)
    if not f.started and not f.failed and c.page:match("^short/") then
        f.t=0
        start(c,f,i)
        return true
    end
    if not f.started then return false end
    local k=f.ad or i
    local v=cuts[k]
    local file=f.ad and (k==11 and "dinner" or "rent") or (k==12 and "home" or v[1])
    local duration=rm.screen.video("Films/"..file..".avi",f.t,f.playing,(c.data.stVolume or 75)/100)
    if duration<0 then
        if f.ad then endAd(f) return true end
        f.failed,f.playing,f.started=true,false,false
        return true
    end
    local ready=duration>0
    local dirty=ready~=f.ready
    f.ready=ready
    if ready and f.playing then
        local t=f.t
        f.t=math.min(duration,f.t+dt)
        if math.floor(f.t)~=math.floor(t) then
            dirty=true
            if not f.ad then c.data["stTime"..v[1]]=math.floor(f.t) end
        end
        if f.t>=duration then
            if f.ad then endAd(f)
            elseif c.page:match("^short/") then f.t=0
            else
                f.playing,f.ended=false,true
                if c.data.stAuto then
                    local j=nextFilm(i)
                    c.go("sloptube/"..cuts[j][1])
                    start(c,state(c,j),j)
                end
            end
            dirty=true
        end
    end
    return dirty
end
local function screen(c,i)
    local f=state(c,i)
    local k=f.ad or i
    local v=cuts[k]
    local portrait=c.mobile and c.page:match("^short/")
    local crop=portrait and ' rect="90 0 140 180"' or ''
    local movie=not c.behind and f.ready and '<img src="player.video" class="stPhoto"'..crop..'/>' or (portrait and box("stBlank","") or cover(c,k))
    local overlay=""
    if f.failed then overlay=box("stOverlay","Clip unavailable")
    elseif f.started and not f.ready then overlay=box("stOverlay","Loading...")
    elseif not f.playing then overlay=box("stPlay",ico(c,16))
    end
    if f.ad then
        local tag=k==11 and "MealDealers   /   A meal. In this economy." or "Rightmoan   /   Buy the view. Rent the floor."
        overlay=overlay..box("stAd",tag)
    elseif f.started and not c.data.stNoCC then
        overlay=overlay..box("stCaption",c.esc(f.t>=length(k)-2 and v[12] or v[11]))
    end
    local view=hit(c,"play","stPlayer",movie..overlay)
    local bar='<div class="stTrack"><div class="stProgress" style="width:'..math.floor(100*f.t/length(k))..'%;"></div></div>'
    if portrait then return view..bar end
    local ctrl=hit(c,"play","stTouch",ico(c,f.playing and 17 or 16))
    if not f.ad then
        ctrl=ctrl..c.link("rew","-2","stCtl")..c.link("ff","+2","stCtl")
    end
    ctrl=ctrl..box("stClock",clock(f.t).." / "..clock(length(k)))
    if f.ad then
        ctrl=ctrl..(f.t>=2 and c.link("skip","Skip ad","stChip stSelected") or meta("Skip in "..(2-math.floor(f.t))))
    else
        ctrl=ctrl..c.link("volume",(c.data.stVolume or 75).."%","stCtl")..c.link("cc","CC",c.data.stNoCC and "stCtl" or "stCtl stActive")..
            tile(c,full and v[1] or "full/"..v[1],"stTouch",ico(c,13))
    end
    return view..bar..box("stControls",ctrl)
end
local function tools(c,i)
    local v=cuts[i]
    local id,d=v[1],c.data
    local function btn(a,label,on) return c.link(a,label,on and "stPill stSelected" or "stPill") end
    return box("stTools",btn("like",d["slike_"..id] and "Liked" or "Like",d["slike_"..id])..
        btn("dislike",d["stDis_"..id] and "Disliked" or "Dislike",d["stDis_"..id])..
        btn("later",d["slater_"..id] and "Saved" or "Save",d["slater_"..id])..
        btn("auto",d.stAuto and "Auto on" or "Auto off",d.stAuto))
end
local function conversation(c,i)
    local v=cuts[i]
    local say=c.data["sreply_"..v[1]]
    local out=title("Comments")..box("stName","@Barry63")..box("stBlurb",v[8])
    if say then
        out=out..box("stName",say==1 and "You   /   Source?" or "You   /   Absolute bollocks.")..
            box("stBlurb",say==1 and "Barry   /   Me. I was there in spirit and part of me still is." or
            "Barry   /   Do you mind showing a bit of respect? I'm on my son's work account.")..c.link("remove","Delete reply","stLink")
    else out=out..row(c.link("source","Source?","stPill")..c.link("rubbish","Absolute bollocks.","stPill")) end
    if i==10 then out=out..title("@lowbridge")..box("stBlurb","Absolutely sick of seeing people analyse my clearance. My kids watch this channel.")..
        title("@egon")..box("stBlurb","This footage has been taken out of context and so has the top deck.") end
    return out
end
local function watch(c,i)
    local v=cuts[i]
    local full=c.page:match("^full/")
    local short=c.page:match("^short/")
    local player=screen(c,i)
    if full then
        return box("stFull",player..link(c,v[1],"Exit full screen","stLink"))
    end
    if short then
        local pos=1
        for j,n in ipairs(order) do if n==i then pos=j end end
        if c.mobile then
            local previous="short/"..cuts[order[(pos-2)%#order+1]][1]
            local rail=box("stReelNav",row(link(c,"home","SlopShorts","stHeadline")..link(c,previous,"Previous","stChip")..
                link(c,"short/"..cuts[nextFilm(i)][1],"Next","stChip")))
            local actions=row(tile(c,"by/"..v[1],"stWho",avatar(c,i))..link(c,v[1],"@"..v[3],"stHeadline")..
                c.link("like",c.data["slike_"..v[1]] and "Liked" or "Like","stPill")..link(c,v[1],"Watch","stChip"))
            return box("stReel",player..rail..box("stReelInfo",actions..link(c,v[1],v[2],"stName")))
        end
        return box("stShort",row(link(c,"home","SlopShorts","stHeadline")..link(c,"short/"..cuts[order[(pos-2)%#order+1]][1],"Previous","stChip")..
            link(c,"short/"..cuts[nextFilm(i)][1],"Next","stChip"))..player..title(v[2])..channel(c,i)..tools(c,i)..link(c,v[1],"Watch with comments"))
    end
    local about=box("stDesc",box("stName",v[5].." views")..box("stBlurb",v[7])..c.link("go:"..v[9],v[10],"stLink"))
    local lhs=player..box("stPad",title(v[2])..channel(c,i)..tools(c,i)..about..conversation(c,i))
    local more=title("Up next")
    local n=i
    for j=1,#order-1 do n=nextFilm(n) more=more..card(c,n,true) end
    return box("stWatch",box("stMain",lhs)..box("stAside",more))
end
function Video.draw(c)
    local i=selected(c.page)
    local body
    if c.page:match("^details/") and i then body=box("stPad",title(cuts[i][2])..channel(c,i)..tools(c,i)..link(c,cuts[i][1],"Watch video"))
    elseif i and not c.page:match("^by/") then body=watch(c,i)
    else body=browse(c) end
    local full=i and c.page:match("^full/")
    return box("sv",((full or (c.mobile and i and c.page:match("^short/"))) and "" or header(c))..body)
end
function Video.act(c,a)
    local i=selected(c.page)
    local d=c.data
    if a=="trial" then d.stTrial=not d.stTrial
    elseif a=="clearHistory" then
        for _,v in ipairs(cuts) do d["stSeen"..v[1]],d["stTime"..v[1]]=nil,nil end
    elseif c.page=="search" then
        local t=c.temp
        local q=t.stQuery or ""
        local letter=a:match("^stkey_([a-z])$")
        if a=="stdel" then t.stQuery=q:sub(1,-2)
        elseif a=="stclear" then t.stQuery=""
        elseif #q<17 and (letter or a=="stspace") then t.stQuery=q..(letter or " ") end
    elseif i then
        local v=cuts[i]
        local id=v[1]
        local f=state(c,i)
        if a=="play" then
            if f.playing then f.playing=false else f.failed=false start(c,f,i) end
        elseif a=="skip" and f.ad and f.t>=2 then endAd(f)
        elseif (a=="rew" or a=="ff") and not f.ad then
            if not f.started then f.started=true d.stSeq=(d.stSeq or 0)+1 d["stSeen"..id]=d.stSeq end
            f.t=math.min(length(i),math.max(0,f.t+(a=="ff" and 2 or -2)))
            f.ended=f.t==length(i)
            if f.ended then f.playing=false end
            if f.started then d["stTime"..id]=math.floor(f.t) end
        elseif a=="volume" then d.stVolume=((d.stVolume or 75)+25)%125
        elseif a=="cc" then d.stNoCC=not d.stNoCC
        elseif a=="auto" then d.stAuto=not d.stAuto
        elseif a=="later" then d["slater_"..id]=not d["slater_"..id]
        elseif a=="like" then d["slike_"..id]=not d["slike_"..id] d["stDis_"..id]=nil
        elseif a=="dislike" then d["stDis_"..id]=not d["stDis_"..id] d["slike_"..id]=nil
        elseif a=="source" then d["sreply_"..id]=1
        elseif a=="rubbish" then d["sreply_"..id]=2
        elseif a=="remove" then d["sreply_"..id]=nil
        elseif a=="sub" then
            local on=not d["ssub_"..id]
            for _,item in ipairs(cuts) do if item[3]==v[3] then d["ssub_"..item[1]]=on end end
            if on then c.notice("SlopTube","Following "..v[3]..". We'll keep showing you their old stuff.","sloptube/"..id) end
        end
    end
end
function Video.index(addToSearch)
    for _,v in ipairs(cuts) do addToSearch("sloptube/"..v[1],v[2],v[3].."  /  "..v[6],v[7]) end
end
return Video
