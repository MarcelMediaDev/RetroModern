-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/OddDivine.lua
--  Description: Divine Intervention reception, prayer records and staff incident desk.
-- =====================================================================================================================

local Divine={}
local function box(style, body)
    return '<div class="'..style..'">'..body..'</div>'
end

local function copy(c, style, text)
    return box(style, c.esc(text))
end

local function button(c, action, label)
    return c.link(action, label, "odact")
end

local function jump(c, path, label)
    return c.link("go:"..path, label, "odjump")
end

-- Divine Intervention Ltd. The witness can deduce both answers without any story flags.
local evidence = [[DIVINE INTERVENTION LTD   /   WEST MIDLANDS
INCIDENT 006   /   FOR INTERNAL USE

Draw binding. Six recipients in one voice call.
Article I prevents a second wish for oneself.
It says nothing about wishing on behalf of a friend.

Send one guardian per winner. Do not demonstrate reciprocity.
If a recipient asks how we found them, say "mysterious ways".
Delete this paragraph before issuing a copy to the recipient.]]

local jobs = {
    {"Prayer triage", "Filter requests by urgency. A missing cat outranks a cup final. If both sides pray, forward to penalties."},
    {"Cloud maintenance", "Full driving licence. Must be comfortable at height. We have lost the ladder again."},
    {"Junior guardian", "One human each. Shift ends when they die. HR is aware of the incentive problem."}
}

local function staff(c)
    local t = c.temp
    local d = c.data
    if d.diStaff then
        return copy(c,"odlabel","INTERNAL   /   DISPATCH")..copy(c,"odtitle","Good evening, temp.")..
            copy(c,"odcopy","One unresolved incident. A recipient appears to have opened the staff portal.")..
            button(c,"go:divine/record","Read incident 006")
    end
    local second = d.diTag
    local words = second and {"BISCUIT","TURNIP","SAUSAGE"} or {"ANGEL","KEBAB","BINGO"}
    local options = ""
    for _,word in ipairs(words) do options = options..button(c,"tag"..word,word) end
    return copy(c,"odlabel",second and "STAFF CHECK    2 / 2" or "STAFF CHECK    1 / 2")..
        copy(c,"odtitle",second and "Dispatch word?" or "What's on the paper tag?")..
        copy(c,"odcopy",second and "It's on the last two seconds of the training reel. Dave, please stop uploading that." or
            "Someone's left the halo keys on a bloody bus again. Check the lost property ad under the Severn story.")..
        box("odactions",options)..(t.denied and copy(c,"odwarning","No joy. Try reading the evidence this time.") or "")..
        (second and jump(c,"sloptube/leak","Locate the leaked reel") or jump(c,"wire/1","Check the Worcester Wire"))
end

local prayers={
    {"I want a sign.", "You walked past nine. Two said GIVE WAY. We've sent the footage to your insurer.", "wire/5"},
    {"Please find me love.", "Your soulmate is holding the door open at a petrol station three counties away. He's starting to look a bit of a tit.", "plenty"},
    {"Help me win the lottery.", "You have. You rang to complain about the first thirty seconds of it.", "sloptube/leak"},
    {"I want to speak to God.", "His diary is open for the second Tuesday after the end of time. Bring two forms of ID and a pen.", "sloptube/office"},
    {"Make me rich.", "We have set up a direct debit from your future self. He has already cancelled it.", "bank"},
    {"Please let my food arrive hot.", "Darren has put your chips on the bonnet. For the first time today, he is doing 70.", "parcel/driver"}
}
local hymns={
    {"Lost property","The blue ball is in my kitchen", "Leave a note on the fridge. It reads everything except the terms of its employment.", "wire/1"},
    {"Annual report","What do we spend the collection on?", "Six per cent goes to good causes. The rest goes on the public liability insurance for a staircase without a handrail.", "discredit"},
    {"Sacred texts","Why can't I wish for more wishes?", "Article I. Please read the final two words very carefully. Our barrister did not.", "sloptube/loophole"},
    {"Planning","Can I get my deposit back?", "Miracles fall outside your tenancy agreement. Your landlord is taking legal advice on whether a halo counts as a light fitting.", "rightmoan"},
    {"Privacy","Can you see me in the shower?", "Only your outline. The rest is handled by a contractor in Dudley.", "divine/jobs"},
    {"Eligibility","Does my dog get in?", "Yes. He has requested that we wait until he has seen the result of your appeal.", "divine/confess"}
}

local departments={
    {"Confessions","Clean conscience in three clicks.","confess"},
    {"Prayer tracking","Find out who ignored you.","tracking"},
    {"Work with us","Your forever job. Literally.","jobs"}
}
local sins={
    {"I ate the office birthday cake.","Were you invited?","It was my birthday.","They were still singing.",
        "Forgiven. HR has classified your attendance as a team-building day. You owe eight hours.",
        "Buy another Colin. Put the legs back in the right order this time."},
    {"I said I was five minutes away.","Where were you?","At the lights.","Still in the bath.",
        "Under review. We checked the lights. They were the little ones round your mirror.",
        "Walk to the meeting in your towel. You may keep the bubbles for modesty."},
    {"I left someone on read.","How long ago?","This morning.","Before the pandemic.",
        "Forgiven. A reply is being drafted on your behalf. It just says 'haha yeah'.",
        "We held a minute's silence for this friendship in 2022. Stop liking their wedding photos."},
    {"I used the self-checkout.","What did you weigh as a loose onion?","Another onion.","A garden bench.",
        "No sin found. Please take your items. Please take your items. Please take your items.",
        "Put it back. There is now a very confused man in Evesham growing patio furniture."}
}

local function confession(c)
    local t=c.temp
    local s=sins[t.diSin]
    if not s then
        local out=copy(c,"odlabel","EXPRESS CONFESSION   /   1 OF 2")..copy(c,"odtitle","Get it off your chest.")..
            copy(c,"odcopy","Pick the most recent offence. We already know about the other one.")
        for i,v in ipairs(sins) do out=out..button(c,"sin"..i,v[1]) end
        return out
    end
    if not t.diAnswer then
        return copy(c,"odlabel","EXPRESS CONFESSION   /   2 OF 2")..copy(c,"odtitle",s[2])..
            button(c,"admit1",s[3])..button(c,"admit2",s[4])..c.link("sinreset","Change my story","diTextLink")
    end
    return copy(c,"odlabel","CONFIDENTIAL   /   YOUR PENANCE")..copy(c,"odtitle",s[1])..
        copy(c,"odcopy",s[4+t.diAnswer])..button(c,"sinreset","I have another one")..
        jump(c,"divine/prayer","Appeal to a higher authority")
end

local function tracker(c)
    local out=copy(c,"odlabel","CORRESPONDENCE   /   WEST MIDLANDS")..copy(c,"odtitle","Prayer tracking")
    local count=0
    for i,v in ipairs(prayers) do
        if c.data["diSent"..i] then
            count=count+1
            out=out..copy(c,"odlabel","ANSWERED   /   001"..i)..copy(c,"odstrong",v[1])..
                copy(c,"odcopy",v[2])..jump(c,v[3],"View attachment")
        end
    end
    if count==0 then out=out..copy(c,"odcopy","Nothing in writing yet. Muttering 'Jesus Christ' at the price of butter is classed as feedback.") end
    return out..button(c,"go:divine/prayer","Submit a prayer")
end

local function photo(c,style)
    return '<img class="'..style..'" src="'..c.img("di-heaven"):gsub("%.png$", ".jpg")..'"/>'
end
local function navigation(c)
    local wordmark='<div class="diMark" '..c.attr("go:divine")..'><img class="diSeal" src="'..c.img("di-seal")..'"/>'..
        box("diBrand","Divine Intervention")..box("diLtd","LTD")..'</div>'
    local links=""
    for _,v in ipairs({{"prayer","Prayers"},{"confess","Confess"},{"library","FAQs"},{"jobs","Careers"},{"staff","Staff"}}) do
        links=links..c.link("go:divine/"..v[1],v[2],c.page==v[1] and "diActive diNavItem" or "diNavItem")
    end
    return box("diHeader",wordmark..box("diNav",links))
end

local function reception(c)
    local left=box("diPromise",box("diKicker","EST. DAY ONE    /    WORCESTER")..
        box("diHeadline","Thy will be done.*")..box("diSub","*Subject to availability.")..
        box("diPitch","One wish. A dedicated guardian. And a legal team working round the clock to get us out of it.")..
        box("diActions",c.link("go:divine/prayer","Send a prayer   ›","diGold")..c.link("go:divine/tracking","Track a prayer","diUnder")))
    local hero=box("diHero",(c.mobile and photo(c,"diSky") or "")..left..(not c.mobile and photo(c,"diSky") or ""))
    local news='<div class="diNotice" '..c.attr("go:sloptube/leak")..'>'..box("diAlert","SERVICE NOTICE")..
        box("diBulletin","Anyone who saw the lottery footage is kindly asked to unsee it.")..box("diArrow","›")..'</div>'
    local tiles=""
    for i,v in ipairs(departments) do
        tiles=tiles..'<div class="diTile" '..c.attr("go:divine/"..v[3])..'>'..
            box("diIndex","0"..i)..box("diBody",box("diService",v[1])..box("diCaption",v[2]))..box("diArrow","›")..'</div>'
    end
    local message=box("diPress",box("diKicker","A WORD FROM OUR FOUNDER")..
        box("diQuote","“I said let there be light. I didn’t say put it on a fucking subscription.”")..
        c.link("go:sloptube/office","Visit the managing director   ›","diUnder"))
    return hero..news..box("diTiles",tiles)..message
end

local function contact(c)
    return box("diHelp",photo(c,"diThumb")..box("diLinks",box("diKicker","QUICK LINKS")..
        jump(c,"divine/confess","Express confession")..jump(c,"divine/tracking","Track my prayers")..
        jump(c,"divine/staff","Staff sign in")..jump(c,"sloptube/leak","Request video removal")..
        jump(c,"discredit/claim","Declare a gift from above")..jump(c,"divine","Back to reception")))
end

function Divine.draw(c)
    local t,d,page=c.temp,c.data,c.page
    local main
    if page=="confess" then main=confession(c)
    elseif page=="tracking" then main=tracker(c)
    elseif page=="jobs" then
        main=copy(c,"odtitle","Work somewhere higher.")
        for i,job in ipairs(jobs) do
            main=main..copy(c,"odstrong",job[1])..copy(c,"odcopy",job[2])..
                button(c,"job"..i,d["diJob"..i] and "Application received" or "Apply for this role")
        end
    elseif page=="record" and d.diStaff then
        main=copy(c,"odlabel","CONFIDENTIAL    /    006")..copy(c,"odtitle","The entire bloody call.")..
            copy(c,"odcopy","Marcel Ratajewski, Fin Algar, George Naylor, Josh Haynes, Josh Palmer-Brookes and Finlay Benett.")..
            copy(c,"odcopy","All six know each other. They can use their wishes on one another. Nobody in Legal picked this up because nobody in Legal has a friend.")..
            copy(c,"odstrong","Marcel    /    Guardian blue    /    Glass entry")..
            button(c,"evidence",d.diFile and "Copy to Files again" or "Download internal memo")..
            copy(c,"odsmall","This file is available on Marcel's PC.")..
            jump(c,"divine/ledger","Check the dispatch ledger")
    elseif page=="ledger" and d.diStaff then
        main=copy(c,"odlabel","INTERNAL    /    SUPERVISOR ACCESS")..copy(c,"odtitle","Dispatch ledger")
        for _,line in ipairs({
            {"23.52","All six assigned to England. Please return the one marked Worcester, Massachusetts."},
            {"23.55","Blue has asked where the brakes are. The trainer has asked where Blue is."},
            {"23.58","All external communications suspended. Except the line feeding Dave's baby monitor."},
            {"23.59","Authorise one replacement window. Debit the fund for acts of God."}}) do
            main=main..copy(c,"odstrong",line[1])..copy(c,"odcopy",line[2])
        end
        main=main..jump(c,"divine/record","Open incident 006")
    elseif page=="staff" or page=="record" or page=="ledger" then main=staff(c)
    elseif page=="prayer" then
        local v=prayers[t.diPrayer]
        if v then
            main=copy(c,"odlabel","PRAYER   /   RECEIPT 001"..t.diPrayer)..copy(c,"odtitle",v[1])..
                copy(c,"odcopy",v[2])..jump(c,v[3],"Read the enclosed material")..
                button(c,"newprayer","Submit another prayer")
        else
            main=copy(c,"odtitle","How may we help?")..
                copy(c,"odcopy","Speak freely. For quality and training purposes, your innermost thoughts may be shared with a man called Clive.")
            for i,vp in ipairs(prayers) do main=main..button(c,"pray"..i,vp[1]) end
        end
    elseif page=="library" then
        main=copy(c,"odtitle","Frequently asked prayers")
        for i,v in ipairs(hymns) do
            main=main..copy(c,"odlabel",v[1])..button(c,"read"..i,v[2])..
                (t.diRead==i and copy(c,"odcopy",v[3])..jump(c,v[4],"Supporting evidence") or "")
        end
    end
    local body=main and box("diInterior",box("diPage",main)..contact(c)) or reception(c)
    return box("diSite",navigation(c)..body..box("diFooter",c.link("go:divine","Divine Intervention Ltd","diBack")..
        box("diLegal","Registered office above all other registered offices.")))
end

function Divine.act(c,a)
    local t,d = c.temp,c.data
    local index = tonumber(a:match("^job([123])$"))
    local prayer=tonumber(a:match("^pray([1-6])$"))
    local question=tonumber(a:match("^read([1-6])$"))
    local offence=tonumber(a:match("^sin([1-4])$"))
    local answer=tonumber(a:match("^admit([12])$"))
    if offence or a=="sinreset" then t.diSin,t.diAnswer=offence,nil
    elseif answer and t.diSin then t.diAnswer=answer
    elseif prayer then
        t.diPrayer=prayer
        if not d["diSent"..prayer] then
            d["diSent"..prayer]=true
            c.notice("Prayers",prayers[prayer][2],prayers[prayer][3])
        end
    elseif a=="newprayer" then t.diPrayer=nil
    elseif question then t.diRead=t.diRead~=question and question or nil
    elseif a:sub(1,3)=="tag" then
        t.denied = false
        if not d.diTag and a=="tagBINGO" then d.diTag = true
        elseif d.diTag and a=="tagTURNIP" then
            d.diStaff = true
            c.notice("Celestial HR","Unusual sign-in from Earth. If this was you, please keep it down.","divine/record")
            c.go("divine/record")
        else t.denied = true end
    elseif index and not d["diJob"..index] then
        d["diJob"..index] = true
        c.notice("Divine HR","Thanks for applying for "..jobs[index][1]..". We'll be in touch when your time comes.","divine/jobs")
    elseif a=="evidence" and d.diStaff then
        c.download("incident-006.txt",evidence)
        d.diFile = true
    end
end

return Divine
