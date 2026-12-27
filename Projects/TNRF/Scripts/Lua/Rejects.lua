-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Scripts/Lua/Rejects.lua
--  Description: League of Rejects, Loot Games' team battle client on Marcel's PC: splash, home, lobby, queue,
--               champion select and loading screen. The Loot Client launches it into its own window.
-- =====================================================================================================================

local html=require("DeskView").html
local Loot=require("LootClient")
local Rejects={}

local champs={
    {id="binlid",name="Sir Binlid",title="THE KNIGHT OF COLLECTION DAY",role="TOP"},
    {id="forklift",name="Big Dot",title="THE FORKLIFT QUEEN",role="TOP"},
    {id="hedge",name="Skint Steve",title="THE MAN IN THE HEDGE",role="JUNGLE"},
    {id="badger",name="Brockley",title="THE NIGHT BADGER",role="JUNGLE"},
    {id="kettle",name="Mags Kettle",title="THE STEAM WITCH OF WIGAN",role="MID"},
    {id="pylon",name="Volt",title="THE PYLON PROPHET",role="MID"},
    {id="warden",name="Kayleigh",title="THE DOUBLE YELLOW",role="BOTTOM"},
    {id="dart",name="Ricky Oche",title="THE TREBLE TWENTY",role="BOTTOM"},
    {id="lollipop",name="Pat",title="THE LOLLIPOP GUARDIAN",role="SUPPORT"},
    {id="seer",name="Lottie",title="THE SCRATCHCARD SEER",role="SUPPORT"},
}
local roles={"TOP","JUNGLE","MID","BOTTOM","SUPPORT"}
-- Lobby order, left to right. Marcel stands in the middle banner, as the client always puts you.
local party={
    {name="FinAFK",role="TOP",level=212,joins=.6,pick=5,line="one game. ONE."},
    {name="GeorgeOfTheJungle",role="JUNGLE",level=88,joins=1.3,pick=8,line="I'm jungle. don't argue."},
    {name="Marcel",me=true,role="MID",level=127},
    {name="PBJosh",role="BOTTOM",level=301,joins=2.1,pick=11,line="who's support"},
    {name="JoshHandsOfStone",role="SUPPORT",level=64,joins=2.8,pick=14,line="me apparently"},
}
local enemies={
    {name="Bin Day Barry",pick=4},{name="Dad's Account",pick=7},{name="xX_Tilted_Xx",pick=9},
    {name="ParkingFine",pick=12},{name="Gull Enjoyer",pick=15},
}
local function avatar(name)
    for _,f in ipairs(Loot.friends) do if f[1]==name then return f[2] end end
    return "off"
end
-- Client home sidebar: id, icon, label, new, art, timer, title, subtitle, body, button, action.
local features={
    {"rising","crest","REJECTS RISING",true,"rising","16d 4h","RISING","THE UNDERDOG EVENT: UNTIL 6 JANUARY",
        "Nobody picked them. Nobody wanted them. Now they wear bin lids into battle. Earn Scrap Tokens in any mode.","PLAY NOW","play"},
    {"clash","trophy","CLASH",true,"clash","1d 17h","CLASH","HIGH STREET CUP: DECEMBER 19TH - 20TH",
        "Compete against other teams to win a trophy and a voucher for one (1) chip shop tea."},
    {"lids","cards","BIN DAY SKINS",true,"lids","9d 2h","BIN DAY","SIR BINLID · GOLDEN LID",
        "Polished to a shine you can see from the tip. Includes new recall: putting the bins out.","VIEW SKINS","tab:store"},
    {"street","home","SNOW ON THE HIGH STREET",false,"street","3d 11h","WINTER","THE HIGH STREET, NOW GRITTED",
        "The map is covered in snow until January. Minions slip. The gulls do not care.","PLAY NOW","play"},
    {"emporium","coins","SCRAP EMPORIUM",true,"emporium","5d 0h","EMPORIUM","SPEND YOUR SCRAP",
        "Lottie has restocked. Every card is a winner, says Lottie. Loot Games makes no such claim.","OPEN","tab:loot"},
    {"ranked","crest","RANKED",false,"ranked","9d 6h","RANKED","SEASON 26 · SPLIT 3 ENDS SOON",
        "Climb before the split ends. Brockley has never left Tin and is at peace with it.","PLAY RANKED","ranked"},
    {"kettle","cards","MAGS KETTLE BREWMISTRESS",false,"kettle","12d 1h","BREW","MAGS KETTLE · BREWMISTRESS",
        "Steam that heals allies and scalds everyone else. Comes with a matching tea cosy.","VIEW SKINS","tab:store"},
    {"volt","cards","VOLT STORMCHASER",false,"volt","12d 1h","STORM","VOLT · STORMCHASER",
        "Bucket hat now fully waterproof. Lightning sold separately.","VIEW SKINS","tab:store"},
    {"notes","missions","PATCH NOTES",false,"notes","","26.24","PATCH NOTES",
        "Mags Kettle now boils 0.5 seconds faster. Pat's lollipop no longer stops allies. The river is 4% less wet.","READ MORE","tab:notes"},
}
local queues={
    {"QUICK MATCH","Jump in with a pre-picked champion","Pick your champion and position before you queue. Mostly harmless."},
    {"DRAFT PICK","Bans, picks, mild arguments","Ten players, one draft, no take-backs. Your friends' first time-out is free."},
    {"RANKED SOLO/DUO","Climb from Tin to slightly shinier Tin","Every loss is the jungler's fault. Every win was all you."},
    {"RANKED FLEX","Bring the whole group chat","Five-stack ranked. Fin has already gone AFK in the waiting room."},
}
local pickTime,finalTime,queueTime,acceptTime=30,5,9,12
local closeAt,closedAt,revealTime=1.85,2.26,1.42

local function readyCount(t)
    return math.min(10,1+math.floor(t*6))
end

-- Seconds spent in each timed stage and its successor.
local timed={splash={2.6,"opening"},opening={.45,"client"}}
local anims={opening="lrAnimIn"}
-- Stages drawn without the window frame, so the art floats over the desktop.
local ghost={splash=true,opening=true}

function Rejects.open(p)
    if not p.lr then p.lr={stage="splash",t=0,tab="home",queue=2,feature=1,played=p.played} end
end
function Rejects.close(p) p.lr=nil end
function Rejects.title() return "League of Rejects" end

-- The window is styled before its content first draws, so no state yet means the opening splash.
function Rejects.style(p)
    return (not p.lr or ghost[p.lr.stage]) and " lrGhost" or ""
end

local function role(name)
    for _,c in ipairs(champs) do if c.id==name then return c end end
end
local function taken(l,id)
    for _,v in pairs(l.locks) do if v==id then return true end end
    return false
end
-- A free champion for `wanted`, never the one Marcel is looking at.
local function choose(l,wanted)
    for _,c in ipairs(champs) do
        if c.role==wanted and not taken(l,c.id) and c.id~=l.hover then return c.id end
    end
    -- Cover Marcel's assigned lane first when he picks another role.
    for _,c in ipairs(champs) do
        if c.role==l.positions[3] and not taken(l,c.id) and c.id~=l.hover then return c.id end
    end
    for _,c in ipairs(champs) do
        if not taken(l,c.id) and c.id~=l.hover then return c.id end
    end
    for _,c in ipairs(champs) do if not taken(l,c.id) then return c.id end end
end

local function say(l,who,text)
    l.chat[#l.chat+1]={who,text}
    if #l.chat>6 then table.remove(l.chat,1) end
end

local function enterLobby(l)
    l.tab,l.lobby,l.chat,l.search,l.found="lobby",0,{},nil,nil
    l.positions,l.accepted,l.arrival={},nil,3
    for i,m in ipairs(party) do
        l.positions[i]=m.role
        l["joined"..m.name]=nil
    end
    say(l,nil,"Lobby created. "..queues[l.queue][1])
end

local function enterSelect(l)
    l.filter,l.final,l.disconnected=nil,nil,nil
    l.stage,l.t,l.locks,l.hover,l.chat="select",0,{},nil,{}
    say(l,nil,"You joined champion select. Be nice. Or else.")
end

local function lockMine(l)
    if l.locks.me then return end
    l.hover=l.hover or choose(l,l.positions[3])
    l.locks.me=l.hover
    say(l,"Marcel","locked "..role(l.hover).name)
end

-- Advance timed stages. Returns a string of everything on screen that time changes, so the caller redraws only when
-- it differs.
local function step(p,dt)
    local l=p.lr
    if l.stage~="loading" or p.windows[13].open then l.t=l.t+dt end
    local s=l.stage
    local span=timed[s]
    if span and l.t>=span[1] then
        l.stage,l.t=span[2],0
        if l.stage=="client" then l.firstHome=true end
        return l.stage
    end
    if span then
        return s
    elseif s=="client" then
        local mark=s..l.tab
        if l.lobby then
            l.lobby=l.lobby+dt
            for i,m in ipairs(party) do
                if m.joins and not l["joined"..m.name] and l.lobby>=m.joins then
                    l["joined"..m.name]=true
                    l.arrival=i
                    say(l,nil,m.name.." joined the lobby.")
                    say(l,m.name,m.line)
                end
            end
            mark=mark..#l.chat..(l.chat[#l.chat] and l.chat[#l.chat][2] or "")
            local searching=l.search
            if searching then
                l.search=l.search+dt
                if l.search>=queueTime then l.search,l.found,l.accepted,l.tab=nil,0,nil,"lobby" end
                mark=mark.."q"..math.floor(l.search or 0)
            end
            if l.found then
                if not l.accepted and not searching then l.found=l.found+dt end
                if l.accepted then
                    l.accepted=l.accepted+dt
                    if l.accepted>=closedAt then
                        local elapsed=l.accepted-closedAt
                        enterSelect(l)
                        l.found,l.accepted=nil,nil
                        if elapsed<revealTime then l.reveal=elapsed end
                        return "select"
                    end
                    mark=mark.."a"..readyCount(l.accepted)..(l.accepted>=closeAt and "gate" or "")
                elseif l.found>=acceptTime then
                    l.found=nil
                    say(l,nil,"You did not accept the match. Back in the lobby.")
                end
                mark=mark.."f"..math.floor(l.found or 0)
            end
        end
        return mark
    elseif s=="select" then
        if l.reveal then
            l.reveal=l.reveal+dt
            l.t=0
            if l.reveal<revealTime then return "select" end
            l.reveal=nil
        end
        if not l.final then
            for i,m in ipairs(party) do
                if m.pick and not l.locks[i] and l.t>=m.pick then
                    l.locks[i]=choose(l,l.positions[i])
                    if i==1 then say(l,m.name,"bin day. let's go") elseif i==4 then say(l,m.name,"if anyone picks Volt I'm dodging") end
                end
            end
            for i,e in ipairs(enemies) do
                if not l.locks["e"..i] and l.t>=e.pick then l.locks["e"..i]=choose(l,roles[i]) end
            end
            if l.t>=pickTime then lockMine(l) end
            local count=0
            for _ in pairs(l.locks) do count=count+1 end
            if count==10 then l.final=l.t end
        elseif l.t-l.final>=finalTime then
            l.stage,l.t,l.flips="loading",0,{}
            p.matchHandoff="minimise"
            return "loading"
        end
        local mark=s..(l.final and "f"..math.floor(l.t-l.final) or math.floor(l.t))
        for k,v in pairs(l.locks) do mark=mark..k..v end
        return mark..#l.chat..tostring(l.hover)
    elseif s=="loading" then
        local mark=s
        for i=1,10 do mark=mark..math.min(100,math.floor(l.t*(9+(i*7)%11))) end
        return mark
    end
    return s
end

function Rejects.tick(p,dt)
    if not p.lr or not p.windows[12].open then return false end
    local mark=step(p,dt)
    if mark==p.lr.mark then return false end
    p.lr.mark=mark
    return true
end

local function face(m)
    return '<img class="lrFaceImg" src="art/lr/'..(m.me and "me" or "av-"..avatar(m.name))..'.png" style="left:50px;top:40px;width:72px;height:72px;"/>'
end

local function lobby(l)
    local banners,count={},0
    for i,m in ipairs(party) do
        local here=m.me or l["joined"..m.name]
        local x=73+(i-1)*184
        if here then
            banners[#banners+1]=html("lr-banner",{x=x,frame=m.me and "party2-me" or "party2-banner",face=face(m),name=m.name,
                level=m.level,role=l.positions[i],roleIcon=l.positions[i]:lower(),arrival=l.arrival==i and "arrive" or "",mine=m.me and "mine" or "",roleAction=m.me and "role" or "none",
                state=l.search and "In queue" or "Ready",wait=""})
            count=count+1
        else
            banners[#banners+1]='<div class="p2Empty" style="left:'..x..'px;"><img src="art/lr/party2-banner.png"/><div>Invited</div></div>'
        end
    end
    l.arrival=nil
    local chat={}
    for i=math.max(1,#l.chat-3),#l.chat do
        local c=l.chat[i]
        chat[#chat+1]=c[1] and '<div><b>'..c[1]..':</b> '..c[2]..'</div>' or '<div class="sys">'..c[2]..'</div>'
    end
    local full=true
    for _,m in ipairs(party) do if not m.me and not l["joined"..m.name] then full=false end end
    local searching=l.search~=nil
    local label=searching and string.format("IN QUEUE  %d:%02d",math.floor(l.search)//60,math.floor(l.search)%60) or "FIND MATCH"
    return html("lr-lobby",{count=count,position=l.positions[3],positionIcon=l.positions[3]:lower(),
        phase=searching and "looking" or "",queue=queues[l.queue][1],banners=table.concat(banners),chat=table.concat(chat),
        findState=(full or searching) and "" or "off",findAction=searching and "none" or "find",findLabel=label,
        cancel=searching and "" or "hidden",
        note=searching and "Estimated time 0:09" or full and "" or "Waiting for your party..."})
end

local function modes(l)
    local rows={}
    for i,q in ipairs(queues) do
        rows[i]=html("lr-queue",{id=i,state=l.queue==i and "on" or "",name=q[1],desc=q[2]})
    end
    local q=queues[l.queue]
    return html("lr-modes",{queues=table.concat(rows),title=q[1]:lower():gsub("%f[%a]%a",string.upper),info=q[3]})
end

local stories={
    {"SEASON PREMIERE","Rejects Rising"},{"TOURNAMENT","The High Street Cup"},{"NEW SKIN","Sir Binlid, Golden Lid"},
    {"MAP UPDATE","Snow on the High Street"},{"EVENT SHOP","The Scrap Emporium"},{"COMPETITIVE","Last chance for Tin"},
    {"CHAMPION SPOTLIGHT","Mags Kettle"},{"NEW SKIN","Volt, Stormchaser"},{"PATCH NOTES","Patch 26.24"}
}
local shelves={{3,4,7},{8,2,5},{6,9,1}}
local rewards={
    {"binlid","Golden Lid","Sir Binlid","The council would like it back."},
    {"pylon","Stormchaser","Volt","Lightning sold separately."},
    {"kettle","Brewmistress","Mags Kettle","A legendary skin. A perfectly ordinary tea cosy."},
    {"seer","Lucky Dip","Lottie","Know exactly how much you’ll lose."},
    {"lollipop","Road Closed","Pat","Follow the diversion. It leads back here."}
}
local function passTrack(l)
    if not l.pass then return "" end
    local slots={}
    for i,item in ipairs(rewards) do
        local at=16+i
        slots[i]='<div class="riseReward '..(l.pass==i and "chosen" or "")..'" style="left:'..(130+(i-1)*166)..'px;" data-action="12:reward:'..i..'">'..
            '<img src="art/lr/'..item[1]..'-tile.jpg" rect="0 9 128 99"/><div>LVL '..at..'</div></div>'
    end
    return '<div class="risePass"><div class="risePassTitle">SCRAP PASS</div><div class="riseXp">Level 16   ·   680 / 1,000 XP</div>'..
        '<div class="riseTrack"><div></div></div>'..table.concat(slots)..'</div>'
end
local function home(l)
    local entries,menu={},{}
    local f=features[l.feature]
    local reward=rewards[l.pass]
    local shelf=l.shelf or 1
    for n,i in ipairs(shelves[shelf]) do
        entries[n]=html("lr-entry",{x=(n-1)*335,id=i,art=features[i][5],kind=stories[i][1],label=stories[i][2],state=i==l.feature and "current" or ""})
    end
    for n,t in ipairs({{1,"OVERVIEW"},{0,"SCRAP PASS"},{2,"CLASH"},{6,"RANKED"},{9,"PATCH NOTES"}}) do
        local on=t[1]==l.feature or n==1 and l.feature~=2 and l.feature~=6 and l.feature~=9
        if reward then on=t[1]==0 end
        menu[n]='<div class="riseLink '..(on and 'chosen' or '')..'" data-action="12:feature:'..t[1]..'">'..t[2]..'</div>'
    end
    local title=l.feature==1 and '<img class="riseLogo" src="art/lr/season-rising.png"/>' or
        '<div class="riseKicker">'..stories[l.feature][1]..'</div><div class="riseHeadline">'..stories[l.feature][2]..'</div>'
    local body=l.feature==1 and "Picked last. Back for a fight.<br/>Earn Scrap Tokens in any mode." or f[9]
    if reward then
        title='<div class="riseKicker">REWARD   ·   LEVEL '..(16+l.pass)..'</div><div class="riseHeadline">'..reward[2]..'</div>'
        body=reward[3]..'<br/>'..reward[4]
        f=features[1]
    end
    return html("lr-home",{art=reward and reward[1].."-splash" or "f-"..f[5],
        theme=reward and "passMode" or l.feature==1 and "" or "storyMode",
        still=(l.railOnly or l.stage=="opening" or l.firstHome) and "keep" or "",pass=passTrack(l),entries=table.concat(entries),menu=table.concat(menu),number=shelf,
        timer=f[6]~="" and "ENDS IN   "..f[6] or "LIVE   ·   26.24",title=title,body=body,
        action=reward and "feature:1" or f[11] or "tab:clash",button=reward and "OVERVIEW" or f[10] or "GO TO HUB"})
end

local Profile=require("RejectsProfile")
function Rejects.result(p,...)
    local l=p.lr
    if not l or l.stage~="loading" or l.completed then return false end
    if not Profile.record(l,champs,...) then return false end
    p.played,l.completed=l.played,true
    l.mark=nil
    return true
end
local Shop=require("RejectsLoot")
local Events=require("RejectsEvents")
local Social=require("RejectsSocial")
local pages={profile=Profile,collection=Profile,loot=Shop,store=Shop,
    notes=Events,clash=Events,classic=Events,tactics=Events}
local function page(l)
    return pages[l.tab].draw(l,champs,party,role)
end

local function social(l)
    local rows,online={},0
    for i,f in ipairs(Loot.friends) do
        local joined=l.lobby and l["joined"..f[1]]
        if not l.fold and (not l.onlineOnly or f[4]~="off") then
            rows[#rows+1]=html("lr-friend",{i=i,off=f[4]=="off" and "off" or "",avatar="av-"..f[2],name=f[1],
            status=joined and (l.stage=="loading" and "In Game" or l.search and "In Queue" or "In Lobby") or f[3],tone=joined and "game" or f[4]})
        end
        if f[4]~="off" then online=online+1 end
    end
    return table.concat(rows),online
end

local function gates(l)
    local lane=l.positions[3]
    return html("lr-gates",{role=lane,icon=lane:lower()})
end

local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end

-- The atlas contains 64 sweep angles. Four clipped quadrants share it.
-- Advance transforms independently of document refreshes and input hit testing.
function Rejects.motion(p,u,redrawn)
    local l=p.lr
    if not l or not p.windows[12].open or p.windows[12].min then return end
    if l.found then
        local phase=l.accepted and 0 or math.floor(252*l.found/acceptTime)
        if redrawn or phase~=l.arc then
            for i=0,3 do
                local frame=math.max(0,math.min(63,phase-63*i))
                local x=(frame%8)*360+((i<2) and 180 or 0)
                local y=math.floor(frame/8)*360+((i==1 or i==2) and 180 or 0)
                u.place("arc"..i,-x,-y,1,1)
            end
            l.arc=phase
        end
        if not p.simple and (redrawn or l.found<.45 or l.accepted) then
            local k=.84+.16*ease(l.found/.33)
            if l.accepted then k=1+.065*math.sin(math.pi*math.min(1,l.accepted/.34)) end
            u.place("readyDial",0,0,k,k)
        end
    end
    if l.reveal or (l.accepted and l.accepted>=closeAt) then
        local t=l.reveal or l.accepted-closedAt
        if p.simple then t=.5 end
        local gap=t<0 and 1-ease(1+t/(closedAt-closeAt)) or ease((t-.88)/.54)
        u.place("gateLeft",-640*gap,0,1,1)
        u.place("gateRight",640*gap,0,1,1)
        -- Placement requires positive scales. Park finished effects outside
        -- the monitor so subpixel remnants cannot shine through the draft.
        local k=ease((t+.12)/.34)*(1-ease((t-.72)/.31))
        if k>0 then u.place("gateSeal",0,0,k,k)
        else u.place("gateSeal",-2048,0,1,1) end
        local flare=1-ease(math.abs(t)/.28)
        if flare>0 then u.place("gateLight",0,0,flare,1)
        else u.place("gateLight",-2048,0,1,1) end
        if l.reveal then
            local travel=115*(1-ease((t-.99)/.43))
            u.place("draftBlue",-travel,0,1,1)
            u.place("draftRed",travel,0,1,1)
        end
    end
end

local function found(l)
    if not l.found then return "" end
    local dots={}
    local count=l.accepted and readyCount(l.accepted) or 0
    for i=1,10 do dots[i]='<div class="lrDot '..(i<=count and "on" or "")..'"></div>' end
    return html("lr-found",{headline=count==10 and "MATCH READY" or "MATCH FOUND",
        tone=l.accepted and "ready" or l.found>=acceptTime-3 and "urgent" or "",
        gates=l.accepted and l.accepted>=closeAt and gates(l) or "",seconds=l.accepted and count.."/10" or math.max(0,math.ceil(acceptTime-l.found)),queue=queues[l.queue][1],
        acceptState=l.accepted and "off" or "",acceptLabel=l.accepted and "ACCEPTED" or "ACCEPT",
        declineState=l.accepted and "hidden" or "",dotState=l.accepted and "" or "hidden",dots=table.concat(dots)})
end

local tabs={{"home","REJECTS"},{"classic","CLASSIC"},{"tactics","TACTICS"}}
local icons={{"profile","crest"},{"collection","cards"},{"loot","chest"},{"clash","trophy"},{"store","store"},{"notes","missions"}}
local tips={profile="Profile",collection="Collection",loot="Loot",clash="Clash",store="Store",notes="Patch notes"}
local function client(l)
    local strip,row={},{}
    for _,t in ipairs(tabs) do
        local on=l.tab==t[1] or (t[1]=="home" and (l.tab=="modes" or l.tab=="lobby"))
        strip[#strip+1]=html("lr-tab",{id=t[1],name=t[2],state=on and "on" or ""})
    end
    for _,t in ipairs(icons) do
        row[#row+1]='<div class="lrIcon '..(l.tab==t[1] and "on" or "")..'" data-action="12:tab:'..t[1]..'"><img src="art/lr/nav2-icon-'..t[2]..'.png"/><div class="bar"></div><div class="riseTip">'..tips[t[1]]..'</div></div>'
    end
    local main=l.stage=="loading" and html("lr-reconnect",{queue=queues[l.queue][1],status=l.disconnected and "CONNECTION LOST" or "GAME IN PROGRESS"}) or l.tab=="home" and home(l) or l.tab=="modes" and modes(l) or l.tab=="lobby" and lobby(l) or page(l)
    local rows,online=social(l)
    local queued=l.search~=nil
    return html("lr-client",{coins=l.coins or 160,crystals=string.format("%.1fK",(l.crystals or 141000)/1000),
        flyout=l.stage=="client" and not l.found and Social.draw(l) or "",
        muted=l.muted and "muted" or "",group=l.onlineOnly and "ONLINE" or "GENERAL",
        density=l.compact and "compact" or "",alert=l.notified and "" or '<div class="lrAlert"></div>',
        badge=l.claimed and "" or '<span class="lrBadge">1</span>',main=main,tabs=table.concat(strip),icons=table.concat(row),friends=rows,online=online,
        total=#Loot.friends,modal=l.stage=="loading" and "" or found(l),anim=anims[l.stage] or "",
        playState=queued and "live" or (l.tab=="lobby" or l.tab=="modes") and "off" or "",
        playImg=queued and "nav-play-live" or (l.tab=="lobby" or l.tab=="modes") and "nav-play-off" or "nav-play",
        playLabel=l.stage=="loading" and "IN GAME" or queued and "IN QUEUE" or l.lobby and "PARTY" or "PLAY",
        playSub=queued and string.format("%d:%02d",math.floor(l.search)//60,math.floor(l.search)%60) or "",
        meStatus=l.stage=="loading" and "In Game" or queued and "In Queue" or l.lobby and "In Lobby" or "Online",meTone=l.lobby and "busy" or ""})
end

local function slot(l,key,name,me,turn,lane)
    local id=l.locks[key]
    local hover=me and not id and l.hover
    local art=(id or hover) and '<img src="art/lr/av-'..(id or hover)..'.png"/>' or '<div class="empty"></div>'
    return html("lr-slot",{lane=lane:lower(),state=(turn and "turn" or "")..(me and " me" or ""),art=art,name=name,
        pick=id and role(id).name or hover and role(hover).name.."?" or turn and "Picking..." or "Waiting",done=id and "done" or ""})
end

local function champSelect(l)
    local allies,enemyRows,grid,chat={},{},{},{}
    for i,m in ipairs(party) do
        allies[i]=slot(l,m.me and "me" or i,m.name,m.me,not l.final and not l.locks[m.me and "me" or i],l.positions[i])
    end
    for i,e in ipairs(enemies) do
        enemyRows[i]=slot(l,"e"..i,"Player "..i,false,not l.final and not l.locks["e"..i],roles[i])
    end
    for _,c in ipairs(champs) do
        if not l.filter or c.role:lower()==l.filter then
        local i=#grid+1
        local state=(l.hover==c.id or l.locks.me==c.id) and "on" or taken(l,c.id) and "taken" or ""
        grid[i]=html("lr-tile",{x=((i-1)%5)*122,y=math.floor((i-1)/5)*141,id=c.id,champ=c.id,name=c.name,state=state})
        end
    end
    for _,c in ipairs(l.chat) do
        chat[#chat+1]=c[1] and '<div><b>'..c[1]..':</b> '..c[2]..'</div>' or '<div><i>'..c[2]..'</i></div>'
    end
    local shown=l.locks.me or l.hover
    local c=shown and role(shown)
    local left=l.final and finalTime-(l.t-l.final) or pickTime-l.t
    return html("lr-select",{gates=l.reveal and gates(l) or "",roleFilter=l.filter or "all",myRole=l.positions[3]:lower(),
        remaining=math.max(0,math.ceil(100*left/(l.final and finalTime or pickTime))),splash=l.locks.me and '<img class="lrSplash" src="art/lr/'..c.id..'-splash.jpg"/>' or "",
        phase=l.final and "FINALISATION" or l.locks.me and "WAITING FOR OTHERS" or "CHOOSE YOUR CHAMPION!",
        timer=math.max(0,math.ceil(left)),allies=table.concat(allies),enemies=table.concat(enemyRows),
        gridState=l.locks.me and "hidden" or "",grid=table.concat(grid),
        champ=c and c.name or "",title=c and c.title or "Pick a champion",
        lockState=(l.locks.me or not l.hover) and "off" or "",lockLabel=l.locks.me and "LOCKED IN" or "LOCK IN",
        chat=table.concat(chat)})
end

function Rejects.match(p)
    local l=p.lr
    if not l or l.stage~="loading" then return "" end
    local cards={}
    local ready=true
    for i=1,10 do
        local ally=i<=5
        local key=ally and (party[i].me and "me" or i) or "e"..(i-5)
        local id=l.locks[key]
        local pct=math.min(100,math.floor(l.t*(9+(i*7)%11)))
        if pct<100 then ready=false end
        cards[i]=html("lr-card",{team=ally and "" or "enemy",x=55+((i-1)%5)*238,y=ally and 46 or 379,champ=id,
            i=i,pct=pct,title=role(id).title,flip=l.flips[i] and "flipped" or "",
            lane=(ally and l.positions[i] or roles[i-5]):lower(),name=role(id).name,
            player=ally and party[i].name or enemies[i-5].name,bar=math.floor(206*pct/100)})
    end
    l.ready=ready
    local wait=ready and "Entering The High Street" or "Click a portrait to turn it over"
    return html("lr-loading",{queue=queues[l.queue][1],cards=table.concat(cards),wait=wait})
end

function Rejects.draw(p)
    Rejects.open(p)
    local l=p.lr
    local s=l.stage
    if s=="splash" then return html("lr-splash",{})
    elseif s=="select" then return champSelect(l)
    end
    return client(l)
end

-- `a` is the window-local action. Enter takes the screen's main action.
function Rejects.command(p,a,enter)
    Rejects.open(p)
    local l=p.lr
    local s=l.stage
    if s=="client" then
        local tab=a:match("^tab:(%a+)$")
        local q=tonumber(a:match("^queue:(%d)$"))
        local feature=tonumber(a:match("^feature:(%d+)$"))
        local reward=tonumber(a:match("^reward:(%d+)$"))
        if tab or feature or reward or a=="play" then l.firstHome=nil end
        l.railOnly=a=="older" or a=="newer"
        if a:sub(1,3)~="so:" then l.panel=nil end
        if l.found then
            if a=="accept" or enter then l.accepted=l.accepted or 0
            elseif a=="decline" and not l.accepted then
                l.found=nil
                say(l,nil,"You declined the match.")
            end
        elseif a:sub(1,3)=="so:" then Social.command(l,a:sub(4))
        elseif pages[l.tab] and a:match("^%a%a:") then pages[l.tab].command(l,a,champs,party,role)
        elseif tab then
            if tab=="home" then l.feature,l.shelf,l.pass=1,1,nil end
            l.tab=tab
        elseif feature==0 then l.pass=1
        elseif reward and rewards[reward] then l.pass=reward
        elseif feature and features[feature] then
            l.feature,l.pass=feature,nil
            if feature==1 then l.shelf=1 end
        elseif a=="older" or a=="newer" then l.shelf=((l.shelf or 1)-1+(a=="older" and -1 or 1))%#shelves+1
        elseif a=="modes" and l.tab=="lobby" and not l.search then
            l.lobby,l.tab=nil,"modes"
        elseif a=="play" or a=="ranked" then
            l.tab=l.lobby and "lobby" or "modes"
            if not l.lobby and a=="ranked" then l.queue=3 end
        elseif q and queues[q] and l.tab=="modes" then l.queue=q
        elseif (a=="confirm" or enter) and l.tab=="modes" then enterLobby(l)
        elseif a=="role" and l.tab=="lobby" and not l.search then
            local nextRole
            for i,r in ipairs(roles) do
                if r==l.positions[3] then nextRole=roles[i%#roles+1] break end
            end
            for i,r in ipairs(l.positions) do
                if r==nextRole then
                    l.positions[3],l.positions[i]=r,l.positions[3]
                    say(l,nil,"Swapped with "..party[i].name..".")
                    break
                end
            end
        elseif (a=="find" or enter) and l.tab=="lobby" and not l.search then
            local full=true
            for _,m in ipairs(party) do if not m.me and not l["joined"..m.name] then full=false end end
            if full then l.search=0 end
        elseif a=="cancel" and l.search then l.search=nil end
    elseif s=="select" then
        if l.reveal then return end
        local id=a:match("^hover:(%a+)$")
        local filter=a:match("^filter:(%a+)$")
        if filter and not l.locks.me then
            if filter=="all" then l.filter=nil end
            for _,lane in ipairs(roles) do if lane:lower()==filter then l.filter=filter end end
        elseif id and role(id) and not l.locks.me and not taken(l,id) then l.hover=id
        elseif (a=="lock" or enter) and l.hover and not l.locks.me then lockMine(l) end
    elseif s=="loading" then
        local card=tonumber(a:match("^card:(%d+)$"))
        if a=="reconnect" then p.matchHandoff="minimise"
        elseif card and card>=1 and card<=10 then l.flips[card]=not l.flips[card]
        elseif a=="return" then
            p.matchHandoff="finish"
            l.ready,l.suspended,l.disconnected=nil,nil,nil
            l.lobby,l.found,l.accepted=nil,nil,nil
            l.stage,l.t,l.tab,l.final="client",0,"home",nil
            if l.completed then
                l.tab,l.pfView,l.pfMatch,l.completed="profile",2,1,nil
            end
        end
    end
    l.mark=nil
end

return Rejects
