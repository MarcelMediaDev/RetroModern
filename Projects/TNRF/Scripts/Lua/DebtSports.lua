-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Scripts/Lua/DebtSports.lua
--  Description: Fictional sports markets and tab-local practice slips for the Debt365 site.
-- =====================================================================================================================

local Sports={}

-- Fixture rows contain two sides, the match clock or start, optional score,
-- then decimal prices in hundredths. A nil middle price means no draw market.
local leagues={
    {id="home",title="Football",league="West Midlands Premier",rows={
        {"Worcester Sauce FC","Droitwich Spa Town","64’","2","1",145,410,750},
        {"Malvern Hillbillies","Kidderminster Carpet","38’","0","0",230,320,295},
        {"Evesham Asparagus","Pershore Athletic","HT","1","1",255,260,315},
        {"Redditch United-ish","Bromsgrove Rovers","19:45",nil,nil,175,380,440},
        {"Worcester Reserves","Hereford Beef","20:00",nil,nil,280,340,220},
        {"St John’s Ambulance","Pitchcroft Casuals","20:15",nil,nil,210,305,330}}},
    {id="racing",title="Racing",league="Pitchcroft · Head to head",rows={
        {"Direct Debit","Rent’s Due","2f","1","2",165,nil,220},
        {"My Little Overdraft","P45 Express","14:45",nil,nil,195,nil,185},
        {"Sir Loin of Beef","Lasagne Pending","15:10",nil,nil,270,nil,142},
        {"Non Runner","Replacement Bus","15:55",nil,nil,120,nil,490}}},
    {id="tennis",title="Tennis",league="Malvern Open · Singles",rows={
        {"Annette Cord","Lotta Racket","Set 3","1","1",192,nil,187},
        {"Deuce Willis","Ivan Idea","Set 2","1","0",128,nil,375},
        {"Pat McGroin","Will Volley","16:30",nil,nil,285,nil,140}}},
    {id="darts",title="Darts",league="The Crown · Saloon Masters",rows={
        {"Kev ‘The Fridge’","Gary ‘Two Pints’","Leg 8","3","4",245,nil,155},
        {"Big Trev","Bigger Trev","19:00",nil,nil,205,nil,180},
        {"Double Gin","Single Dad","19:30",nil,nil,188,nil,192}}},
    {id="cricket",title="Cricket",league="County T20 · Match winner",rows={
        {"Severn Stumps","Wyre Forest XI","12 ov","116/3","152/7",159,nil,235},
        {"Tea Interval CC","The Rain Delays","14:00",nil,nil,162,nil,222},
        {"Broadway Bouncers","The Nightwatchmen","17:30",nil,nil,185,nil,195}}},
    {id="boxing",title="Boxing",league="Town Hall · White collar",rows={
        {"Brian from Payroll","Darren from HR","Rd 3",nil,nil,182,1200,210,true},
        {"The Taxman","Cash in Hand","21:00",nil,nil,130,1500,408},
        {"Left Hook Luke","Right Said Fred","22:15",nil,nil,235,1100,172}}},
    {id="esports",title="Esports",league="League of Rejects · Best of three",rows={
        {"Blame Jungle","Mum Said Bedtime","Map 2","1","0",141,nil,285},
        {"Team AFK","Packet Loss","18:30",nil,nil,210,nil,175},
        {"Ban My Main","Five Mid","20:00",nil,nil,163,nil,226}}},
    {id="specials",title="Specials",league="The A38 derby · First to happen",rows={
        {"Red card","Ref’s mum intervenes","64’",nil,nil,138,nil,300,true},
        {"Floodlights fail","Someone finds 50p","64’",nil,nil,175,nil,205,true},
        {"Pitch invasion","Dog returns to owner","64’",nil,nil,150,nil,245,true},
        {"Winner celebrates","VAR finds a reason","64’",nil,nil,265,nil,144,true}}},
}
local markets,byId,live={},{},{}
for i,league in ipairs(leagues) do
    league.icon=i-1
    byId[league.id]=league
    for j,row in ipairs(league.rows) do
        row.id,row.icon=#markets+1,i-1
        if i==1 then row.crest=(j-1)*2 end
        markets[row.id]=row
        if row[4] or row[9] then live[#live+1]=row end
    end
end
byId.inplay={title="In-Play",league="All sports · In progress",rows=live}
local stakes={1,5,10,25}

local function route(id)
    return id=="home" and "go:debt365" or "go:debt365/"..id
end

function Sports.index(add)
    for _,sport in ipairs(leagues) do
        if sport.id~="home" then add(route(sport.id):sub(4),sport.title,sport.league,"debt365 sports odds") end
    end
    add("debt365/inplay","In-Play","Scores and match markets.","sports betting football odds")
end

function Sports.has(page)
    return byId[page]~=nil
end

-- No account, ledger or random game calls. Keep prices and picks in the
-- browser tab, so browsing the book can never stake Crazy Wheel credits.
function Sports.act(c,action)
    local t=c.temp
    local id,col=action:match("^odds(%d+)_(%d)$")
    local row,side=markets[tonumber(id)],tonumber(col)
    local stake=tonumber(action:match("^stake(%d)$"))
    if row and side>=1 and side<=3 and row[5+side] then
        local off=t.dbRow==row.id and t.dbSide==side and not t.dbReceipt
        t.dbRow,t.dbSide,t.dbReceipt=off and 0 or row.id,side,nil
        if not off then c.reveal("dbSlip") end
    elseif stakes[stake] then t.dbStake=stake
    elseif action=="ticket" and markets[t.dbRow] then t.dbReceipt=true
    elseif action=="clear" then t.dbRow,t.dbSide,t.dbReceipt=nil,nil,nil
    elseif action=="fraction" then t.dbFractions=not t.dbFractions end
end

local function price(t,n)
    if not t.dbFractions then return string.format("%.2f",n/100) end
    local a,b=n-100,100
    while b>0 do a,b=b,a%b end
    return ((n-100)//a).."/"..(100//a)
end

local function sideName(row,col)
    return col==1 and row[1] or col==3 and row[2] or "Draw"
end

local function ticket(c,ui)
    local t=c.temp
    local row=markets[t.dbRow]
    local title='<div class="dbSlipTitle dbFlex">'..ui.icon(8)..'<div>Bet slip</div><div class="dbCount">'..
        (row and 1 or 0)..'</div><div class="dbDemo">DEMO</div></div>'
    local out
    if not row then
        out=ui.img("slip","dbPaper")..'<div class="dbEmpty">Your slip is empty</div>'..
            '<div class="dbHint">Pick any price to try a single.<br/>Your bank sends its regards.</div>'
    else
        local side=t.dbSide
        local stake=stakes[t.dbStake or 2]
        local fixture='<div class="dbMatchName">'..row[1]..' v '..row[2]..'</div>'
        local pick=fixture..'<div class="dbSelection dbFlex"><div>'..sideName(row,side)..'</div><span>'..
            price(t,row[5+side])..'</span></div>'
        local total='<div class="dbTotal dbFlex"><div>Return on £'..stake..'</div><span>'..
            c.money(row[5+side]*stake)..'</span></div>'
        if t.dbReceipt then
            out='<div class="dbPrinted">'..pick..total..'</div><div class="dbHint">No money taken. Management is furious.</div>'..
                c.link("clear","New slip","dbPrint")
        else
            local choices={}
            for i,n in ipairs(stakes) do
                choices[i]=c.link("stake"..i,"£"..n,"dbChip"..(n==stake and " dbOn" or ""))
            end
            out=pick..'<div class="dbFlex dbStakes">'..table.concat(choices)..'</div>'..total..
                '<div class="dbFlex dbButtons">'..c.link("clear","Clear","dbClear")..c.link("ticket","Print demo slip","dbPrint")..'</div>'
        end
    end
    return '<div class="dbSlip dbBox" id="dbSlip">'..title..out..'</div>'
end

local function sportsList(c,ui)
    local out={}
    for i,s in ipairs(leagues) do
        out[i]='<div class="dbSport dbFlex'..(c.page==s.id and " dbActive" or "")..'" '..c.attr(route(s.id))..'>'..
            ui.sprite("sports",s.icon)..'<div>'..s.title..'</div><span>'..#s.rows..'</span></div>'
    end
    return '<div class="dbSports dbBox"><div class="dbRailTitle">Top sports</div><div class="dbList">'..
        table.concat(out)..'</div></div>'
end

local function matchup(c,ui,row)
    local odds={}
    for col=1,3 do
        local n=row[5+col]
        local selected=c.temp.dbRow==row.id and c.temp.dbSide==col
        odds[col]=n and c.link("odds"..row.id.."_"..col,price(c.temp,n),"dbOdd"..(selected and " dbOn" or ""))
            or '<div class="dbOdd dbNoPrice">–</div>'
    end
    local function team(i)
        local badge=row.crest and ui.sprite("crests",row.crest+i-1) or ""
        return '<div class="dbTeam dbFlex">'..badge..'<div>'..row[i]..'</div><span>'..(row[i+3] or "")..'</span></div>'
    end
    local edge=row.crest and (row[4] and '<div class="dbMiniLive">LIVE</div>' or '<div class="dbToday">Today</div>')
        or ui.sprite("sports",row.icon)
    return '<div class="dbFixture dbFlex"><div class="dbClock">'..edge..row[3]..'</div>'..
        '<div class="dbSides">'..team(1)..team(2)..'</div>'..table.concat(odds)..'</div>'
end

local function board(c,ui,league)
    local rows={}
    for i,row in ipairs(league.rows) do rows[i]=matchup(c,ui,row) end
    return '<div class="dbBox dbMarkets"><div class="dbBar dbFlex">'..ui.sprite("sports",league.icon or 7)..
        '<div>'..league.title..'</div>'..c.link("fraction",c.temp.dbFractions and "Fractional" or "Decimal","dbFormat")..
        '</div><div class="dbColumns dbFlex"><div>'..league.league..'</div><span>1</span><span>X</span><span>2</span></div>'..
        table.concat(rows)..'</div>'
end

function Sports.draw(c,ui,promo,slots)
    local league=byId[c.page] or leagues[1]
    local left=sportsList(c,ui)
    local fixtures=board(c,ui,league)
    local slip=ticket(c,ui)
    if c.mobile then
        return promo..left..fixtures..slip..slots
    end
    return '<div class="dbBook"><div class="dbLeft">'..left..'</div><div class="dbMiddle">'..promo..fixtures..
        '</div><div class="dbRight">'..slip..slots..'</div></div>'
end

return Sports
