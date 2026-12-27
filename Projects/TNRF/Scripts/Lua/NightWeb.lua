-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/NightWeb.lua
--  Description: Gander local navigation, shared accounts and independent desktop and pocket sessions.
-- =====================================================================================================================

local Press=require("NetPress")
local Wire=require("Wire")
local Shop=require("NetShop")
local Odd=require("NetOdd")
local Book=require("WebBook")
local html=require("DeskView").html
local Accounts=require("NetAccounts")
local Media=require("NetMedia")
local Debt=require("DebtSite")
local Ledger=require("DebtLedger")
local Web={}
local sites={
    {"wire","Worcester Wire","W","aa2336","News from the Severn, sky and comments section.","city weather local angel glow lottery barry bingo severn light cathedral wings orb classifieds weather newspaper sport traffic",Wire},
    {"rightmoan","Rightmoan","R","006f62","Find somewhere to keep your stuff and cry.","property letting house homes rent flat apartment mortgage",Shop},
    {"crumbs","Crumbs Club","C","a34a1d","One stamp closer to a microscopic lunch.","biscuit food reward points",Shop},
    {"chatter","Y","Y","17191e","Y, formerly Chatter. Egon Musk owns the town square.","social news cyberbus egon musk premium bridge parody",Press},
    {"sloptube","SlopTube","S","cd183c","Short films. Long apologies.","video watch heaven leak train clip lottery",Odd},
    {"mealdealers","MealDealers","M","f56629","Hot food. Cold chips. Live tracking.","order delivery takeaway chicken burger restaurant darren food",Shop},
    {"bank","Mild Panic","£","004b50","Check your balance before it checks you.","cash account statement card money frozen bank banking",Accounts},
    {"parcel","ParcelForceful","P","6e3195","Your parcel is in a safe place. Good luck.","tracking delivery order food darren package",Accounts},
    {"onlyvans","OnlyVans","V","1672ac","Used. Local. Full service history.","car vehicles market van sale motors",Shop},
    {"linkedout","LinkedOut","in","175c90","Networking for people who clap on calls.","work jobs recruitment boss office ceo career",Press},
    {"mumsthreat","MumsThreat","m","94468f","Ask a perfectly reasonable question. Regret it.","parent advice forum barry debbie mum",Press},
    {"offended","The Daily Offended","!","171315","What you’re furious about today.","newspaper politics tabloid celebrity outrage news",Press},
    {"plenty","Plenty of Piss","P","c3426c","Singles in your area. Mostly your area.","romance love dating swipe singles profile",Odd},
    {"discredit","Universal Discredit","U","28282e","A public service. Unless you need it.","benefits council claim government money job tax",Odd},
    {"divine","Divine Intervention Ltd","D","564481","Heaven. Proudly serving the deceased since day one.","god angel lottery wings miracle heavenly staff guardian job wish admin orb",Odd},
    {"gander","Gander","g","1242aa","Local search","internet"},
    {"debt365","Debt365","D","005946","Sports, slots and live casino. Proud sponsor of the week before payday.","crazywheel debt 365 game show betting wheel casino studio bonus spin sports football slots odds",Debt}
}
local Search=require("NightSearch")
local directory=Search.build(sites)
local byId={}
for _,site in ipairs(sites) do byId[site[1]]=site end
local function esc(s)
    return (tostring(s):gsub("&","&amp;"):gsub("<","&lt;"):gsub(">","&gt;"):gsub('"',"&quot;"))
end
local function tab(url) return {log={url},idx=1,temp={}} end
function Web.init(p,s,mobile)
    p.net,p.mobile=s.net,mobile
    p.tabs,p.tab={tab("gander"),tab("rightmoan"),tab("wire")},1
    p.webLinks,p.webFocus={},0
end
local function now(p)
    local t=p.tabs[p.tab]
    local url=t.log[t.idx]
    local id,page=url:match("^([%w]+)/*(.*)$")
    return byId[id] or byId.gander,page~="" and page or "home",url,t
end
local function reset(p)
    p.webFocus,p.top,p.typing,p.webLinks,p.overview=0,true,nil,{},false
end
function Web.readMail(p)
    if p.net.data.readMail~=p.net.data.mailSeq then
        p.net.data.readMail=p.net.data.mailSeq
        Book.commit(p.net)
    end
end
function Web.go(p,url)
    if type(url)=="number" then url=sites[url][1] end
    if url=="gander/mail" then Web.readMail(p) end
    if not url or not byId[url:match("^([%w]+)")] then return end
    if p.service==url then url=url.."/home" end
    if p.service and url:match("^([%w]+)")~=p.service then
        p.external=url
        return
    end
    local t=p.tabs[p.tab]
    if url~=t.log[t.idx] then
        for i=#t.log,t.idx+1,-1 do t.log[i]=nil end
        t.log[#t.log+1]=url
        if #t.log>32 then table.remove(t.log,1) end
        t.idx=#t.log
    end
    reset(p)
end
-- Keep a browsing session intact when another app supplies a link. At the
-- five-tab limit the current tab's Back history still retains its last page.
function Web.openLink(p,url)
    if not byId[url:match("^%w+")] then return end
    for i,t in ipairs(p.tabs) do
        if t.log[t.idx]==url then
            p.tab=i
            Web.go(p,url)
            return
        end
    end
    if #p.tabs<5 then
        p.tab=#p.tabs+1
        p.tabs[p.tab]=tab(url)
    end
    Web.go(p,url)
end

local function context(p,draw)
    local site,page,url,t=now(p)
    local d=p.net.data
    local c={data=d,service=p.service,behind=p.behind,mobile=p.mobile,temp=t.temp,page=page,site=site[1],esc=esc}
    if site[7]==Debt then c.earlier=Ledger.earlier(p.net) end
    if site[7]==Debt and not p.mobile and p.windows and not p.service then
        c.debtError=p.debtError
        c.channel=p.debtShow
        if p.debtShow and p.debtShow.tab==t then
            c.show=p.debtShow
            c.closeShow=function() c.show.leave=true end
        end
        c.openShow=function()
            -- The button becomes visible as soon as the text arrives.
            if (not t.load or t.load.stage>1) and not p.typing and not p.overview then
                p.debtError,p.debtRequest=nil,t
            end
        end
    end
    c.go=function(link) Web.go(p,link) end
    c.reveal=function(id) p.reveal=id end
    c.money=function(n) return (n<0 and "-£" or "£")..string.format("%.2f",math.abs(n)/100) end
    c.img=function(key) return (c.mobile and "../Desktop/" or "").."art/"..key..".png" end
    c.notice=function(from,body,link) Book.notice(p.net,from,body,link or url) end
    c.download=function(name,body)
        if d.file1~=name then
            d.file3,d.note3,d.file2,d.note2=d.file2,d.note2,d.file1,d.note1
        end
        d.file1,d.note1=name,body
    end
    if draw then
        p.webLinks={}
        c.attr=function(action)
            local i=#p.webLinks+1
            p.webLinks[i]=action
            return 'data-action="'..(c.mobile and "" or (p.owner or 2)..":")..'web:'..esc(action)..'"'..
                (not p.behind and p.webFocus==i and ' id="netpick"' or "")
        end
        c.link=function(action,label,class)
            local attrs=c.attr(action)
            return '<div class="'..(class or "")..(p.webFocus==#p.webLinks and " netpick" or "")..'" '..attrs..'>'..esc(label)..'</div>'
        end
    end
    if draw then Media.attach(c) end
    return c,site[7]
end

local function logo(c,url)
    if url:match("^%w+")=="debt365" then return Debt.icon(c) end
    if url=="chatter" then return '<img class="glogo" src="'..c.img("y-people"):gsub("%.png$", ".jpg")..'" rect="259 515 250 250"/>' end
    return c.photo(url:match("^%w+"),"glogo")
end
local function address(url)
    return (url:gsub("^([%w]+)","%1.local"))
end
local function strip(c,action,title,desc,icon)
    return '<div class="gresult" '..c.attr(action)..'>'..(icon or "")..'<div class="grescopy"><div class="gtitle">'..
        esc(title)..'</div><div class="gdesc">'..esc(desc)..'</div></div></div>'
end
local function results(c,out,query,instant)
    Search.find(directory,query,instant and 4 or 60,function(url,title,summary)
        local host=byId[url:match("^%w+")][2]
        local desc=instant and address(url) or (url:find("/") and host.."   /   "..summary or summary)
        out[#out+1]=strip(c,"go:"..url,title,desc,logo(c,url))
    end)
end
local function portal(c,p)
    local out={}
    local page=p.overview and "tabs" or c.page
    local d=c.data
    local search=page:match("^find/(.*)$")
    local file=page:match("^file([123])$")
    if file then
        return '<div class="glist"><div class="gheading">'..esc(d["file"..file] or "Missing file")..'</div><div style="white-space:pre-wrap;">'..esc(d["note"..file] or "")..'</div></div>'
    end
    if page=="home" then
        local tiles={}
        for i=1,15 do
            local site=sites[i]
            tiles[i]='<div class="gtile" '..c.attr("go:"..site[1])..'>'..logo(c,site[1])..'<div>'..site[2]..'</div></div>'
        end
        local interest=p.net.interest
        local ad=interest=="mealdealers" and "bank" or interest=="rightmoan" and "parcel" or
            interest=="plenty" and "crumbs" or "dating"
        local function story(url,key,source,headline)
            return '<div class="gstory" '..c.attr("go:"..url)..'>'..c.photo(key,"gpic")..
                '<div class="gsource">'..source..'</div><div class="gline">'..headline..'</div></div>'
        end
        return html("gander",{tiles=Debt.feature(c)..table.concat(tiles),search=c.attr("search"),brand=c.photo("logo","gbrand"),
            localNews=c.attr("go:wire/weather"),lead=c.attr("go:wire/1"),
            mail=c.attr("go:gander/mail"),count=d.mailSeq or 0,books=c.attr("go:gander/stars"),past=c.attr("go:gander/history"),
            news=story("offended/1","kettle","The Daily Offended","Is YOUR kettle woke?")..
                story("sloptube/leak","clouds","SlopTube","The tape Heaven wanted back")..
                story("rightmoan/1","hall","Rightmoan","Room for rent between two flats"),
            sponsor=c.ad(ad,"gpaid")})
    elseif page=="mail" then
        for i=1,8 do
            if d["from"..i] then out[#out+1]=strip(c,"go:"..d["url"..i],d["from"..i],d["body"..i]) end
        end
        out[#out+1]=strip(c,"go:sloptube","Fin A   /   Taco Bell Advisory Group","Mate, someone’s put the sky on SlopTube.")
        out[#out+1]=strip(c,"go:chatter","Y   /   Policy update","You have been automatically opted in to Egon Musk.")
    elseif page=="stars" then
        for i=1,24 do
            local url=d["star"..i]
            if url then out[#out+1]=strip(c,"go:"..url,address(url),"Open saved page") end
        end
    elseif page=="history" then
        for k,t in ipairs(p.tabs) do
            for i=#t.log,1,-1 do
                if t.log[i]~="gander/history" then
                    out[#out+1]=strip(c,"go:"..t.log[i],address(t.log[i]),"Tab "..k)
                end
            end
        end
    elseif page=="tabs" then
        for i,t in ipairs(p.tabs) do
            local url=t.log[t.idx]
            out[#out+1]=strip(c,"tab"..i,"Tab "..i,address(url))
        end
        if #p.tabs<5 then out[#out+1]=c.link("new","New tab","gresbtn") end
        out[#out+1]=c.link("close","Close current tab","gresbtn")
    else
        results(c,out,search or "",false)
    end
    local title=({mail="Post   /   Notices",stars="Saved pages",history="Browser history",tabs="Open tabs"})[page] or "Results for “"..(search or "").."”"
    return '<div class="glist"><div class="gheading">'..esc(title)..'</div>'..
        (#out==0 and '<div class="gnothing">Nothing here. Try the lottery.</div>' or table.concat(out))..
        c.link("go:gander","Back to Gander","gresbtn")..'</div>'
end
local function star(d,url)
    for i=1,24 do if d["star"..i]==url then return i end end
end
local function query(p)
    local q=p.typing:lower():match("^%s*(.-)%s*$")
    local path=q:gsub("^www%.",""):gsub("^([%w]+)%.local","%1")
    local id=path:match("^([%w]+)/") or path
    if byId[id] and path:match("^[%w%/]+$") then Web.go(p,path)
    elseif q=="" then Web.go(p,"gander")
    else Web.go(p,"gander/find/"..q) end
end
local function input(p,a)
    local site,page,url,t=now(p)
    local d=p.net.data
    local k=tonumber(a:match("^tab(%d)$"))
    if a=="tabs" then
        local show=not p.overview
        reset(p)
        p.overview=show
    elseif a=="search" then reset(p) p.typing=""
    elseif a=="prev" and p.overview then reset(p)
    elseif a=="cancel" then reset(p)
    elseif a=="submit" and p.typing then query(p)
    elseif a=="erase" and p.typing then p.typing=p.typing:sub(1,-2)
    elseif p.typing and a:sub(1,4)=="key:" then p.typing=(p.typing..a:sub(5)):sub(1,42)
    elseif a=="prev" or a=="next" then
        t.idx=math.min(#t.log,math.max(1,t.idx+(a=="prev" and -1 or 1)))
        reset(p)
    elseif a=="new" then
        if #p.tabs<5 then p.tabs[#p.tabs+1]=tab("gander") p.tab=#p.tabs
        end
        reset(p)
    elseif a=="reload" and p.recentPages then
        p.recentPages[url]=nil
        for i,v in ipairs(p.pageQueue) do if v==url then table.remove(p.pageQueue,i) break end end
        t.destination=nil
        reset(p)
    elseif a=="close" or a:match("^drop%d$") then
        local slot=tonumber(a:sub(5)) or p.tab
        if not p.tabs[slot] then return end
        table.remove(p.tabs,slot)
        if slot<p.tab then p.tab=p.tab-1 end
        if #p.tabs==0 then p.tabs[1]=tab("gander") end
        p.tab=math.min(#p.tabs,p.tab)
        reset(p)
    elseif k and p.tabs[k] then p.tab=k reset(p)
    elseif a=="star" then
        local i=star(d,url)
        if i then d["star"..i]=nil else
            for j=24,2,-1 do d["star"..j]=d["star"..(j-1)] end
            d.star1=url
        end
    elseif a:sub(1,3)=="go:" then
        Web.go(p,a:sub(4))
    elseif a=="up" or a=="down" then p.delta=a=="up" and -376 or 376
    else
        local c,handler=context(p)
        if handler then handler.act(c,a) end
    end
    if p.tabs[p.tab].log[p.tabs[p.tab].idx]~=url and not p.typing then
        local current=now(p)
        if current[1]~="gander" then p.net.interest=current[1] end
    end
end
function Web.action(p,a)
    if p.typing and (a=="erase" or a:sub(1,4)=="key:") then p.webFocus,p.top=0,true end
    input(p,a)
    if not p.typing then Book.commit(p.net) end
    if p.webFocus>#p.webLinks then p.webFocus=0 end
end
-- A standalone service has its own single-entry tab stack. Its book is shared with
-- the browser. Links to other services are handed to the owning OS after dispatch.
local appRoutes={
    bank={{"Overview","home"},{"Cards","card"},{"Savings","pot"},{"Help","help"}},
    mealdealers={{"Discover","home"},{"Offers","deals"},{"Saved","saved"},{"Bag","bag"}},
    parcel={{"Parcels","home"},{"Track","track"},{"Driver","driver"},{"Help","help"}},
    chatter={{"Home","home"},{"Explore","explore"},{"Gronk","gronk"},{"Alerts","alerts"},{"Saved","saved"}},
    sloptube={{"Home","home"},{"Shorts","short/drive"},{"Subs","following"},{"You","library"}}
}
function Web.app(parent,site,owner)
    local view={net=parent.net,mobile=parent.mobile,service=site,owner=owner,top=true,
        tabs={tab(site.."/home")},tab=1,webLinks={},webFocus=0}
    return view
end

function Web.back(view)
    if view and view.service and view.tabs[1].idx>1 then
        view.tabs[1].idx=view.tabs[1].idx-1
        reset(view)
        return true
    end
    return false
end
local function appBody(p,body,ctrl,page,viewport)
    local tabs={}
    local row=appRoutes[p.service]
    if p.mobile then
        for i,v in ipairs(row) do
            local active=v[2]==page or (v[2]=="short/drive" and page:match("^short/"))
            tabs[i]=ctrl("go:"..p.service.."/"..v[2],v[1],active and "osDest osHere" or "osDest")
        end
    end
    local bar=p.mobile and '<div class="osRail">'..ctrl("appBack","‹","osPrev")..table.concat(tabs)..'</div>' or ""
    local class=p.mobile and "netmobile" or "netpc"
    return '<div class="gwindow '..class..' osService os'..p.service..'"><div class="osViewport" id="'..viewport..'">'..
        '<div class="netpage">'..body..'</div></div>'..bar..'</div>'
end

-- These are story timings. Page construction still uses local templates only.
-- Keep pending requests on their tabs and evict old URLs in insertion order.
local function beginVisit(p,url,t)
    if t.destination==url then return end
    t.destination,t.load=url,nil
    if p.recentPages[url] or url=="gander" or url:match("^gander/file") or
        url=="gander/stars" or url=="gander/history" or url=="gander/mail" then return end
    local host=url:match("^%w+")
    local duration=host=="gander" and .46 or host=="discredit" and 1.86 or host=="bank" and .92
        or p.visited[host] and .55 or .86+(#url%5)*.08
    local opening=p.windows[2].ready or p.clock
    t.load={start=opening,duration=duration,stage=1,host=host}
end

function Web.advance(p)
    local dirty=false
    for i,t in ipairs(p.tabs) do
        local load=t.load
        if load then
            local f=(p.clock-load.start)/load.duration
            local stage=f<.27 and 1 or f<.56 and 2 or f<1 and 3 or 4
            if stage~=load.stage then
                load.stage=stage
                if p.tab==i and p.windows[2].open and not p.windows[2].min then dirty=true end
                if stage==4 then
                    if not p.recentPages[t.destination] then
                        local cache=p.pageQueue
                        cache[#cache+1]=t.destination
                        p.recentPages[t.destination]=true
                        if #cache>48 then p.recentPages[table.remove(cache,1)]=nil end
                    end
                    p.visited[load.host]=true
                    t.load=nil
                end
            end
        end
    end
    return dirty
end

local shortNames={wire="The Wire",offended="Offended",discredit="Discredit",divine="Divine",parcel="Parcel..."}
local function desktopTabs(p,c)
    local tabs={}
    for i,v in ipairs(p.tabs) do
        local site=byId[v.log[v.idx]:match("^%w+")]
        local id=site[1]
        local icon=id=="gander" and '<img src="art/luma-web.png"/>' or logo(c,id)
        tabs[i]=html("browsertab",{id=i,active=p.tab==i and "gactive" or "",
            name=shortNames[id] or site[2],icon=icon,busy=v.load and "pending" or ""})
    end
    return table.concat(tabs)
end

function Web.draw(p,behind)
    p.behind=behind
    local site,_,url,t=now(p)
    local c,handler=context(p,true)
    local prefix=p.mobile and "" or (p.owner or 2)..":"
    local function ctrl(a,label,class)
        return '<div class="'..class..'" data-action="'..prefix..'web:'..a..'">'..esc(label)..'</div>'
    end
    -- Some sites specialise c.photo while rendering. Resolve tab artwork first.
    local strip=not p.mobile and not p.service and desktopTabs(p,c)
    local body
    if p.typing then
        local matches={}
        results(c,matches,p.typing,true)
        if #matches==0 then
            matches[1]='<div class="gdesc">No instant matches. Try a shorter search or enter a .local address.</div>'
        end
        local keys={}
        if not p.windows then
            for k in ("qwertyuiopasdfghjkl.zxcvbnm/1234567890"):gmatch(".") do keys[#keys+1]=ctrl("key:"..k,k,"gkey") end
        end
        body='<div class="glist ginstant"><div class="gheading">Search Worcester</div>'..table.concat(matches)..'</div>'
        if not p.windows then body=body..'<div class="gkeys">'..table.concat(keys)..ctrl("erase","Del","gkey gwide")..ctrl("key: ","Space","gkey gwide")..ctrl("submit","Go","gkey gwide")..'</div>' end
    else body=not p.overview and handler and handler.draw(c) or portal(c,p) end
    local viewport=behind and "sleepScroll"..(p.owner or 2) or "webscroll"
    if p.service then return appBody(p,body,ctrl,c.page,viewport) end
    if p.mobile then
        local search=ctrl(p.typing and "submit" or "search",p.typing and p.typing.."|" or address(url),"phoneURL")
        local toolbar=ctrl(p.typing and "cancel" or "prev","‹","phoneArrow")..ctrl("next","›","phoneArrow")..
            ctrl("go:gander/stars","Saved","phoneLink")..ctrl("tabs",#p.tabs,"phoneTabs")..
            '<div class="phoneLink" data-action="home">Done</div>'
        return '<div class="gwindow netmobile mobileBrowser'..(c.dock and " stWithDock" or "")..'">'..
            '<div class="phoneBar">'..ctrl("go:gander","⌂","phoneHome")..search..
            ctrl("star",star(p.net.data,url) and "Unsave" or "Save","phoneLink")..'</div>'..
            '<div id="'..viewport..'" class="gViewport"><div class="netpage">'..body..'</div></div>'..
            (c.dock or "")..'<div class="phoneToolbar">'..toolbar..'</div></div>'
    end
    if p.windows and not p.typing then beginVisit(p,url,t) end
    local stage=not p.typing and t.load and t.load.stage or 0
    local theatre=c.show and c.show.theatre and not (p.typing or p.overview)
    return html("browser",{stage=stage,strip=p.windows and "drag2" or "",
        loading=stage>0 and html("loading",{stage=stage,resolving=stage==1 and "resolving" or "hidden",host=site[1]}) or "",
        reload=p.windows and ctrl("reload","Reload","gnav gpost") or "",viewport=viewport,
        form=theatre and "netpc gBrowser dbTheatre" or "netpc gBrowser",dock=c.dock or "",tabs=strip,
        more=#p.tabs<5 and ctrl("new","+","gnav") or "",close=p.windows and "" or ctrl("close","×","gnav"),
        back=ctrl(p.typing and "cancel" or "prev",p.windows and "←" or "‹","gnav"),forward=ctrl("next",p.windows and "→" or "›","gnav"),
        home=ctrl("go:gander",p.windows and "⌂" or "g","gnav gmark"),address=ctrl(p.typing and "submit" or "search",
        p.typing and (p.typing.."|") or address(url),"gurl"),save=ctrl("star",star(p.net.data,url) and (p.windows and "Saved" or "Unsave") or "Save","gnav gpost"),
        mail=ctrl("go:gander/mail",p.net.failed and "Save failed" or "Post","gnav gpost"),
        switch=ctrl("tabs",p.windows and "≡" or #p.tabs,"gnav"),up=ctrl("up","Up","gnav"),down=ctrl("down","Down","gnav"),
        saved=ctrl("go:gander/stars","Saved","gnav"),page=body})
end
-- Dragging a tab moves its complete history, basket and playback position with it.
function Web.drag(p,u,x,scale)
    if not u.down then p.tabDrag=nil return false end
    if not u.mouseX then return false end
    if u.action and u.action:match("^2:web:tab%d$") then
        p.tabDrag=true
    elseif p.tabDrag then
        local target=math.max(1,math.min(#p.tabs,1+math.floor(((u.mouseX-x)/scale-12)/192)))
        if target~=p.tab then
            table.insert(p.tabs,target,table.remove(p.tabs,p.tab))
            p.tab=target
            return true
        end
    end
    return false
end

function Web.input(p,a,dx,dy,enter)
    if p.service and a=="web:appBack" then
        if not Web.back(p) then p.dismiss=true end
    elseif a:sub(1,4)=="web:" then Web.action(p,a:sub(5))
    elseif p.service and dx~=0 then
        local row=appRoutes[p.service]
        local _,page=now(p)
        local current=1
        for i,v in ipairs(row) do if page==v[2] then current=i end end
        Web.go(p,p.service.."/"..row[(current-1+dx)%#row+1][2])
    elseif dx~=0 then Web.action(p,"tab"..((p.tab-1+dx)%#p.tabs+1))
    elseif dy~=0 and #p.webLinks>0 then
        p.webFocus=(p.webFocus-1+dy)%#p.webLinks+1
        p.reveal="netpick"
    elseif enter then
        -- A broadcast control must have explicit focus before Enter or
        -- the controller can change the view or return to the lobby.
        if p.debtShow and p.debtShow.tab==p.tabs[p.tab] and p.webFocus==0 and not p.overview then return end
        Web.action(p,p.webLinks[math.max(1,p.webFocus)] or "go:gander")
    end
end
function Web.keys(p)
    local key=rm.input.wasKeyPressed
    if rm.input.isKeyDown("LeftCtrl") or rm.input.isKeyDown("RightCtrl") then
        for _,entry in ipairs({{"L","search"},{"R","reload"},{"T","new"},{"W","close"},{"D","star"},{"H","go:gander/history"}}) do
            if key(entry[1]) then Web.action(p,entry[2]) return true end
        end
    end
    if not p.typing then
        if key("End") or rm.input.wasGamepadPressed("LeftStick") then Web.go(p,"gander") return true end
        return false
    end
    if key("Enter") or rm.input.wasGamepadPressed("South") then
        Web.action(p,p.webLinks[p.webFocus] or "submit")
    elseif key("Backspace") then Web.action(p,"erase")
    elseif key("Home") or rm.input.wasGamepadPressed("East") then Web.action(p,"cancel")
    elseif key("Space") then Web.action(p,"key: ")
    elseif key("Up") or key("Down") or rm.input.wasGamepadPressed("DpadDown") or rm.input.wasGamepadPressed("DpadUp") then
        return false
    elseif key("Period") then Web.action(p,"key:.")
    elseif key("Minus") then Web.action(p,"key:-")
    elseif key("Slash") then Web.action(p,"key:/")
    else
        for k in ("abcdefghijklmnopqrstuvwxyz0123456789"):gmatch(".") do
            if key(tonumber(k) and "Num"..k or k) then Web.action(p,"key:"..k) return true end
        end
        return false
    end
    return true
end
-- Delay link activation on the handset until release so a swipe never buys anything.
function Web.gesture(p,u)
    if u.down and u.mouseY and u.mouseY>=(p.service and 54 or 106) and u.mouseY<744 and u.click then
        p.swipe={x=u.mouseX,y=u.mouseY,start=u.mouseY,action=u.action}
        u.action=nil
    elseif p.swipe then
        local g=p.swipe
        if u.down and u.mouseY then
            if math.abs(g.start-u.mouseY)>8 or math.abs(g.x-u.mouseX)>12 then g.action=nil end
            local site,page=now(p)
            if g.y~=u.mouseY and not (site[7] and site[7].swipe and page:match("^short/")) then p.delta=g.y-u.mouseY end
            g.y=u.mouseY
        else
            local site=now(p)
            local dest=not p.overview and not p.typing and math.abs(g.start-g.y)>60 and site[7] and site[7].swipe and
                site[7].swipe(context(p),g.start-g.y)
            if dest then
                p.delta=nil
                u.action="web:go:"..dest
            elseif u.mouseX and math.abs(u.mouseX-g.x)>95 and math.abs(g.start-g.y)<25 then
                u.action=u.mouseX>g.x and "web:prev" or "web:next"
            elseif not u.down and u.mouseX then u.action=g.action end
            p.swipe=nil
        end
    end
end
function Web.tick(p,dt,u)
    local _,wheel=rm.input.mouseWheel()
    local delta=p.delta or -wheel*100
    if rm.input.wasKeyPressed("PageUp") or rm.input.wasGamepadPressed("LeftShoulder") then delta=-385 end
    if rm.input.wasKeyPressed("PageDown") or rm.input.wasGamepadPressed("RightShoulder") then delta=385 end
    if p.top or delta~=0 or p.reveal then
        u.scroll(delta,p.top==true,p.reveal or "")
        p.delta,p.top,p.reveal=nil,nil,nil
    end
    local site=now(p)
    if not p.overview and not p.typing and site[7] and site[7].tick then return site[7].tick(context(p),dt) end
end
return Web
