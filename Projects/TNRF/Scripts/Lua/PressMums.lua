-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/PressMums.lua
--  Description: Worcester's parenting board, reader verdicts and the weekly relationship quiz.
-- =====================================================================================================================

local Desk=require("PressDesk")
local Mums={}
local threads={table.unpack(Desk.mumsthreat)}
threads[13]={"SCHOOL","Son's school has put the guinea pig on Teams","SchoolRunSue",
    "Got an email saying Alfie hasn't engaged with our new reading partner. The partner is a guinea pig. Attached is a screenshot of a fucking cucumber.",
    "Binfluencer","The cucumber means he's on lunch.","MissBennett","Please take this down. That's my hand in the photo.",
    "Can he read to the cucumber?","He did. We've been marked absent.","Try unmuting him.","We heard the caretaker doing the pools for 40 minutes.",
    "linkedout/jobs","Find a new reading partner"}
threads[14]={"AIBU","To invoice the tooth fairy for parking?","RetiredLollipop",
    "She's parked diagonally across our drive three nights running. I've had to leave notes on six different windscreens due to the size of the car.",
    "Barry, 63","HOW SMALL WE TALKING","Debbie H","Don't you dare bid on that Barry. We've discussed the van.",
    "Clamp it.","We've got a clothes peg round the back wheel.","Is she still there?","Gone. Left a pound under the wiper.",
    "divine","Contact her employer"}
threads[15]={"SCHOOL","PTA raffle winner won't give my husband back","PamOfPershore",
    "I put down 'an afternoon with a qualified plumber'. It's Tuesday. She's had the boiler moved, a downstairs loo fitted and he's in her cover photo.",
    "Lunchbox73","Does the ticket say ANY Tuesday?","TwoGins","Sorry to derail but can he do a walk-in shower?",
    "Check the small print.","Oh Christ. It says all inclusive.","Buy another ticket.","I've won a jar of pesto and his sodding ladders.",
    "plenty","Meet other single parents"}
threads[16]={"FOOD","We accidentally joined a sourdough pyramid scheme","CrustIssues",
    "Next door gave me some starter. Apparently I've got to feed it, name it and recruit two mums by Friday. I only went round to ask for our trampoline back.",
    "MrsCrumpet","Have you done a DNA test?","FussyEater","I know someone who made £11,000 doing this. Mostly selling jars.",
    "What's its name?","YeastEnders. It's already divided the family.","Bake it.","She's just turned up with a welfare officer.",
    "crumbs","Consider shop-bought biscuits"}

local topics={"AIBU","School","Relationships","Local","Food","Work","Pets"}
local order={14,8,13,2,10,15,1,6,12,3,16,4,5,11,9,7}
local viewers={218,92,58,47,81,614,91,466,25,297,72,85,172,391,117,39}
local pictures={"angel","whitevan","parking","meeting","biscuit","cat","redvan","hall","cottage","dinner","bluevan","church",
    "work","parking","bath","kettle"}
local users={MrsCrumpet=9,Binfluencer=6,OutOfOffice=3,FussyEater=7,PrawnAgain=8,CrustIssues=5,
    DivorcedByTea=14,Lunchbox73=11,TwoGins=10,TimeForWine=12,PamOfPershore=13,NervousBride=16,SchoolRunSue=15,RetiredLollipop=9,Marcel=4}
local followups={
    [14]={{"Barry, 63","I JUST WANT TO KNOW IF YOU CAN GET A PRESSURE WASHER IN THE BACK"},
        {"RetiredLollipop","No, Barry. I've just moved it with a teaspoon."},
        {"Debbie H","He's in the shed measuring it x"}},
    [8]={{"TwoGins","What's his surname? Mine's due between ten and two."}},
    [2]={{"Lunchbox73","Debbie, please check the photos. The fifth one is your electricity bill."},
        {"Debbie H","Thanks love. It's his final demand so all fine x"}},
    [10]={{"MrsCrumpet","Is there an update? My husband won't start the film until he knows."}},
    [15]={{"PamOfPershore","Small update. They've just drawn him out again at the Christmas fair."}},
    [6]={{"OutOfOffice","What colour is the cat? We've had a bloke stuck behind the copier all week."},
        {"PrawnAgain","Ginger. Don't shake the Dreamies, he's down to do the fire drill."}}
}
local function key(i) return "prmumsthreat"..i end
local function box(style,body) return '<div class="'..style..'">'..body..'</div>' end
local function page(c,path,caption,style) return c.link("go:mumsthreat/"..path,caption,style or "mumLink") end
local function card(c,path,style,html) return '<div class="'..style..'" '..c.attr("go:mumsthreat/"..path)..'>'..html..'</div>' end
local function tool(c,i,id,caption,on)
    return c.link(id.."_"..i,caption,on and "mumButton mumOn" or "mumButton")
end
local function portrait(c,name)
    if name=="Debbie H" or name=="Barry, 63" then
        local image=c.img("y-people"):gsub("%.png$", ".jpg")
        return '<img class="mumFace" src="'..image..'" rect="'..(name=="Debbie H" and 256 or 0)..' 256 256 256"/>'
    end
    return c.portrait(users[name] or 12,"mumFace")
end
local function header(c)
    local logo=card(c,"home","mumWord","mums<span>Threat</span>")
    local head=logo..page(c,"topics","Topics","mumTop")..page(c,"quiz","Quiz","mumTop")
    if not c.mobile then
        head=head..c.link("go:wire","Local news","mumTop")..c.link("go:chatter/7","Find Debbie on Y","mumTop")
    end
    head=head..card(c,"mine","mumMe",portrait(c,"Marcel")..(c.mobile and "" or box("mumProfile","Marcel")))
    local nav={}
    for j,t in ipairs({{"home","Active"},{"aibu","AIBU?"},{"watch","Watching"},{"mine","My posts"},
        {"school","School"},{"relationships","Relationships"},{"local","Local"},{"food","Food"},{"work","Work"},{"pets","Pets"}}) do
        if c.mobile and j>4 then break end
        nav[j]=page(c,t[1],t[2],t[1]==c.page and "mumTab mumHere" or "mumTab")
    end
    return box("mumHead",head)..box("mumNav",table.concat(nav))
end
local function teaser(c)
    return card(c,"quiz","mumTeaser",c.photo("lounge","mumHero")..
        box("mumFlag","QUIZ OF THE WEEK")..box("mumHook","Have you married a toddler?"))
end
local function sidebar(c)
    local rail=c.page=="quiz" and c.ad("rightmoan","mumAd") or teaser(c)
    rail=rail..box("mumSub","Trending tonight")
    for _,n in ipairs({6,10,2,15}) do
        rail=rail..card(c,n,"mumTrend",c.photo(pictures[n],"mumTiny")..box("mumGrow",threads[n][2]))
    end
    return box("mumSide",rail..box("mumPaid","ADVERTISEMENT")..c.ad("mealdealers","mumAd")..
        c.link("go:plenty","Recently separated? Meet your next mistake.","mumLink"))
end
local function post(c,name,body,stamp,op)
    local author=portrait(c,name)..box("mumHandle",name)..(op and box("mumTag","OP") or "")..box("mumTime",stamp)
    return box(op and "mumComment mumOP" or "mumComment",box("mumFlex",author)..box("mumCopy",body))
end
local function thread(c,n)
    local s,k,d=threads[n],key(n),c.data
    local reply,vote=d[k],d[k.."v"]
    local percent=22+n*39%75+(vote==1 and 1 or vote==2 and -1 or 0)
    local t=page(c,s[1]:lower(),"Talk   /   "..s[1],"mumBack")..box("mumTitle",s[2])..
        box("mumFlex",tool(c,n,"mark",d[k.."b"] and "Watching" or "Watch thread",d[k.."b"])..
            tool(c,n,"like",d[k.."l"] and "Thanks sent" or "Thank OP",d[k.."l"])..page(c,n%#threads+1,"Next","mumLink"))
    t=t..post(c,s[3],s[4],"21.08",true)..card(c,"photo"..n,"mumFile",c.photo(pictures[n],"mumTiny")..
        box("mumGrow","OP attachment   /   View full photo"))
    t=t..post(c,s[5],s[6],"21.24")..post(c,s[7],s[8],"22.35")
    for j,r in ipairs(followups[n] or {}) do
        t=t..post(c,r[1],r[2],"22."..(36+j*3),r[1]==s[3])
    end
    if n==2 and d.shWatch3 then
        t=t..post(c,s[3],"He's had one watcher and is now looking at yachts x","22.57",true)
    end
    if reply==1 or reply==2 then
        local a=9+(reply-1)*2
        t=t..post(c,"Marcel",s[a],"Just now")..post(c,s[3],s[a+1],"Just now",true)..tool(c,n,"undo","Withdraw my reply")
    else
        t=t..box("mumSub","Reply as Marcel")..tool(c,n,"say1",s[9])..tool(c,n,"say2",s[11])
    end
    local poll=box("mumSub","Is the OP being unreasonable?")..box("mumFlex",
        tool(c,n,"vote1","Yes"..(vote and "   "..percent.."%" or ""),vote==1)..
        tool(c,n,"vote2","No"..(vote and "   "..(100-percent).."%" or ""),vote==2))
    if vote then poll=poll..'<div class="mumBar"><div style="width:'..percent..'%; height:9px; background-color:#ad2351;"></div></div>' end
    return t..poll..c.link("go:"..s[13],s[14],"mumLink")..
        (d[k.."report"] and box("mumHint","Thanks. The moderator is also the OP's sister.") or tool(c,n,"report","Report thread"))
end

local questions={
    {"He's been quiet for 20 minutes. Where is he?","Making you a cup of tea.","On the loo watching a man tile a garage.","He's eaten a pound coin."},
    {"It's time to leave. What does he need?","His keys.","A wee, a snack and the other shoe.","A second adult to help get him in the car."},
    {"He's drawn on the wall. What with?","A pencil. He's putting up a shelf.","Your £32 eyeliner.","A sausage."}
}
local results={
    {"A fully grown man","Congratulations. Before word gets out, take his photo off the school website."},
    {"Two toddlers in a coat","Put his name in his pants. One day you'll be glad you did."},
    {"A Labrador","Nobody's judging you. Take the grapes off him and ring a vet."}
}
local function quizBody(c)
    local t=""
    local score=0
    for j,q in ipairs(questions) do
        local a=c.data["mtQuiz"..j]
        if not a then
            t=t..box("mumBack","QUESTION "..j.." OF 3")..box("mumSub",q[1])
            for r=1,3 do t=t..tool(c,j,"answer"..r,q[r+1]) end
            return t..c.link("resetQuiz","Start again","mumLink")
        end
        score=score+a-1
    end
    local result=results[score<=1 and 1 or score<=4 and 2 or 3]
    return t..box("mumBack","YOUR RESULT")..box("mumTitle",result[1])..box("mumCopy",result[2])..
        page(c,"relationships","Discuss it in Relationships")..c.link("resetQuiz","Start again","mumButton")
end
local function quiz(c)
    local image=c.photo("lounge","mumWide")
    if not c.mobile then
        image=box("mumCover",image..box("mumHook","This week's couples quiz")..
            box("mumBlurb","Three questions. No right answers. Hide the car keys before discussing your result."))
    end
    return box("mumTitle","Have you married a toddler?")..box("mumQuiz",image..box("mumGrow",quizBody(c)))
end

local function listing(c)
    local p,d=c.page,c.data
    local labels={home="Active threads",mine="My posts",watch="Watching",aibu="Am I being unreasonable?"}
    if p=="topics" then
        local t=box("mumTitle","All topics")
        for j,label in ipairs(topics) do
            t=t..card(c,label:lower(),"mumTrend",c.photo(pictures[order[j]],"mumTiny")..box("mumGrow",label))
        end
        return t
    end
    for _,label in ipairs(topics) do labels[label:lower()]=labels[label:lower()] or label end
    if not labels[p] then p="home" end
    local list={}
    for rank,n in ipairs(order) do
        if p=="home" or threads[n][1]:lower()==p or (p=="watch" and d[key(n).."b"]) or (p=="mine" and d[key(n)]) then
            list[#list+1]={n,rank}
        end
    end
    if d.mtPopular then table.sort(list,function(a,b) return viewers[a[1]]>viewers[b[1]] end) end
    local t={box("mumFlex mumHeading",box("mumTitle mumGrow",labels[p])..
        c.link("sortThreads",d.mtPopular and "Most read" or "Latest", "mumSort"))}
    if #list==0 then
        t[#t+1]=page(c,"home",p=="watch" and "Open a thread and choose Watch thread to keep it here." or "Reply to a thread to join the argument.")
    end
    for j,item in ipairs(list) do
        local n,rank=item[1],item[2]
        local s=threads[n]
        local meta=box("mumTopic",s[1])..box("mumStamp",s[3].."   ·   "..rank.."m")
        local line=portrait(c,s[3])..box("mumGrow",box("mumSubject",s[2])..box("mumFlex",meta))
        local count=3+#(followups[n] or {})+(d[key(n)] and 2 or 0)+(n==2 and d.shWatch3 and 1 or 0)
        local number=box("mumCount",box("mumBalloon",count)..box("mumStamp",viewers[n].." views"))
        t[#t+1]=card(c,n,"mumRow",line..number)
        if j==3 and c.mobile then t[#t+1]=teaser(c) end
        if j==5 then t[#t+1]=box("mumPaid","SPONSORED")..c.ad("crumbs","mumAd") end
    end
    return table.concat(t)
end

function Mums.draw(c)
    local n=tonumber(c.page)
    local img=tonumber(c.page:match("^photo(%d+)$"))
    local head=header(c)
    local content
    if n and threads[n] then content=thread(c,math.floor(n))
    elseif img and threads[img] then
        content=page(c,img,"Back to discussion")..box("mumTitle",threads[img][2])..c.photo(pictures[img],"mumWide")
    elseif c.page=="quiz" then content=quiz(c)
    else content=listing(c) end
    return box("mumRoot",head..box("mumBody",box("mumBoard",content..page(c,"home","All active threads"))..
        (c.mobile and "" or sidebar(c))))
end
function Mums.act(c,action)
    local d=c.data
    if action=="sortThreads" then d.mtPopular=not d.mtPopular return end
    if action=="resetQuiz" then for j=1,3 do d["mtQuiz"..j]=nil end return end
    local op,id=action:match("^(%a+%d*)_(%d+)$")
    local i=tonumber(id) or tonumber(c.page)
    if not i or not threads[i] then return end
    op=op or action
    local k=key(i)
    local choice=tonumber(op:match("^answer([123])$"))
    if choice and i<=3 then d["mtQuiz"..i]=choice
    elseif op=="vote1" or op=="vote2" then d[k.."v"]=op=="vote1" and 1 or 2
    elseif op=="say1" or op=="say2" then d[k]=op=="say1" and 1 or 2
    elseif op=="undo" then d[k]=nil
    elseif op=="report" then d[k.."report"]=true
    elseif op=="mark" then d[k.."b"]=not d[k.."b"]
    elseif op=="like" then d[k.."l"]=not d[k.."l"] end
end
function Mums.index(add)
    for i,v in ipairs(threads) do add("mumsthreat/"..i,v[2],v[3],v[1].." "..v[4]) end
    add("mumsthreat/quiz","Have you married a toddler?","The MumsThreat couples quiz.","family parenting")
end
return Mums
