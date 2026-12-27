-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Scripts/Lua/DebtSite.lua
--  Description: Debt365 sportsbook, slots catalogue and inline live casino in Gander.
-- =====================================================================================================================

local Debt={}
local Sports=require("DebtSports")
local function img(c,key,class,rect)
    return '<img class="'..class..'" src="'..c.img("debt-"..key)..'"'..(rect and ' rect="'..rect..'"' or "")..'/>'
end
local function icon(c,i)
    return img(c,"icons","dbIcon",i*60 .." 0 60 60")
end
local function brand(c)
    return img(c,"brand","dbBrand")
end
local live='<div class="dbLive"><div class="dbDot"></div><span>LIVE</span></div>'
local slots={
    {"King of Chips","His Majesty has requested a battered sausage and the entire contents of the till."},
    {"Bingo Nan","Seven grandchildren. Eleven dabbers. No time for your nonsense."},
    {"Fine Time","Three matching wardens and your car gets towed to a mystery location."},
    {"Pint of Gold","Follow the rainbow to a pub where a pint still costs less than a mortgage."},
    {"Flake 99","The 99 refers to the number of instalments."},
    {"Lord Pigeon","Born on a statue. Raised on Greggs. Now he owns half of Worcester."},
}
local faq={
    {"Can I withdraw my winnings?","The sportsbook prints practice slips and the slots are previews. Crazy Wheel pays show credits only. They have no cash value, which is why our withdrawals team can work a four-day week."},
    {"What do 1, X and 2 mean?","1 is the first side, X is a draw and 2 is the second side. A dash means there’s no price. Tap Decimal to switch to fractions. A £5 single at 3.00 or 2/1 returns £15 including the stake."},
    {"Have the matches stopped?","The scores and prices are a fictional snapshot. Only Crazy Wheel runs live. We did ask the teams to play on. The ref had a driving lesson."},
    {"Can I watch without playing?","Yes. Open Live Casino on your PC. The preview is silent. Join live for sound and controls. Switch tabs or minimise Gander and the show carries on muted. A placed bet can still settle."},
    {"Can I speak to a person?","You’re 1st in the queue. So is everyone else. We’ve found this does wonders for morale."},
}
local notices={
    "A local man is £40 up, provided you start his statement on Wednesday and stop at ten past four.",
    "Our new affordability check asks if you can afford it twice, in case you misread it the first time.",
    "Our complaints team has moved closer to the phone. A big step for us.",
    "Worcester Sauce have appealed the result. They’d like us to look at the ingredients.",
}

-- The stills use the studio's review photographs. Crop out the overlay so a
-- past result or a pictured credit balance cannot be mistaken for the player's.
local rules={title="How to play",still="wheel",rect="155 66 970 485",
    copy="Choose a chip, then a ticket. Right-click to remove a chip. Wins return your stake. A reel match boosts the prize only."}
local bonuses={
    {id="payday",title="Payday",line="Coin flip",still="payday",rect="82 84 880 440",
     copy="The sun and moon each get a multiplier. The host flips the coin with her remote. The side that lands face up sets the prize."},
    {id="pinkslip",title="Pink Slip",line="Ball drop",still="pink",rect="102 58 1024 512",
     copy="Follow the host up the stairs. She drops a ball from the lit chute. Your multiplier is in the tray where it lands."},
    {id="vault",title="The Vault",line="Pick a safe",still="vault",rect="52 58 840 420",
     copy="Pick one safe after the shuffle. Its hidden multiplier is yours. The host picks for you if the clock runs out."},
    {id="blastoff",title="Blast Off",line="Pick a pointer",still="blast",rect="384 8 504 252",
     copy="Choose the emerald, aqua or gold pointer before launch. When the space wheel stops, read the prize under your pointer."},
}
local pages={guide=rules}
for _,bonus in ipairs(bonuses) do pages[bonus.id]=bonus end

local headlines={
    guide="Our wheel has 48 pockets. We’re after yours.",
    payday="A coin toss with its own payroll department.",
    pinkslip="The only redundancy package with a ball pit.",
    vault="108 safes. Your pension’s in none of them.",
    blastoff="A space programme funded entirely by loose change.",
}

function Debt.index(add)
    Sports.index(add)
    add("debt365/slots","Slots","Six games awaiting planning permission.","bingo slots casino")
    for i,s in ipairs(slots) do add("debt365/slot"..i,s[1],s[2],"debt365 slots") end
    add("debt365/live","Crazy Wheel","Live casino from Devolution Games.","debt365 show crazywheel")
    add("debt365/help","Debt365 help desk","FAQs, withdrawals and complaints.","debt365 support")
    add("debt365/results","Crazy Wheel results","Latest settled spins.","debt365 history")
    add("debt365/guide","Crazy Wheel rules","How to play with show credits.","chips odds stakes reels")
    for _,bonus in ipairs(bonuses) do
        add("debt365/"..bonus.id,bonus.title.." · Crazy Wheel",bonus.line,"debt365 bonus devolution games")
    end
end

function Debt.icon(c)
    return img(c,"favicon","glogo")
end

function Debt.feature(c)
    return '<div class="dbFeature dbFlex" '..c.attr("go:debt365")..'>'..img(c,"head","dbFill")..brand(c)..
        '<div class="dbHeadline">'..(c.mobile and "Sports, slots &amp; live casino" or "Sports   /   Slots   /   Live Casino")..'</div>'..
        (c.mobile and "" or '<div class="dbVisit dbFlex"><div>Proud sponsor of the week before payday.</div>'..icon(c,7)..'</div>')..'</div>'
end

local function slotId(page)
    return tonumber(page:match("^slot([1-6])$"))
end

function Debt.act(c,action)
    local t=c.temp
    local q=tonumber(action:match("^faq(%d)$"))
    if action=="join" and c.openShow then c.openShow()
    elseif action=="lobby" and c.closeShow then c.closeShow()
    elseif action=="theatre" and c.show then c.show.resize=true
    elseif c.show and action:match("^watch[1-4]$") then
        local index=tonumber(action:sub(-1))
        if c.show.guide==index then c.show.guide=nil else c.show.guide=index end
    elseif action=="notice" then t.dbNotice=(t.dbNotice or 1)%#notices+1
    elseif faq[q] then t.dbFaq=(t.dbFaq or 1)==q and 0 or q
    elseif action=="sample" and slotId(c.page) then
        t.dbSample=((t.dbSample or 0)+1)%8
    elseif Sports.has(c.page) then Sports.act(c,action) end
end

local function onAir(channel)
    if not channel or not channel.phase then return "Devolution Games" end
    local time=channel.seconds
    return channel.phase..(time and time>0 and "   ·   "..time.."s" or "")
end

-- Gander always retains its 44px tab strip. In theatre the picture also
-- gets the address bar's 52px. DebtShow uses this same box for picking.
local normal={bar=96,width=1024,height=576}
local theatre={bar=44,width=1116,height=628}
function Debt.layout(show)
    return show.theatre and theatre or normal
end

local tips={
    "The host flips the coin. The side facing up pays.",
    "Follow the ball to the prize in its tray.",
    "Choose a safe once the shuffle ends.",
    "Pick a colour and follow its pointer."
}

local function watchPanel(c)
    local rows={}
    for i,bonus in ipairs(bonuses) do
        local open=c.show.guide==i
        rows[i]='<div class="dbQuickRow'..(open and " dbQuickOpen" or "")..'" '..c.attr("watch"..i)..'>'..
            '<div class="dbQuickFace dbFlex">'..img(c,"prize"..i,"dbPrizeIcon")..
            '<div><div class="dbQuickName">'..bonus.title..'</div><div class="dbQuickLine">'..bonus.line..'</div></div>'..
            '<div class="dbQuickPlus">'..(open and "−" or "+")..'</div></div>'..
            (open and '<div class="dbQuickTip">'..tips[i]..'</div>' or "")..'</div>'
    end
    return '<div class="dbWatchHead dbFlex">'..img(c,"head","dbFill")..brand(c)..(c.show.live and live or "")..
        '</div><div class="dbWatchCaption">BONUS GUIDE</div>'..table.concat(rows)
end

local function player(c)
    local show=c.show
    local layout=Debt.layout(show)
    -- A moving or covered window carries a passive image. Only Worktop's
    -- separately composited picture receives clicks, once its bounds settle.
    local picture=not show.live and '<div class="dbConnecting dbFlex">Connecting to the studio…</div>'
        or show.muted and '<img class="dbFill" src="guest.view"/>' or ""
    local expand='<div class="dbWatchButton dbFlex" '..c.attr("theatre")..'>'..
        '<div class="dbScreenIcon"><div></div></div><div>'..(show.theatre and "Standard" or "Theatre")..'</div></div>'
    local lobby='<div class="dbWatchButton dbWatchBack dbFlex" '..c.attr("lobby")..'><div>←  Lobby</div></div>'
    return '<div class="dbPlayer" style="height:'..layout.height..'px;">'..
        '<div class="dbMonitor" style="width:'..layout.width..'px;">'..picture..'</div>'..
        '<div class="dbWatchRail" style="width:'..(1278-layout.width)..'px;">'..watchPanel(c)..
        '<div class="dbWatchActions">'..expand..lobby..'</div></div></div>'
end

local function credits(value)
    local units=math.tointeger(value) or 100000
    local whole=tostring(units//100):reverse():gsub("(%d%d%d)","%1,"):reverse():gsub("^,","")
    return units%100==0 and whole or whole..string.format(".%02d",units%100)
end

local nav={{"home","Sports"},{"inplay","In-Play"},{"slots","Slots"},{"live","Live Casino"},{"help","Help desk"}}
local function header(c)
    local active=c.page
    if pages[active] or active=="results" then active="live"
    elseif slotId(active) then active="slots"
    elseif active~="inplay" and Sports.has(active) then active="home" end
    local links={}
    for i,v in ipairs(nav) do
        local title=c.mobile and i==5 and "Help" or v[2]
        local mark=i==2 and '<div class="dbRed"></div>' or (not c.mobile and i==4 and icon(c,0) or "")
        links[i]='<div class="dbNav dbFlex'..(active==v[1] and " dbCurrent" or "")..'" '..
            c.attr(i==1 and "go:debt365" or "go:debt365/"..v[1])..'>'..mark..'<span>'..title..'</span></div>'
    end
    return '<div class="dbHead">'..img(c,"head","dbFill")..'<div class="dbLogo" '..c.attr("go:debt365")..'>'..brand(c)..'</div>'..
        '<div class="dbMenu dbFlex">'..table.concat(links)..'</div><div class="dbWallet dbFlex">'..icon(c,4)..
        '<div>Show credits</div><span>'..credits(c.data.cwBalance)..'</span></div></div>'
end

local function footer(c)
    return '<div class="dbNews dbFlex" '..c.attr("notice")..'><div class="dbKicker">HOUSE NEWS</div><div class="dbStory">'..
        notices[c.temp.dbNotice or 1]..'</div>'..icon(c,7)..'</div>'..
        '<div class="dbFoot">Debt365   ·   Practice markets and slot previews   ·   Crazy Wheel uses fictional show credits with no cash value.</div>'
end

local function feed(c)
    if c.channel and c.channel.live then return '<img class="dbFill" src="guest.view"/>' end
    return img(c,"wheel","dbFill","0 20 1280 640")
end

local function promos(c)
    local action=c.openShow and "join" or "go:debt365/live"
    local stream='<div class="dbStream dbZoom" '..c.attr(action)..'>'..feed(c)..img(c,"shade","dbShade")..
        (c.channel and c.channel.live and live or "")..'<div class="dbTune dbFlex"><div>Crazy Wheel</div><span>'..
        (c.openShow and "Join" or "Guide")..'  ›</span></div></div>'
    local ad='<div class="dbDerby dbZoom" '..c.attr("go:debt365/specials")..'>'..img(c,"pitch","dbFill")..
        img(c,"derby","dbDerbyTitle")..'<div class="dbTagline">Two rivals. One minibus.</div>'..
        '<div class="dbSpecial">Derby specials  ›</div></div>'
    return '<div class="dbPromos dbFlex">'..ad..stream..'</div>'
end

local function slotCard(c,i)
    return '<div class="dbCard dbZoom" '..c.attr("go:debt365/slot"..i)..'>'..img(c,"slot"..i,"dbFill")..'</div>'
end
local function shelf(c)
    return '<div class="dbShelf dbBox"><div class="dbFlex dbShelfTitle"><div>Hot slots</div>'..
        c.link("go:debt365/slots","See all  ›","dbMore")..'</div><div class="dbGrid">'..
        slotCard(c,1)..slotCard(c,2)..slotCard(c,4)..slotCard(c,6)..'</div></div>'
end

local function catalogue(c)
    local out={}
    local id=slotId(c.page)
    local hero
    if id then
        local row=slots[id]
        -- Cycle a fixed strip of display symbols. There is no stake or outcome.
        local reel={}
        for j=1,3 do
            local k=(id+j+(c.temp.dbSample or 0)*j)%8
            reel[j]='<div class="dbSymbol">'..img(c,k<4 and "prize"..(k+1) or "mark"..(k+1),"dbSymbolPic")..'</div>'
        end
        hero='<div class="dbSample dbFlex">'..img(c,"slot"..id,"dbPoster")..'<div class="dbBlurb">'..
            '<div class="dbKicker">SLOT PREVIEW   /   NO STAKES OR PRIZES</div><div class="dbTitle">'..row[1]..'</div>'..
            '<div class="dbIntro">'..row[2]..'</div><div class="dbFlex dbDemoBar">'..table.concat(reel)..
            c.link("sample","Try the reels","dbGold")..'</div></div></div>'
    else
        hero='<div class="dbKicker">DEBT365   /   PREVIEW ARCADE</div><div class="dbTitle">Slots</div>'..
            '<div class="dbIntro">Six new machines. All waiting for the same bloke to come and plug them in.</div>'
    end
    for i=1,#slots do out[i]=slotCard(c,i) end
    return '<div class="dbSection">'..hero..'<div class="dbGrid dbGallery">'..table.concat(out)..'</div></div>'
end

local function join(c)
    if not c.openShow then return '<div class="dbPC">Join on your PC at debt365.local/live</div>' end
    return '<div class="dbPlay dbZoom" '..c.attr("join")..'>'..img(c,"cta","dbFill")..
        '<div class="dbPlayLabel dbFlex">'..icon(c,5)..'<span>Join live</span></div></div>'
end

local function stage(c)
    local mobile=c.mobile
    local button=join(c)
    local watch=not mobile and '<div class="dbPicture" '..(c.openShow and c.attr("join") or "")..'>'..
        feed(c)..'<div class="dbMute">'..icon(c,6)..'</div></div>' or ""
    local status=c.channel and c.channel.live and live or ""
    return '<div class="dbStage">'..img(c,"stage","dbFill",mobile and "0 0 1050 459" or nil)..
        '<div class="dbMarquee"><div class="dbStrap dbFlex">'..status..'<div>'..c.esc(onAir(c.channel))..'</div></div>'..
        img(c,"title","dbWheelTitle")..'<div class="dbHook">'..headlines.guide..'</div>'..button..'</div>'..watch..'</div>'
end

local numbers={"1","2","5","10"}
-- Only settled spins have a book round number.
local function history(c,full)
    local last=c.data.cwHistory
    if type(last)~="string" or #last>21 or last:find("[^1-8]") then last="" end
    local out={}
    local settled=#last
    last=(last..(c.earlier or "")):sub(1,21)
    for i=1,math.min(#last,full and 21 or c.mobile and 6 or 16) do
        local n=tonumber(last:sub(i,i))
        local mark=n<=4 and '<div class="dbBall dbN'..n..'">'..numbers[n]..'</div>' or img(c,"mark"..n,"dbBadge")
        if full then
            local round=i<=settled and "#"..((c.data.cwRound or 1)-i) or "Earlier"
            local name=n<=4 and "Number "..numbers[n] or bonuses[n-4].title
            mark='<div class="dbResult dbFlex">'..mark..'<div>'..name..'</div><span>'..round..'</span></div>'
        end
        out[i]=mark
    end
    if full then return '<div class="dbGrid dbHistory">'..table.concat(out)..'</div>' end
    return '<div class="dbRecent dbFlex">'..icon(c,1)..'<div class="dbRecentLabel">Latest spins</div>'..
        table.concat(out)..c.link("go:debt365/results","All  ›","dbMore")..'</div>'
end

local function tiles(c)
    local out={}
    for i,b in ipairs(bonuses) do
        out[i]='<div class="dbTile dbZoom" '..c.attr("go:debt365/"..b.id)..'>'..img(c,"tile"..i,"dbFill")..
            img(c,"prize"..i,"dbPrize")..'<div class="dbTileText"><div>'..b.title..'</div><span>'..b.line..'  ›</span></div></div>'
    end
    return '<div class="dbGrid dbTiles">'..table.concat(out)..'</div>'
end

local function casino(c)
    local page=pages[c.page]
    local out
    if page then
        local blurb=page==rules and "Bet for 12 seconds before each spin. A winning 5-credit stake on 2 with a 3x boost returns 35 credits in total."
            or (page.line.."   ·   Crazy Wheel bonus")
        out='<div class="dbExplain dbFlex">'..img(c,page.still,"dbStill",page.rect)..
            '<div class="dbText"><div class="dbKicker">'..headlines[c.page]..'</div><div class="dbTitle">'..page.title..'</div>'..
            '<div class="dbCopy">'..page.copy..'</div><div class="dbExtra">'..blurb..'</div>'..join(c)..'</div></div>'
    elseif c.page=="results" then
        out='<div class="dbResults"><div class="dbTitle">Latest spins</div><div class="dbIntro">Newest first. Past spins tell you nothing about the next one. Our uncle disagrees.</div>'..history(c,true)..'</div>'
    else
        out=stage(c)..history(c)
    end
    local back=c.page=="live" and "" or c.link("go:debt365/live","‹   Live studio","dbSub")
    return '<div class="dbCasino">'..out..tiles(c)..'<div class="dbFlex dbSubmenu">'..back..
        c.link("go:debt365/guide","How to play","dbSub")..c.link("go:debt365/results","Results","dbSub")..'</div></div>'
end

local function help(c)
    local items={}
    for i,q in ipairs(faq) do
        local open=(c.temp.dbFaq or 1)==i
        items[i]='<div class="dbQuestion" '..c.attr("faq"..i)..'><div class="dbFlex"><div>'..q[1]..
            '</div><span>'..(open and "−" or "+")..'</span></div>'..(open and '<div class="dbAnswer">'..q[2]..'</div>' or "")..'</div>'
    end
    return '<div class="dbSection"><div class="dbKicker">CUSTOMER SERVICES</div><div class="dbTitle">Help desk</div>'..
        '<div class="dbIntro">Your call is important to us. Your call is also very expensive.</div>'..table.concat(items)..'</div>'
end

function Debt.draw(c)
    if not c.mobile and c.show then return player(c) end
    local body
    if c.page=="slots" or slotId(c.page) then body=catalogue(c)
    elseif c.page=="help" then body=help(c)
    elseif pages[c.page] or c.page=="live" or c.page=="results" then body=casino(c)
    else
        local ui={
            icon=function(n) return icon(c,n) end,
            img=function(key,class) return img(c,key,class) end,
            sprite=function(key,i) return img(c,key,"dbSprite",i*96 .." 0 96 96") end,
        }
        body=Sports.draw(c,ui,promos(c),shelf(c))
    end
    local errorMsg=c.debtError and '<div class="dbError">'..c.esc(c.debtError)..'</div>' or ""
    return '<div class="dbSite">'..header(c)..errorMsg..body..footer(c)..'</div>'
end

return Debt
