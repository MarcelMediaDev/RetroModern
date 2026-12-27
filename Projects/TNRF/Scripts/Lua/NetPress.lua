-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/NetPress.lua
--  Description: The Daily Offended, one forum and Worcester's overlapping social circles on Gander.
-- =====================================================================================================================

local Desk = require("PressDesk")
local Press = {}

local function box(class,content)
    return '<div class="'..class..'">'..content..'</div>'
end
local function hit(c,url,class,content)
    return '<div class="prHit '..class..'" '..c.attr("go:"..url)..'>'..content..'</div>'
end
local function to(c,url,label,class)
    return c.link("go:"..url,label,"prHit "..class)
end
local function key(c,n)
    return "pr"..c.site..n
end
local function action(c,n,op,label,class)
    return c.link(op.."_"..n,label,"prHit "..class)
end
local function inSite(c,n)
    return c.site.."/"..n
end
local function photo(c,n,class)
    return c.photo(Desk.media[c.site][n],class)
end
local function advert(c,name)
    return box("prAd",box("prPaid","ADVERTISEMENT")..c.ad(name,"prBanner"))
end
local function inline(c,n,op,title,active,suffix)
    return action(c,n,op,c.data[key(c,n)..suffix] and active or title,"prTool")
end

-- These stories pick up activity on other sites from the same book.
local responses={
    offended4={"diStaff","EXCLUSIVE   /   Local man hacks Heaven by reading newspaper. Subscribe today!"},
    linkedout5={"delivery","Darren has just viewed your address."}
}
local function update(c,n)
    local t=responses[c.site..n]
    return t and c.data[t[1]] and box("prUpdate",t[2]) or ""
end
local function remark(author,line)
    return box("prComment",box("prSpeaker",author)..box("prText",line))
end
local function replies(c,n,first,author)
    local choice=c.data[key(c,n)]
    local s=Desk[c.site][n]
    if choice==1 or choice==2 then
        local at=first+(choice-1)*2
        return remark("Marcel",s[at])..remark(author,s[at+1])..action(c,n,"undo","Withdraw my reply","prTool")
    end
    return box("prSpeak",box("prSm","Reply as Marcel")..
        action(c,n,"say1",s[first],"prChoice")..action(c,n,"say2",s[first+2],"prChoice"))
end
local function vote(c,n,question,initial,left,right)
    local v=c.data[key(c,n).."v"]
    local pct=initial+(v==1 and 1 or v==2 and -1 or 0)
    local function opt(num,caption,p)
        local label=caption..(v and ("   "..p.."%") or "")
        return action(c,n,"vote"..num,label,v==num and "prVote prChosen" or "prVote")
    end
    return box("prPoll",box("prHeavy",question)..box("prFlex",opt(1,left,pct)..opt(2,right,100-pct)))
end
local function index(c)
    local n=tonumber(c.page)
    if n and Desk[c.site][n] then return math.floor(n) end
end

-- The red top. A print splash and shouting picture desk give way to a reader poll.
local function redHeader(c)
    local head=hit(c,"offended","rdName",box("rdDaily","THE<br/>DAILY")..box("rdLogo","OFFENDED"))
    if not c.mobile then
        head=head..to(c,"offended/11","WEATHER   /   FURY WITH SUNNY SPELLS","rdWeather")
    end
    head=head..to(c,"offended/saved","MY RAGE","rdPersonal")
    local items={{"home","FRONT"},{"nation","BRITAIN"},{"cash","MONEY"},{"fame","SHOWBIZ"},{"letters","LETTERS"}}
    local tabs={}
    for i,t in ipairs(items) do
        tabs[i]=to(c,inSite(c,t[1]),t[2],t[1]==c.page and "rdCurrent" or "rdTab")
    end
    if not c.mobile then
        tabs[6]=to(c,"wire","LOCAL","rdTab")
        tabs[7]=to(c,"sloptube","VIDEO","rdTab")
        tabs[8]=to(c,"chatter/9","EGON LIVE","rdHot")
    end
    return box("rdHeader",head)..box("rdNav",table.concat(tabs))
end
local function redThumb(c,n)
    local s=Desk.offended[n]
    return hit(c,inSite(c,n),"rdThumb",photo(c,n,"rdSmall")..
        box("rdScoop",box("rdLabel",s[1])..box("rdHeading",s[2])))
end
local function redSplash(c,n)
    local s=Desk.offended[n]
    local lead=hit(c,inSite(c,n),"rdHero",photo(c,n,"rdImage")..
        box("rdFlag",s[1])..box("rdShout",Desk.splash[n]))
    return lead..to(c,inSite(c,n),s[2],"rdStory")..box("rdStand",s[4])
end
local function redArticle(c,n)
    local s=Desk.offended[n]
    local saved=c.data[key(c,n).."b"]
    local downloaded=c.data.file1==c.site..n..".txt"
    local lead=box("rdLabel",s[1].."   /   BY "..Desk.byline[n])..box("rdTitle",s[2])
    local utils=box("prFlex",action(c,n,"clip",downloaded and "In Files" or "Save clip","prTool")..
        action(c,n,"mark",saved and "Saved" or "Keep","prTool")..
        to(c,inSite(c,n%#Desk.offended+1),"Next story","prTool"))
    return lead..utils..photo(c,n,"rdImage")..box("rdStand",s[4])..box("rdCopy",s[5])..update(c,n)..
        to(c,s[14],s[15],"rdExternal")..vote(c,n,s[6],s[7],"Yes","No")..
        box("rdBar","SOUND OFF")..remark(s[8],s[9])..replies(c,n,10,s[8])
end
local editions={nation={4,5,6,12,11},cash={3,2,7,9},fame={8,10,1},home={1,4,2,3,8,6,5,7,10,9,11,12}}
local function paper(c)
    local list=editions[c.page] or editions.home
    local head=redHeader(c)
    local n=index(c)
    local main,side={},{}
    if n then
        main[1]=redArticle(c,n)
    elseif c.page=="letters" or c.page=="saved" then
        local letters=c.page=="letters"
        main[1]=box("rdBar",letters and "YOURS, DISGUSTED" or "YOUR PERSONAL GRIEVANCES")
        for i,s in ipairs(Desk.offended) do
            if letters or c.data[key(c,i).."b"] then
                main[#main+1]=redThumb(c,i)
                if letters then main[#main+1]=remark(s[8],s[9])..replies(c,i,10,s[8]) end
            end
        end
        if #main==1 then main[2]=box("rdCopy","Nothing to be angry about yet. Select Keep on any story.") end
    else
        main[1]=redSplash(c,list[1])
        for i=2,#list do
            if i==3 then main[#main+1]=advert(c,"glazing") end
            main[#main+1]=redThumb(c,list[i])
        end
    end
    side[1]=box("rdBar","MOST READ TODAY")
    for _,i in ipairs({8,3,6,7,9,1,5,11}) do
        if i~=(n or list[1]) then side[#side+1]=redThumb(c,i) end
        if i==6 then side[#side+1]=advert(c,"onlyvans") end
    end
    side[#side+1]=to(c,"chatter","Read the fallout on Y","rdExternal")
    return box("prRoot rd",head..box("rdSpread",box("rdMain",table.concat(main))..
        box("rdRail",table.concat(side)))..to(c,"offended","THE DAILY OFFENDED    /    Back to the top","rdBar"))
end

local Mums=require("PressMums")

-- LinkedOut contacts and suggested connections.
local function avatar(c,n)
    local portrait=Desk.portraits[c.site][n]
    if portrait>0 then return c.portrait(portrait,"prFace") end
    return box("prLetters prAv"..n,Desk[c.site][n][1])
end
local function contact(c,n)
    local s=Desk[c.site][n]
    local bio=Desk.jobs[n][2]
    return hit(c,inSite(c,n),"prContact",avatar(c,n)..box("prInfo",box("prHeavy",s[2])..box("prSm",bio)))
end
local function people(c)
    local out={}
    for n in ipairs(Desk[c.site]) do
        out[n]=contact(c,n)
    end
    return table.concat(out)
end
local function network(c)
    local out={}
    for n in ipairs(Desk[c.site]) do
        local msg=c.data[key(c,n).."f"]
        out[n]=box("prPerson",contact(c,n)..action(c,n,"follow",
            (msg and "Connected" or "Connect"),"prFollow"))
    end
    return table.concat(out)
end
local Chatter=require("Chatter")

-- LinkedOut. A recruiter's profile, a vacancy and a job application share one ID.
local function jobHeader(c)
    local logo=hit(c,"linkedout","joLogo","Linked<span>out</span>")
    local nav=to(c,"linkedout","Home","joTab")..to(c,"linkedout/network",c.mobile and "People" or "My network","joTab")..
        to(c,"linkedout/jobs","Jobs","joTab")..to(c,"linkedout/mine",c.mobile and "Me" or "My applications","joTab")
    if not c.mobile then nav=nav..to(c,"linkedout/saved","Saved posts","joTab")..to(c,"chatter","Chatter","joTab") end
    return box("joBar",box("joNav",logo..nav))
end
local function jobPost(c,n,full)
    local s=Desk.linkedout[n]
    local k=key(c,n)
    local liked=c.data[k.."l"]
    local h=box("prPerson",contact(c,n)..inline(c,n,"follow","Connect","Connected","f"))
    local line=box("joBio",s[3])..box("joStatus",s[4])..update(c,n)
    local image=hit(c,inSite(c,n),"joMedia",photo(c,n,"joPicture"))
    local count=box("joCount",(14382+n*19+(liked and 1 or 0)).." people found this insightful")
    local tools=box("prFlex",action(c,n,"like",liked and "Inspired!" or "Applaud","prTool")..
        to(c,inSite(c,n),"Comment","prTool")..inline(c,n,"mark","Save","Saved","b"))
    local thread=full and (remark(s[5],s[6])..replies(c,n,7,s[2])..to(c,inSite(c,n%#Desk.linkedout+1),"Next post","prTool")) or ""
    return box("joCard",h..line..image..to(c,s[11],s[12],"joAttach")..count..tools..thread..
        to(c,"linkedout/job"..n,"Hiring   /   "..Desk.jobs[n][1],"joMore"))
end
local function vacancy(c,n)
    local j=Desk.jobs[n]
    local applied=c.data[key(c,n).."job"]
    local role=box("joRole",j[1])..box("joPay",j[2].."   /   "..j[3])..box("joStatus",j[4])
    local reply=applied and box("joResponse",box("prHeavy","Reply from "..Desk.linkedout[n][2])..box("prText",j[5])) or ""
    return box("joCard",role..reply..action(c,n,"apply",applied and "Application sent" or "Easy apply","joApply")..
        to(c,inSite(c,n),"Meet the recruiter","joMore"))
end
local function dashboard(c)
    local count,jobs=0,0
    for i in ipairs(Desk.linkedout) do
        if c.data[key(c,i).."f"] then count=count+1 end
        if c.data[key(c,i).."job"] then jobs=jobs+1 end
    end
    return box("joProfile",c.photo("studio","joDesk")..box("joCard",box("joBadge","MR")..box("joRole","Marcel")..
        box("joBio","Developer at RetroModern")..box("joBio","Worcester, England")..
        to(c,"linkedout/network","Connections   "..count,"joMore")..
        to(c,"linkedout/mine","Applications   "..jobs,"joMore")..to(c,"linkedout/saved","Saved posts","joMore")))
end
local function jobBody(c)
    local n=index(c)
    if n then return jobPost(c,n,true) end
    local job=tonumber(c.page:match("^job([1-9])$"))
    if job then return vacancy(c,job)..to(c,"linkedout/jobs","See more positions","joMore") end
    if c.page=="network" then return box("joCard",box("joRole","People you may owe")..network(c)) end
    local out={}
    local mine=c.page=="mine"
    local jobs=mine or c.page=="jobs"
    local saved=c.page=="saved"
    if c.mobile and mine then out[1]=dashboard(c) end
    local count=0
    for i in ipairs(Desk.linkedout) do
        if (not mine or c.data[key(c,i).."job"]) and (not saved or c.data[key(c,i).."b"]) then
            out[#out+1]=jobs and vacancy(c,i) or jobPost(c,i,false)
            count=count+1
            if count==2 then out[#out+1]=advert(c,"bank") end
        end
    end
    if count==0 then
        out[#out+1]=to(c,mine and "linkedout/jobs" or "linkedout",
            mine and "No applications. Browse vacancies." or "No saved posts. Explore the feed.","joCard")
    end
    return table.concat(out)
end
local function linkedout(c)
    local header=jobHeader(c)
    local list=not c.mobile and box("joLeft",dashboard(c)..advert(c,"divine")) or ""
    local stream=box("joStream",jobBody(c))
    local rail=box("joRail",box("joCard",box("joRole","Business news")..
        to(c,"wire/15","What Darren's wellbeing really costs","joNews")..
        to(c,"wire/5","Cone lands six-figure contract","joNews")..
        to(c,"wire/19","Tenant included in asking price","joNews"))..
        box("joCard",box("joRole","Suggested contacts")..people(c))..advert(c,"bank"))
    return box("prRoot jo",header..box("joSpread",list..stream..rail))
end

function Press.draw(c)
    if c.site=="offended" then return paper(c) end
    if c.site=="mumsthreat" then return Mums.draw(c) end
    if c.site=="chatter" then return Chatter.draw(c) end
    return linkedout(c)
end

function Press.act(c,a)
    if c.site=="mumsthreat" then return Mums.act(c,a) end
    if c.site=="chatter" then return Chatter.act(c,a) end
    local op,id=a:match("^(%a+%d*)_(%d+)$")
    local n=tonumber(id) or index(c) or 1
    op=op or a
    local s=Desk[c.site][n]
    if not s then return end
    local d,k=c.data,key(c,n)
    if op=="clip" and c.site=="offended" then
        local name=c.site..n..".txt"
        if d.file1~=name then
            c.download(name,s[2].."  /  "..s[4].." "..s[5])
            c.notice("Gander",name.." saved in Files.",inSite(c,n))
        end
    elseif op=="vote1" or op=="vote2" then d[k.."v"]=op=="vote1" and 1 or 2
    elseif op=="say1" or op=="say2" then d[k]=op=="say1" and 1 or 2
    elseif op=="undo" then d[k]=nil
    elseif op=="report" then d[k.."report"]=true
    elseif op=="follow" then d[k.."f"]=not d[k.."f"]
    elseif op=="mark" then d[k.."b"]=not d[k.."b"]
    elseif op=="like" then d[k.."l"]=not d[k.."l"]
    elseif op=="apply" and c.site=="linkedout" and not d[k.."job"] then
        d[k.."job"]=true
        c.notice(s[2],Desk.jobs[n][5],"linkedout/job"..n)
        c.go("linkedout/job"..n)
    end
end
return Press
