-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/NetOdd.lua
--  Description: Offline video, celestial HR, the DWP and a surviving corner of the singles internet.
-- =====================================================================================================================

local Odd = {}
local videos=require("OddVideo")
local singles=require("OddSingles")

-- Markup here is authored locally. Names, captions and link labels are escaped by the browser.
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

local function split(a, b)
    return box("odsplit", box("odmain", a)..box("odside", b))
end

local divine=require("OddDivine")

-- An admirably short form. Each decision determines a different reason for rejection.
local form = {
    {"What fell into your home?", "A winged ball", "An ordinary pigeon"},
    {"Did you invite it in?", "No", "I said 'come in' to the takeaway"},
    {"Can it lift a kettle?", "No", "It just moved the sofa"},
    {"Have you made a wish?", "No", "I'd rather not say"}
}
local reasons = {
    "Pigeons are administered by Transport. If your pigeon is late, retain both halves of the ticket.",
    "You have entered into a verbal tenancy. The ball is now entitled to half the fridge.",
    "A helper capable of moving furniture counts as a removal business. You are its first employee.",
    "We have treated your preference for silence as a wish. Please tell us what you did with the other two.",
    "The visitor is classed as a dependant. It must attend an interview at the Jobcentre. Bring a lead."
}

local appointments={
    {"Tuesday, 07.59","Worcester branch. Please arrive ten minutes early. Doors open at eight."},
    {"Sunday, 11.00","Telephone appointment. We'll call from a withheld number. Your adviser will introduce themselves as a withheld person."},
    {"Yesterday, 14.30","Your appointment has been booked and missed. Thank you for saving us both a journey."}
}

local function estimate(c)
    local t=c.temp
    local n=t.udHours or 0
    local hours=168-n
    local other=t.udHouse
    local rates=other and 2140 or 1680
    return copy(c,"odtitle","Calculate your miracle charge")..
        copy(c,"odcopy","How many hours a week does the visitor spend asleep? A silent hover counts as work.")..
        box("odactions",button(c,"minus","− 8 h")..copy(c,"odstrong",n.." hours")..button(c,"plus","+ 8 h"))..
        button(c,"share",other and "Joint claim   /   Change" or "Single claim   /   Change")..
        box("udSheet",copy(c,"odstrong","Estimated weekly charge")..copy(c,"odtitle",c.money(hours*rates))..
        copy(c,"odsmall",hours.." waking hours at "..c.money(rates).." per hour, including wing maintenance."))..
        copy(c,"odsmall","You can spread this over two smaller, equally impossible payments.")..
        jump(c,"bank","See your account")..jump(c,"discredit/claim","Report an unexpected miracle")
end

local function appointment(c)
    local index=c.data.udSlot
    local v=appointments[index]
    if v then
        return box("udDecision",copy(c,"odstrong","APPOINTMENT BOOKED")..copy(c,"odtitle",v[1])..copy(c,"odcopy",v[2]))..
            button(c,"cancelSlot","Cancel appointment")..jump(c,"discredit/claim","Your decision")
    end
    local body=copy(c,"odtitle","Book an appointment")..
        copy(c,"odcopy","Bring a letter addressed to the visitor and two photographs of it with its mouth shut.")
    for i,opt in ipairs(appointments) do body=body..button(c,"slot"..i,opt[1]) end
    return body..copy(c,"odsmall","All our advisers are working from home. You must still come in.")
end

local function guidance(c)
    local entries={
        {"Is an angel a lodger?","If it pays rent, yes. If it doesn't, that's a second home you have chosen to provide for free."},
        {"What if I don't believe in it?","It has provided a bank statement. Your opinion on the matter is no longer required."},
        {"What counts as income?","Money, gifts, farm equipment and any unsolicited sign worth more than £6."},
        {"What happens when I die?","You have 14 days to tell us. Your claim will remain open as a deterrent."}
    }
    local body=copy(c,"odtitle","Guidance for hosts")
    for i,row in ipairs(entries) do
        body=body..c.link("guide"..i,(c.temp.udGuide==i and "– " or "+ ")..row[1],"udReveal")..
            (c.temp.udGuide==i and copy(c,"odcopy",row[2]) or "")
    end
    return body..jump(c,"divine/prayer","Contact the issuer")
end

local function discredit(c)
    local main
    local stage = c.temp.form or ""
    local result = c.data.udDecision
    if c.page=="appointment" then main=appointment(c)
    elseif c.page=="calculator" then main=estimate(c)
    elseif c.page=="guide" then main=guidance(c)
    elseif c.page~="claim" then
        main=copy(c,"udTag","Universal Discredit")..copy(c,"odtitle","Report an unexpected miracle")..
            copy(c,"odcopy","Use this service to tell us about a change in your spiritual circumstances.")..
            button(c,"go:discredit/claim",result and "Check your decision" or "Start now  ›")..
            copy(c,"odstrong","Before you start")..
            copy(c,"odcopy","Have the visitor beside you. It may have to confirm its identity by pointing at all the traffic lights in a photograph.")..
            box("udCaution",copy(c,"odstrong","Important")..copy(c,"odcopy","Do not send a birth certificate by post. The last one came back with a completely different baby."))
    elseif result then
        main=box("udDecision",copy(c,"odstrong","DECISION    /    WR-006")..copy(c,"odtitle","We owe you £0.00"))..
            copy(c,"odcopy",reasons[result])..
            button(c,"appeal",c.data.udAppeal and "Appeal received" or "Request a review")..
            (c.data.udAppeal and copy(c,"odcopy","A different person has now pressed the same button. Your decision stands.") or "")..
            button(c,"paper",c.data.file1=="WR-006.txt" and "Downloaded to Files" or "Download decision")..
            button(c,"again","Report another visitor")
    else
        local i=#stage+1
        local q=form[i]
        main=copy(c,"odlabel","QUESTION "..i.." OF 4")..copy(c,"odtitle",q[1])..
            button(c,"answer1",q[2])..button(c,"answer2",q[3])..
            (i>1 and button(c,"amend","Go back") or "")..
            copy(c,"odsmall","Answer honestly. We have access to a man who was there.")
    end
    local side=copy(c,"odstrong","Related services")..
        jump(c,"discredit/calculator","Check your miracle charge")..
        jump(c,"discredit/appointment",c.data.udSlot and "Manage your appointment" or "Book an appointment")..
        jump(c,"discredit/guide","Guidance for hosts")..jump(c,"divine","Identify the sender")..
        c.photo("queue","dWide")..copy(c,"odsmall","Current wait   /   11 to 14 working lifetimes")
    local top=box("udHead",c.link("go:discredit","GOV.U OK?","udLogo")..
        box("udService","Department for Work &amp; Penance"))..
        box("udBeta",box("udPill","BETA")..copy(c,"udLines","We are testing a shorter way of saying no."))..
        box("udCrumb",jump(c,"discredit","Home")..box("udTrail","›    Benefits    ›    Supernatural changes"))
    return box("odgov",top..split(main,side)..
        copy(c,"udBottom","Crown copyright. This service uses biscuits to remember what you did."))
end

local function submit(c,a)
    local t,d = c.temp,c.data
    local answer = a:match("^answer([12])$")
    local slot=tonumber(a:match("^slot([1-3])$"))
    local guide=tonumber(a:match("^guide([1-4])$"))
    if slot and not d.udSlot then
        d.udSlot=slot
        c.notice("Discredit","Booking confirmed. "..appointments[slot][1]..". Please bring the visitor.","discredit/appointment")
    elseif a=="cancelSlot" then d.udSlot=nil
    elseif a=="share" then t.udHouse=not t.udHouse
    elseif a=="minus" then t.udHours=math.max(0,(t.udHours or 0)-8)
    elseif a=="plus" then t.udHours=math.min(168,(t.udHours or 0)+8)
    elseif guide then t.udGuide=t.udGuide~=guide and guide or nil
    elseif a=="amend" then t.form = (t.form or ""):sub(1,-2)
    elseif answer and not d.udDecision then
        t.form=(t.form or "")..answer
        if #t.form==4 then
            d.udDecision=t.form:find("2") or 5
            t.form=""
            c.notice("Discredit","Your claim was processed in zero working days. No work took place.","discredit/claim")
        end
    elseif a=="again" then d.udDecision,d.udAppeal,t.form=nil,nil,""
    elseif a=="appeal" and d.udDecision then d.udAppeal=true
    elseif a=="paper" and d.udDecision then
        c.download("WR-006.txt","Universal Discredit\nDecision WR-006    GBP 0.00\n"..reasons[d.udDecision]..
            "\nIf a printer is unavailable, hold this screen against a wall and trace it.")
    end
end

local render={sloptube=videos.draw,divine=divine.draw,discredit=discredit,plenty=singles.draw}
local react={sloptube=videos.act,divine=divine.act,discredit=submit,plenty=singles.act}

function Odd.draw(c)
    return render[c.site](c)
end

function Odd.act(c,a)
    react[c.site](c,a)
end

function Odd.swipe(c,dy)
    return c.site=="sloptube" and videos.swipe(c,dy)
end
function Odd.tick(c,dt)
    if c.site=="sloptube" then return videos.tick(c,dt) end
    return false
end

return Odd
