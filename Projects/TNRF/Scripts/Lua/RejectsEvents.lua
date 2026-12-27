-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Scripts/Lua/RejectsEvents.lua
--  Description: Browse the cup calendar, patch book and limited-mode previews in the Rejects client.
-- =====================================================================================================================

local Events={}
local function art(file,class)
    return '<img class="'..class..'" src="art/lr/'..file..'"/>'
end
local function button(style,action,body)
    return '<div class="'..style..'" data-action="12:ev:'..action..'">'..body..'</div>'
end
local function backdrop(file)
    return '<div class="riseHome ev2">'..art(file..'.jpg','lrFeatureArt')..art('shade-l.png','riseShade')..art('shade-b.png','riseFloor')
end

local dates={"SAT 19 DEC","SUN 20 DEC"}
local portraits={"dart","badger","binlid","warden","lollipop"}
local function clash(l,party)
    local day=l.cupDay or 1
    local tabs={}
    for i,label in ipairs(dates) do
        tabs[i]=button("riseLink"..(day==i and " chosen" or ""),"day:"..i,label)
    end
    local body={}
    local entered=l.cupEntry==day
    if l.cupRules then
        body[1]=[[<div class="evRules"><b>FORMAT</b>Eight teams. Three rounds. Lose the first and you still play two more.<b>LOCK-IN</b>All five players must check in before the draw. A note from your mum no longer counts.<b>FIRST PRIZE</b>A permanent profile trophy and a chip shop tea for five. Peas sold separately.</div>]]
    else
        for i,m in ipairs(party) do
            local name=m.me and "Marcel" or m.name
            body[i]='<div class="evMate">'..art("av-"..portraits[i]..".png","evAv")..art("party2-"..m.role:lower()..".png","evLane")..
                name..'<div>'..(entered and "Registered" or m.me and "Captain" or "Available")..'</div></div>'
        end
    end
    local label=entered and "WITHDRAW" or l.cupEntry and "SWITCH DAY" or "ENTER TEAM"
    return backdrop("f-clash")..'<div class="riseMenu">'..table.concat(tabs)..'<div class="riseTime">CLASH   ·   EU WEST</div></div>'..
        '<div class="evCup"><div class="riseKicker">TIER IV   /   DAY '..day..'</div><div class="evTitle">High Street Cup</div>'..
        '<div class="evInfo">Lock-in '..(day==1 and '19:00' or '17:00')..' GMT   ·   8 teams   ·   Free entry</div>'..
        '<div class="evTeam">'..(l.cupRules and 'TOURNAMENT RULES' or 'THE PARK AND RIDES')..'</div>'..table.concat(body)..
        button("riseButton","entry","<div>"..label.."</div>")..button("evMore","rules",l.cupRules and "ROSTER" or "RULES")..'</div></div>'
end

local patches={
    {"kettle","Mags Kettle","BUFF","A proper brew","Boil time","3.0s","2.5s","Mags was losing lane before the kettle clicked. We have removed the little bit where she stands there watching it."},
    {"lollipop","Pat","FIX","School crossing","Allies stopped","All","None","Pat can finally tell the difference between a child crossing the road and a six-foot badger on her own team."},
    {"hedge","Skint Steve","BUFF","Cost of living","Starting Scrap","350","500","For the first time since launch, Steve can buy both boots. We will monitor his spending closely."},
    {"pylon","Volt","NERF","Off-peak hours","Chain damage","125","100","Volt was clearing entire waves from two streets over. His new supplier has put him on a variable tariff."},
    {"badger","Brockley","FIX","Right of way","River depth","100%","96%","The river is now four percent less wet. Brockley can cross without triggering the underwater soundtrack. The gulls remain unchanged for legal reasons."}
}
local function notes(l)
    local id=l.patchIndex or 1
    local p=patches[id]
    local rows={}
    for i,v in ipairs(patches) do
        rows[i]=button("evRow"..(id==i and " selected" or ""),"patch:"..i,art("av-"..v[1]..".png","evAv")..v[2]..'<div class="ev'..v[3]..'">'..v[3]..'</div>')
    end
    return backdrop("f-notes")..'<div class="evBook"><div class="riseKicker">10 DECEMBER 2026</div><div class="evTitle">Patch 26.24</div>'..
        table.concat(rows)..'</div><div class="evArticle">'..art(p[1].."-splash.jpg","evHero")..art("shade-b.png","evMask")..
        '<div class="evCopy"><div class="riseKicker">'..p[2]..'   /   '..p[3]..'</div><div class="evTitle">'..p[4]..'</div>'..
        '<div class="evStat">'..p[5]..'     <span>'..p[6]..'</span>   &gt;   <b>'..p[7]..'</b></div>'..p[8]..'</div></div></div>'
end

local classic={
    {"f-street","The old road","The original five lanes are back. Two have been closed for resurfacing.","EXPLORE THE MAP","Before the roadworks. Before the vape shops. The original High Street returns for one weekend."},
    {"f-lids","First bin wins","Deliver three bin lids to the enemy depot before the council collects them. No receipt required."},
    {"f-ranked","Founders only","Every player gets the original Tin border. Players who already own it get a slightly worse one."}
}
local tactics={
    {"f-emporium","How to play","Pick a crew between rounds. Three matching recruits merge into one unbearable manager.","LEARN TO PLAY","Eight players. One pound coin. Last trolley standing takes the lot."},
    {"f-kettle","Meal deal","Field three staff from the tea counter to heal your lowest-health recruit after every third attack."},
    {"f-volt","Self checkout","Pair Volt with two security guards. Each unexpected item in the bagging area stuns the other team."}
}
local function special(l)
    local old=l.tab=="classic"
    local entries=old and classic or tactics
    local index=l[l.tab.."Guide"]
    local pick=entries[index or 1]
    local rail={}
    for i,v in ipairs(entries) do
        rail[i]='<div class="evShot'..(index==i and ' selected' or '')..'" style="left:'..(30+(i-1)*334)..'px;" data-action="12:ev:guide:'..i..'">'..
            art(v[1]..".jpg","evPhoto")..art("shade-b.png","evFade")..'<div>'..v[2]..'</div></div>'
    end
    return backdrop(pick[1])..'<div class="evPromo'..(old and '' or ' trolley')..'"><div class="riseKicker">'..
        (old and "LIMITED MODE   /   MARCH" or "SET 01   /   COMING SOON")..'</div><div class="evTitle">'..
        (index and pick[2] or old and "High Street Classic" or "Trolley Tactics")..'</div><div class="evDesc">'..
        (index and pick[3] or pick[5])..'</div>'..button("riseButton",index and "overview" or "guide:1","<div>"..(index and "OVERVIEW" or pick[4]).."</div>")..
        '</div>'..table.concat(rail)..'</div>'
end

function Events.draw(l,champs,party)
    if l.tab=="clash" then return clash(l,party) end
    if l.tab=="notes" then return notes(l) end
    return special(l)
end
function Events.command(l,a)
    local cmd,i=a:match("^ev:(%a+):(%d)$")
    i=tonumber(i)
    if l.tab=="clash" then
        if cmd=="day" and dates[i] then l.cupDay=i
        elseif a=="ev:rules" then l.cupRules=not l.cupRules
        elseif a=="ev:entry" then
            local day=l.cupDay or 1
            if l.cupEntry==day then l.cupEntry=nil else l.cupEntry=day end
            l.cupRules=false
        end
    elseif l.tab=="notes" and cmd=="patch" and patches[i] then l.patchIndex=i
    elseif l.tab=="classic" or l.tab=="tactics" then
        if cmd=="guide" and classic[i] then l[l.tab.."Guide"]=i
        elseif a=="ev:overview" then l[l.tab.."Guide"]=nil end
    end
end
return Events
