-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/Chatter.lua
--  Description: Read-only public timeline with fictional accounts and local interactions.
-- =====================================================================================================================

local P=require("ShopPrint")
local Desk=require("PressDesk")
local box,hit=P.box,P.hit
local posts,authors=Desk.chatter,Desk.authors
local Y={}
local topics={
    {"#CyberBus","Transport","184K posts"},
    {"Step down Egon","Business","92K posts"},
    {"Worcester","Trending near you","3,842 posts"},
    {"Occupy Droitwich","Science","17K posts"}
}
local function url(p) return "go:chatter"..(p=="" and "" or "/"..p) end
local function link(c,p,text,style) return c.link(url(p),text,style or "yxBlue") end
local function row(content) return box("yxRow",content) end
local function title(s) return box("yxTitle",s) end
local function small(s) return box("yxSmall",s) end
local function img(c,path,x,y,w,h,style)
    return '<img class="'..style..'" src="'..path..'" rect="'..x..' '..y..' '..w..' '..h..'"/>'
end
local function ico(c,i,style)
    return img(c,c.img("y-glyph"),(i%5)*96,i//5*96,96,96,style or "yxIcon")
end
local function jpg(c,k) return (c.img("y-"..k):gsub("%.png$", ".jpg")) end
local function face(c,n,style)
    return img(c,jpg(c,"people"),(n-1)%3*256,(n-1)//3*256,256,256,style or "yxFace")
end
local function media(c,n,full,banner)
    if type(n)=="string" then return c.photo(n,"yxPhoto") end
    local x,y=(n-1)%2*768+5,(n-1)//2*512+4
    local offset=({c.mobile and 0 or 31,0,16,45})[n]
    return img(c,jpg(c,"news"),x,y+(banner and 38 or full and 0 or offset),758,banner and 222 or full and 502 or c.mobile and 452 or 360,"yxPhoto")
end
local function badge(c,id) return authors[id][4] and ico(c,8,"yxCheck") or "" end
local function account(c,id)
    return box("yxBold",authors[id][1])..badge(c,id)
end
local function head(c,id,age)
    return hit(c,url("profile"..id),"yxRow yxGrow",account(c,id)..small("@"..authors[id][2]..(age or "")))
end
local function follow(c,id)
    local yes=c.data["yFollow"..id]
    return c.link("follow_"..id,yes and "Following" or "Follow",yes and "yxButton yxOutline" or "yxButton")
end
local function person(c,id)
    local who=hit(c,url("profile"..id),"yxRow yxGrow",face(c,id,"yxMini")..
        box("yxGrow",row(account(c,id))..small("@"..authors[id][2])))
    return box("yxSpace",row(who..follow(c,id)))
end
local function nav(c)
    local out={}
    for i,v in ipairs({{"","Home",1},{"explore","Explore",2},{"alerts","Notifications",3},{"gronk","Gronk",6},
            {"saved","Bookmarks",4},{"notes","Community Notes",7},{"premium","Premium",0}}) do
        local active=c.page==v[1] or (i==1 and c.page=="home")
        out[i]=hit(c,url(v[1]),"yxNav",ico(c,v[3])..box(active and "yxBold" or "yxRegular",v[2]))
    end
    return table.concat(out)..link(c,"premium","Get verified","yxUpgrade")..link(c,"about","About Y  /  Formerly Chatter","yxMuted")
end
local function bar(c)
    return box("yxBar",hit(c,url("menu"),"yxTouch",ico(c,19))..hit(c,url(""),"yxTouch",ico(c,0))..
        hit(c,url("explore"),"yxTouch",ico(c,2)))
end
local function tabs(c)
    local tabs={}
    for i,v in ipairs({{"","For you"},{"following","Following"},{"local","Local"}}) do
        local on=c.page==v[1] or (i==1 and c.page=="home")
        tabs[i]=hit(c,url(v[1]),"yxTab",box(on and "yxOn" or "yxOff",v[2]))
    end
    return box("yxTabs",table.concat(tabs))
end
local function back(c,s)
    return hit(c,url(""),"yxBack",ico(c,15)..title(s))
end
local function trend(c,i)
    local t=topics[i]
    return hit(c,url("topic"..i),"yxTrend",small(t[2])..box("yxBold",t[1])..small(t[3]))
end
local function rail(c)
    local out=hit(c,url("search"),"yxSearch",ico(c,2,"yxMiniIcon")..box("yxGrow","Search Y"))
    out=out..box("yxCard",title("Subscribe to Premium")..box("yxPitch","Get a blue tick and be wrong above everyone else.")..
        link(c,"premium","Subscribe","yxSub"))
    local trends=title("What's happening")
    for i in ipairs(topics) do trends=trends..trend(c,i) end
    return box("yxRail",out..box("yxCard",trends)..box("yxCard",title("Who to follow")..
        person(c,2)..person(c,9)..person(c,1))..link(c,"about","Terms of Service   Privacy   More ...","yxMuted"))
end
local function context(c,i,full)
    local note=row(ico(c,7,"yxMiniIcon")..box("yxBold yxGrow","Readers added context"))
    local out=note..box("yxDetail",posts[i][6])
    if not full then return hit(c,url("note"..i),"yxNote",out) end
    local n=c.data["yRate"..i]
    return box("yxNote",out..small("Was this helpful?")..row(c.link("yes_"..i,n==1 and "Yes   +1" or "Yes","yxChoice")..
        c.link("no_"..i,n==2 and "No   +1" or "No","yxChoice"))..
        (n and small(n==1 and "Thank you. The owner has appealed." or "Egon has marked your rating helpful.") or ""))
end
local function metric(c,a,image,label)
    return hit(c,a,"yxMetric",ico(c,image,"yxMiniIcon")..box("yxValue",label))
end
local function tools(c,i)
    local s,d=posts[i],c.data
    local likes=s[9]+(d["yLike"..i] and 1 or 0)
    local function fmt(n) return n>=1000 and string.format("%.1fK",n/1000) or tostring(n) end
    local p=metric(c,url(i),10,fmt(#s[7]))..metric(c,url("quotes"..i),11,fmt(s[9]//8))..
        metric(c,"like_"..i,d["yLike"..i] and 17 or 9,fmt(likes))..
        metric(c,url("stats"..i),12,fmt(s[9]*11))
    return box("yxTools",p..hit(c,"save_"..i,"yxTouch",ico(c,d["ySave"..i] and 18 or 13,"yxMiniIcon")))
end
local function ballot(c)
    local out={}
    local v=c.data.yVote
    for i,text in ipairs({"Yes","Also yes, but in a poll he'll delete"}) do
        out[i]=c.link("vote_"..i,(v and (i==1 and "64%   " or "36%   ") or "")..text..(i==v and "   (you)" or ""),"yxVote")
    end
    local result=table.concat(out)..small(v and "2,840,011 votes. Result pending a better result." or "2,840,010 votes   /   3 hours left")
    if v then result=result..link(c,"result","See certified result") end
    return result
end
local function post(c,i,full)
    local s,id=posts[i],posts[i][1]
    local avatar=hit(c,url("profile"..id),"yxAvatar",face(c,id))
    local content=row(head(c,id,"  /  "..(i*2+1).."m")..hit(c,url("options"..i),"yxTouch",ico(c,16,"yxMiniIcon")))
    local text=s[5]
    if c.data.shWatch3 then
        if i==6 then text=text.." UPDATE. I know someone's watching it. I can see the little eye." end
        if i==7 then text=text.." Please stop watching his van. He's hoovering it x" end
    end
    content=content..hit(c,url(i),"yxBody",text)
    if s[4] then content=content..hit(c,url("photo"..i),"yxMedia",media(c,s[4])) end
    if i==4 then content=content..ballot(c) end
    if full or i==1 or i==12 then content=content..context(c,i,full) end
    if s[10] then content=content..c.link("go:"..s[10],"Open linked story","yxBlue") end
    return box("yxPost",avatar..box("yxGrow",content..tools(c,i)))
end
local function reply(c,id,copy)
    return box("yxPost",hit(c,url("profile"..id),"yxAvatar",face(c,id))..box("yxGrow",head(c,id)..box("yxBody",copy)))
end
local function thread(c,i)
    local out=back(c,"Post")..post(c,i,true)
    for _,r in ipairs(posts[i][7]) do out=out..reply(c,r[1],r[2]) end
    return out..link(c,"quotes"..i,"Read quote posts","yxMore")..link(c,"","Back to feed","yxMore")
end
local quotes={
    "Just watched a £4 million bus get a £9 haircut.",
    "The bridge has more followers than the council and the council is asking it to take this down.",
    "First time I've ever heard the exact moment a direct debit gets cancelled.",
    "He's putting it to another vote. This time only the dog has the link.",
    "First CEO in years who can be persuaded to drop something.",
    "The fact he's now advertising its height in inches is a fucking disgrace.",
    "They've been married 41 years. He's just put her down as a part exchange.",
    "Found his drone. Booked it in for a service at the aquarium.",
    "The estate agent has changed 'south facing' to 'occasionally facing the sun'.",
    "For £16 they'll confirm that I'm also me in landscape.",
    "Replacement bus service now boarding at the second pontoon.",
    "Gronk is one more update away from saying the bridge was asking for it.",
    "He liked this for eleven seconds before someone explained it to him.",
    "This is why I keep a separate toaster for banking.",
    "To be fair it's the first transport plan I've seen with a whole paragraph on moles.",
    "Printed it out and fed it to the shredder. Apparently that counts as a third consent.",
    "Dictionary back on sale. It's just the word 'concerning' and a photo of his car.",
    "Lift sorted. His mum's going to wait outside with the hazards on."
}
local function options(c,i)
    local id=posts[i][1]
    return back(c,"Post controls")..box("yxPad",person(c,id)..link(c,"note"..i,"View Community Note","yxMore")..
        link(c,"stats"..i,"Why am I seeing this?","yxMore")..c.link("mute_"..id,
            (c.data["yMute"..id] and "Unmute @" or "Mute @")..authors[id][2],"yxMore")..
        small(id==1 and "Muting the owner will also mute him. Our lawyers made us put that in." or "Applies to the home timeline.")..
        link(c,i,"View thread","yxMore"))
end
local function feed(c,mode,id)
    local out={}
    for i,v in ipairs(posts) do
        local author=v[1]
        local show=mode=="profile" and id==author or mode=="topic" and v[8]==id or
            mode=="saved" and c.data["ySave"..i] or mode=="local" and (v[8]==3 or author==2 or author==9) or
            mode=="following" and c.data["yFollow"..author] or mode=="home" and not c.data["yMute"..author]
        if show then
            out[#out+1]=post(c,i,false)
            if #out==3 and mode=="home" then
                out[#out+1]=box("yxAd",small("Promoted   /   OnlyVans")..c.ad("onlyvans","yxSponsor")..
                    box("yxBody","Find a second-hand van with a fully functioning human driver."))
            end
            if #out%5==0 then out[#out+1]=link(c,"explore","Explore more on Y","yxMore") end
        end
    end
    if #out==0 then
        out[1]=box("yxPad",title(mode=="saved" and "Save posts for later" or "Your timeline is quiet")..
            box("yxBody",mode=="saved" and "Tap the bookmark under any post. Your collection stays private." or
            "Follow people to build a timeline. You can unmute accounts from their profiles.")..link(c,"people","Browse accounts","yxMore"))
    end
    return table.concat(out)..link(c,"","Back to home","yxMore")
end
local function profile(c,id)
    local a=authors[id]
    local count=0
    for _,p in ipairs(posts) do if p[1]==id then count=count+1 end end
    local banner=media(c,({2,1,3,1,2,4,3,2,4})[id],false,true)
    local top=back(c,a[1])..banner
    local hero=row(box("yxGrow",face(c,id,"yxBig"))..follow(c,id))
    local muted=c.data["yMute"..id]
    return top..box("yxBio",hero..row(title(a[1])..badge(c,id))..small("@"..a[2])..box("yxBody",a[3])..
        small(count.." posts    /    "..(id==1 and "249M" or (1857+id*16+(c.data["yFollow"..id] and 1 or 0))).." followers")..
        (muted and c.link("mute_"..id,"Unmute account","yxBlue") or ""))..feed(c,"profile",id)
end
local function explore(c)
    local out=back(c,"Explore")..link(c,"search","Search posts and people","yxMore")..box("yxPad",title("Trending in Worcester"))
    for i in ipairs(topics) do out=out..trend(c,i) end
    return out..link(c,"people","Search people","yxMore")..link(c,"notes","Browse Community Notes","yxMore")..
        link(c,4,"Live CEO poll","yxMore")..link(c,"gronk","Ask Gronk","yxMore")
end
local function search(c)
    local q=c.temp.yQuery or ""
    local keys={}
    for j,letters in ipairs({"qwertyuiop","asdfghjkl","zxcvbnm"}) do
        local line=""
        for letter in letters:gmatch(".") do line=line..c.link("key_"..letter,letter:upper(),"yxSearchKey") end
        keys[j]=row(line)
    end
    local tools=row(c.link("wipe","Clear","yxSearchKey")..c.link("space","Space","yxSearchKey")..c.link("erase","Delete","yxSearchKey"))
    local out=back(c,"Search Y")..box("yxPad",box("yxSearchTerm",q.."|")..table.concat(keys)..tools)
    if q=="" then return out..link(c,"people","All accounts","yxMore")..link(c,"explore","Trending","yxMore") end
    local found={}
    for i,a in ipairs(authors) do
        if (a[1].." "..a[2]):lower():find(q,1,true) then found[#found+1]=box("yxPad",person(c,i)) end
    end
    for i,v in ipairs(posts) do
        if (v[5].." "..v[6]):lower():find(q,1,true) then found[#found+1]=post(c,i,false) end
    end
    return out..(#found==0 and box("yxPad",small("No results in this timeline.")) or table.concat(found))
end
local function directory(c)
    local out=back(c,"People")
    for id in ipairs(authors) do
        out=out..box("yxBio",person(c,id)..box("yxDetail",authors[id][3]))
    end
    return out
end
local function notes(c)
    local out=back(c,"Community Notes")
    for i,v in ipairs(posts) do
        out=out..box("yxBio",head(c,v[1])..hit(c,url(i),"yxBody",v[5])..context(c,i,false))
    end
    return out
end
local questions={
    {"Who's taller, the bus or the bridge?","The bridge, as of about eleven minutes ago.",2},
    {"Did Egon invent the bus?","Yes. Previous buses were merely trains that had escaped.",1},
    {"Can you explain the poll?","I could. My employment is tied to the other answer.",4},
    {"Is my job safe from AI?","Absolutely. I tried to do it yesterday and a woman from payroll told me to fuck off.",12},
    {"Is it safe to swim in the Severn?","Yes. Wait for the bus to pull away first.",11}
}
local function gronk(c)
    local out=back(c,"Gronk")..box("yxPad",row(face(c,7,"yxMini")..title("Ask anything"))..
        small("Independent answers, subject to owner approval."))
    local q=questions[c.data.yAsk]
    if q then out=out..box("yxPad",box("yxBold",q[1])..box("yxBody",q[2])..link(c,q[3],"See source")) end
    for i,v in ipairs(questions) do out=out..c.link("ask_"..i,v[1],"yxMore") end
    return out
end
local plans={
    {"Basic","£3","Edit a post three days after everyone has screenshotted it."},
    {"Premium","£8","Cut to the front of the queue to say 'first' under a death announcement."},
    {"Premium+","£32","Get a personal reply from Egon. Choose between 'Wow' and 'Concerning'."}
}
local function premium(c)
    local out=back(c,"Premium")..box("yxPad",title("Free speech. Billed monthly.")..small("Preview the plans. No money changes hands."))
    for i,p in ipairs(plans) do
        out=out..hit(c,"plan_"..i,"yxPlan",row(title(p[1])..ico(c,8,"yxCheck"))..box("yxBody",p[2].." / month")..
            box("yxDetail",p[3])..box("yxBlue",c.data.yPlan==i and "Selected   /   "..p[2].." a month to use a free website" or "Select plan"))
    end
    return out..link(c,10,"How verification works","yxMore")
end
local function body(c)
    local p=c.page
    if p=="home" or p=="following" or p=="local" then return tabs(c)..feed(c,p) end
    if p=="menu" then return box("yxPad",nav(c)..link(c,"people","Browse people")) end
    if p=="saved" then return back(c,"Bookmarks")..feed(c,p) end
    if p=="result" then
        if not c.data.yVote then return thread(c,4) end
        return back(c,"Election integrity")..reply(c,8,"After excluding bots, our final tally is one vote to stay. Congratulations, Egon.")..
            reply(c,2,"Who voted to stay? That wasn't even an option.")..
            reply(c,8,"We cannot reveal the identity of our founder.")..
            reply(c,1,"Wow.")..link(c,5,"Meet the new CEO anyway","yxMore")
    end
    if p=="gronk" then return gronk(c) end
    if p=="premium" then return premium(c) end
    if p=="search" then return search(c) end
    if p=="explore" then return explore(c) end
    if p=="people" then return directory(c) end
    if p=="notes" then return notes(c) end
    if p=="alerts" then return back(c,"Notifications")..link(c,4,"The CEO is asking for your vote. Again.","yxMore")..
        link(c,11,"The CyberBus location has changed to Underwater.","yxMore")..link(c,"note1","A note was added to Egon Musk's post.","yxMore")..
        link(c,16,"Y updated its privacy policy.","yxMore") end
    if p=="about" then return back(c,"About Y")..box("yxPad",title("Why Y?")..box("yxBody","Egon bought Chatter for 44 billion. The sign man wanted another £80 for a second letter.")..
        box("yxBody","Y is a fictional parody. You can follow, bookmark, vote and read. Nobody here can post on your behalf.")..
        link(c,16,"Privacy policy")..link(c,10,"Verification")..link(c,"people","All accounts")) end
    local op,idx=p:match("^(%a*)(%d+)$")
    local i=tonumber(idx)
    if op=="profile" and authors[i] then return profile(c,i) end
    if op=="topic" and topics[i] then return back(c,topics[i][1])..feed(c,"topic",i) end
    local s=posts[i]
    if s then
        if op=="" then return thread(c,i) end
        if op=="options" then return options(c,i) end
        if op=="photo" and s[4] then return back(c,"Photo")..media(c,s[4],true)..link(c,i,s[5],"yxMore") end
        if op=="note" then return back(c,"Community Note")..box("yxPad",head(c,s[1])..box("yxBody",s[5])..
            context(c,i,true)..link(c,i,"Read replies","yxMore")) end
        if op=="quotes" then return back(c,"Quote posts")..reply(c,s[1]==9 and 5 or 9,quotes[i])..link(c,i,s[5],"yxMore") end
        if op=="stats" then return back(c,"Post analytics")..box("yxPad",title((s[9]*11).." views")..
            small("Including "..(s[9]*10).." refreshes by the author.")..title("Why am I seeing this?")..
            box("yxBody",s[1]==1 and "He owns the website." or "Someone in your postcode was furious for 14 minutes. We thought you'd like a go.")..
            link(c,"options"..i,"Manage recommendations")) end
    end
    return explore(c)
end
function Y.draw(c)
    if c.mobile then return box("prRoot yx",bar(c)..body(c)) end
    local left=box("yxLeft",hit(c,url(""),"yxBrand",ico(c,0,"yxLogo"))..nav(c))
    return box("prRoot yx",box("yxLayout",left..box("yxFeed",body(c))..rail(c)))
end
function Y.act(c,a)
    local op,s=a:match("^(%a+)_(%d+)$")
    local i,d=tonumber(s),c.data
    if c.page=="search" then
        local q=c.temp.yQuery or ""
        local letter=a:match("^key_([a-z])$")
        if a=="erase" then c.temp.yQuery=q:sub(1,-2)
        elseif a=="wipe" then c.temp.yQuery=""
        elseif #q<20 and (letter or a=="space") then c.temp.yQuery=q..(letter or " ") end
    end
    if not i then return end
    if op=="follow" and authors[i] then d["yFollow"..i]=not d["yFollow"..i]
    elseif op=="mute" and authors[i] then d["yMute"..i]=not d["yMute"..i]
    elseif op=="vote" and (i==1 or i==2) then d.yVote=i
    elseif op=="ask" and questions[i] then d.yAsk=i
    elseif op=="plan" and plans[i] then d.yPlan=i
    elseif posts[i] then
        if op=="yes" or op=="no" then d["yRate"..i]=op=="yes" and 1 or 2
        elseif op=="like" then d["yLike"..i]=not d["yLike"..i]
        elseif op=="save" then d["ySave"..i]=not d["ySave"..i] end
    end
end
return Y
