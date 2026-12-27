-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Audience.lua
--  Description: Stage the fictional table chat and the round's spectator wins on the broadcast canvas.
-- =====================================================================================================================

local Audience={}
local names={"Miso","Rio77","Lola","Frost","AshB","Teo","Aiko","Zee","Pip","Lux","Tilly","Beto","Nina",
    "Orbit","Luca","Mango","Sky9","Mint","Faye","Jules","Taz","Rani","Yuki","Pedro","Mo","Roxy","Jin","Dax","Isa"}
local talk={
    open={"gl everyone","first spin here","just got in","anyone on 10?","one more round","here for the vault",
        "hi from Brazil","evening all","all four this time","morning here lol","back again","any pink slips yet?",
        "just watching today","hola chat","where's everyone from","ok who's on 5","joining from Tokyo"},
    reels={"big one up top pls","come on reels","top slot time","put it on payday","no way it lands on 1",
        "give us the rocket","who called that?","let's see it"},
    spin={"slow downnn","one more click","it's flying","here we go","hold on","watch the pointer",
        "calling it now, 2","so close last time","I've got 5","that spin though","this is the one"},
    payday={"SUN","blue this time","heads or tails?","moon please","flip it!","look at the red side"},
    vault={"middle row","top left every time","did anyone follow it?","I lost it lol","bottom right","go for the corner"},
    pink={"straight down!","bounce left","which chute?","that last peg...","love this one","come on pink"},
    blast={"emerald for me","aqua all day","look at that view","gold please","team green","blue blue blue"},
    result={"gg everyone","who got it?","missed by one","called it!","well played","that was close","nice one","GG"}
}

-- Cosmetic variation must not advance the seeded wheel, reel or cabinet draws.
local function pick(a,n)
    a.seed=a.seed*48271%2147483647
    return a.seed%n+1
end

local function label(ui,node,caption,x,y,w,h,px,colour,opacity)
    ui.show(node,true)
    ui.box(node,x+w*.5,y,w,h)
    ui.text(node,caption)
    ui.size(node,px)
    ui.prop(node,"UiText","color",colour)
    ui.prop(node,"UiText","opacity",math.floor(255*opacity+.5)/255)
end

function Audience.bind(h,ui)
    local a={ui=ui,rows={},digits={},palette={
        Vec3(.36,1,.88),Vec3(1,.79,.34),Vec3(1,.61,.82),Vec3(.6,.83,1),Vec3(.77,.72,1)},
        gold=Vec3(1,.84,.39)}
    h.audience=a
    a.white=h.white
    a.players={h.Line7,h.Line8,h.FeedTitle}
    a.prizes={h.Chat,h.HotTag,h.HotText}
    -- Reuse the retired confetti and slip sprites. All are on Board, so
    -- the three amounts share the same pixel grid at every aspect ratio.
    for _,prefix in ipairs({"Spark","Backing","Wager"}) do
        local count=prefix=="Spark" and 16 or 8
        for i=1,count do
            local node=h[prefix..i]
            ui.show(node,false)
            a.digits[#a.digits+1]=node
        end
    end
    ui.show(h.Record,false)
    ui.show(h.FeedButton,false)
end

local function post(s,a,t,phase)
    local pool=talk[phase] or talk.spin
    local id=pick(a,#names)
    while a.rows[1] and (id==a.rows[1].id or a.rows[2] and id==a.rows[2].id) do id=id%#names+1 end
    local index=pick(a,#pool)
    if a.rows[1] and a.rows[1].msg==pool[index] then index=index%#pool+1 end
    local msg=pool[index]
    if phase=="result" and not a.celebrated then
        local r=s.book.receipt
        msg=(r.base*r.factor).."x! gg"
        a.celebrated=true
    elseif phase=="spin" and s.pair.feature and not a.called then
        msg=s.pair.value.."x on "..s.pair.feature.."!"
        a.called=true
    end
    a.rows[3],a.rows[2],a.rows[1]=a.rows[2],a.rows[1],{id=id,msg=msg}
    a.last=t
    a.next=t+1.75+pick(a,145)*.01
end

local left,titleY,titleW,titleH=14,14,112,32
local bodyY,bodyW,bodyH=titleY+titleH+6,276,90
local nameX,messageX=left+12,left+78

function Audience.hitChat(h,x,y)
    if h.log or h.history or x<left then return false end
    if y>=titleY and y<=titleY+titleH then return x<=left+titleW end
    return not h.foldChat and x<=left+bodyW and y>=bodyY and y<=bodyY+bodyH
end

local function chat(s,h,a,visible)
    local t=s.clock
    local phase=s.book.receipt and "result" or s.bonus and (s.bonus.kind or "payday")
        or s.pair.running and "reels" or s.spin.running and "spin" or "open"
    if phase~=a.phase or a.round~=s.book.round then
        a.round,a.phase=s.book.round,phase
        a.called,a.celebrated=false,false
        a.next=t+(phase=="result" and .34 or .77)
    end
    if not a.seed then
        a.seed=(s.book.round*9733+(s.session and s.session.seed or 811)+math.floor(t*1000))%2147483646+1
        for i=3,1,-1 do post(s,a,t-i*2,phase) end
    end
    if t>=a.next then post(s,a,t,phase) end
    local ui=a.ui
    -- Record and TableLabel share the bottom-anchored board. Match the
    -- top-anchored message panel even when the embedded view changes height.
    ui.show(h.Record,visible)
    ui.show(h.TableLabel,visible)
    ui.show(h.FeedButton,visible and not h.foldChat)
    if visible then
        local cy=720-h.height+titleY+titleH*.5
        ui.picture(h.Record,"lockPlate")
        ui.box(h.Record,left+titleW*.5,cy,titleW,titleH)
        label(ui,h.TableLabel,"Live Chat",left,cy,titleW,titleH,17,h.white,1)
        ui.picture(h.FeedButton,"sheet")
        ui.box(h.FeedButton,left+bodyW*.5,bodyY+bodyH*.5,bodyW,bodyH)
        ui.alpha(h.FeedButton,.84)
    end
    local enter=ui.ease((t-a.last)/.29)
    for i=1,3 do
        local sender,message=h["Line"..i],h["Line"..(i+3)]
        if visible and not h.foldChat then
            local row=a.rows[i]
            local reveal=i==1 and ui.ease((enter-.72)/.28) or 1
            local v=reveal*(1-(i-1)*.11)
            local y=bodyY+bodyH*.5+(2-i)*26+(i==1 and 6*(1-reveal) or 26*(1-enter))
            label(ui,sender,names[row.id]..":",nameX,y,62,26,17,a.palette[1+(row.id-1)%5],v)
            label(ui,message,row.msg,messageX,y,left+bodyW-12-messageX,26,17,h.white,v)
        elseif visible then
            ui.show(sender,false)
            ui.show(message,false)
        end
    end
end

local function goldRun(value)
    local run={{key="winGoldGBP",step=15}}
    for c in value:gmatch(".") do
        local comma=c==","
        run[#run+1]={key="winGold"..(comma and "Comma" or c),step=comma and 7 or 15}
    end
    return run
end

-- The type has a baked bevel and a two-pixel extrusion. Keep logical
-- advances tighter than the transparent margins around each letter.
local function money(a,i,row,x,y,opacity,top)
    local ui=a.ui
    local plain=a.prizes[i]
    local gold=row.gold
    if gold then
        ui.show(plain,false)
    else
        label(ui,plain,row.amount,x,y,156,30,18,a.white,opacity)
    end
    for j=1,10 do
        local node=a.digits[(i-1)*10+j]
        local letter=gold and gold[j]
        ui.show(node,letter)
        if letter then
            ui.picture(node,letter.key)
            ui.box(node,x+letter.step*.5,top+y,22,30)
            ui.alpha(node,opacity)
            x=x+letter.step
        end
    end
end

local function leaders(a,r)
    local prize=r.base*r.factor
    local list={}
    -- Fictional audience stakes only. Rank by this round's actual return
    -- multiplier, without treating the viewer's local credits as pounds.
    local start=pick(a,#names)
    local stake=220+pick(a,380)
    for i=1,9 do
        local name=names[1+(start+7*i)%#names]..pick(a,99)
        local value=a.ui.credits(stake*(1+prize)*100)
        list[i]={name=name,amount="\u{a3}"..value,gold=i<=5 and goldRun(value)}
        stake=math.max(1,math.floor(stake*(51+pick(a,29))/100))
    end
    a.wins,a.receipt=list,r
end

function Audience.draw(s,h)
    local a=h.audience
    local ui=a.ui
    local panel=h.log or h.history
    local r=s.book.receipt
    local visible=not panel and not h.guide
    local winners=visible and r and s.rest>=.25 and s.rest<4.15
    ui.show(h.Log,true)
    ui.show(h.LogGlass,panel)
    ui.move(h.Log,panel and 976 or 0,panel and 63 or 0)
    chat(s,h,a,visible)
    if not winners then
        for _,node in ipairs(a.prizes) do ui.show(node,false) end
        if a.scrolling then
            for _,node in ipairs(a.digits) do ui.show(node,false) end
            a.scrolling=false
        end
    end
    if panel then
        if not a.panel then
            label(ui,h.FeedTitle,"",17,26,250,33,16,a.gold,1)
            label(ui,h.Credits,"SHOW CREDITS ONLY",7,280,272,23,15,a.gold,1)
            for i=1,8 do label(ui,h["Line"..i],"",17,58+(i-1)*28,253,28,15,h.white,1) end
        end
        a.panel=true
        return
    end
    a.panel=false
    if not visible then
        for i=1,6 do ui.show(h["Line"..i],false) end
    end
    ui.show(h.Credits,false)
    for _,node in ipairs(a.players) do ui.show(node,winners) end
    if not winners then return end
    if a.receipt~=r then leaders(a,r) end
    a.scrolling=true
    local dt=s.rest-.25
    local v=ui.ease(dt/.21)*ui.ease((3.9-dt)/.23)
    local x=24
    local y=h.height*.46
    local top=720-h.height
    -- Settle on the first and last three names. Recycle each row only
    -- when it has completely faded off the top of the list.
    local step=math.min(6,math.max(0,(dt-.50)/.48))
    local skip=math.floor(step)
    local slide=step-skip
    for i=1,3 do
        local rank=i+skip
        local f=i-slide
        if f<.5 then f,rank=f+3,rank+3 end
        local row=a.wins[rank]
        local opacity=v*ui.ease(math.min(f-.5,3.5-f)*2)
        local cy=y+(f-2)*34
        label(ui,a.players[i],row.name,x,cy,96,30,18,h.white,opacity)
        money(a,i,row,x+89,cy,opacity,top)
    end
end

return Audience
