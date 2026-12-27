-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Scripts/Lua/RejectsProfile.lua
--  Description: Marcel's fictional player record, match history and interactive champion album.
-- =====================================================================================================================

local Profile={}
local skins={seer="Lucky Dip",pylon="Stormchaser",binlid="Golden Lid",kettle="Brewmistress",lollipop="Road Closed"}
local records={
    {412,41,"UNAUTHORISED COLLECTION","Deflect the next hit with a wheelie bin lid. Does not work on bank holidays."},
    {188,53,"FORKLIFT CERTIFIED","Lift an enemy into the air. Put them down somewhere inconvenient."},
    {23,39,"PRIVET PROPERTY","Disappear into a hedge. Your next attack steals the target's loose change."},
    {127,48,"SETT IN HIS WAYS","Burrow under the lane and erupt beneath your nearest critic."},
    {95,51,"BOILING POINT","Whistle to stun nearby enemies. Allies within range gain a biscuit."},
    {87,47,"STANDING CHARGE","Chain lightning between enemies. Damage increases every April."},
    {61,46,"NO RETURN","Mark a strip of pavement. Enemies who stop there are fined twice."},
    {48,56,"ONE HUNDRED AND EIGHTY","Throw three darts. Triple damage if nobody is watching."},
    {33,52,"STOP CHILDREN","Raise your sign to halt incoming projectiles and most sensible adults."},
    {26,42,"LUCKY DIP","Reveal a random bonus. The house takes its cut before you see it."}
}
local matches={
    {1,true,"6 / 3 / 14","32:48","18 min ago",168,"Saved the last tower with 4 HP and a brown bin."},
    {6,false,"1 / 9 / 2","17:06","1 hr ago",93,"A brief power cut. Mostly on our side."},
    {2,false,"2 / 7 / 8","28:14","2 hrs ago",151,"Safety inspection failed. One teammate still on the roof."},
    {5,true,"9 / 2 / 16","36:29","Yesterday",225,"Tea break extended into sudden death."},
    {1,false,"0 / 11 / 3","21:02","Yesterday",80,"Spent eleven minutes walking back to lane."},
    {8,true,"11 / 4 / 9","30:44","2 days ago",201,"Finished on a double. The pub went silent."}
}
local maps={"f-ranked","f-clash","f-street","f-rising","f-volt"}
local lanes={"ALL","TOP","JUNGLE","MID","BOTTOM","SUPPORT"}
local function node(style,x,y,value,op)
    local action=op and ' data-action="12:pf:'..op..'"' or ''
    return '<div class="pf'..style..'" style="left:'..x..'px;top:'..y..'px;"'..action..'>'..value..'</div>'
end
local function img(src,x,y,w,h)
    return '<img src="art/lr/'..src..'" style="left:'..x..'px;top:'..y..'px;width:'..w..'px;height:'..h..'px;"/>'
end
local function menu(l)
    local profile=l.tab=="profile"
    local unlocked=0
    for _ in pairs(l.owned or {}) do unlocked=unlocked+1 end
    local options=profile and {"OVERVIEW","MATCH HISTORY","MASTERY"} or {"CHAMPIONS","FAVOURITES","SKINS"}
    local on=profile and (l.pfView or 1) or (l.album or 1)
    local parts={}
    for i,v in ipairs(options) do
        parts[i]='<div class="riseLink'..(on==i and ' chosen' or '')..'" data-action="12:pf:view'..i..'">'..v..'</div>'
    end
    return '<div class="riseMenu">'..table.concat(parts)..'<div class="riseTime">'..
        (profile and 'EUW   ·   #WR1' or on==3 and (unlocked..' / 5 SKINS') or '10 / 10 OWNED')..'</div></div>'
end
function Profile.record(l,champs,won,id,seconds,k,d,a,cs,blue,red,drakes,enemyDrakes)
    if type(won)~="boolean" then return false end
    local index
    for i,c in ipairs(champs) do if c.id==id then index=i break end end
    if not index then return false end
    local stats={seconds,k,d,a,cs,blue,red,drakes,enemyDrakes}
    for i=1,9 do
        local v=stats[i]
        if type(v)~="number" or v<0 or v>999999 or v%1~=0 then return false end
    end
    local games=l.played or {}
    l.played=games
    if games[1] then games[1][5]="This session" end
    local note=string.format("Team kills   %d - %d      /      Drakes   %d - %d",blue,red,drakes,enemyDrakes)
    table.insert(games,1,{index,won,string.format("%d / %d / %d",k,d,a),
        string.format("%02d:%02d",seconds//60,seconds%60),"Latest",cs,note})
    games[#matches+1]=nil
    return true
end

local function recent(l,i)
    local games=l.played or {}
    return games[i] or matches[i-#games]
end

local function history(l,champs)
    local result={}
    local view=l.pfView or 1
    local picked=l.pfMatch or 1
    for i=1,#matches do
        local m=recent(l,i)
        local c=champs[m[1]]
        local colour=m[2] and " win" or " loss"
        result[i]=node("Match"..colour..(view==2 and picked==i and " current" or ""),486,100+78*(i-1),
            img("av-"..c.id..".png",14,7,54,54)..node("Result",83,9,m[2] and "VICTORY" or "DEFEAT")..
            node("Small",83,34,c.name)..node("Num",243,9,m[3])..node("Small",243,34,"Draft Pick")..
            node("Num",401,9,m[4])..node("Small",401,34,m[5]),"match"..i)
    end
    local head=node("Label",488,68,"RECENT GAMES     /     THE HIGH STREET")
    if view==2 then
        local m=recent(l,picked)
        local c=champs[m[1]]
        return head..table.concat(result)..img(c.id.."-splash.jpg",28,68,428,552)..
            img("shade-b.png",28,212,428,380)..node("Big",54,352,c.name)..
            node("Label",54,412,m[6].." CS     /     "..m[4].."     /     "..c.role)..
            node("Text",54,454,m[7])..node("Button",54,520,"VIEW CHAMPION","show"..m[1])
    end
    return head..table.concat(result)
end
local function overview(l,champs)
    if l.pfView==2 then return history(l,champs) end
    local left=img("ring.png",147,67,198,198)..img("me.png",171,91,150,150)..
        node("Level",210,228,"127")..node("Name",24,261,"Marcel")..
        node("Motto",24,316,"THE UNCOLLECTED")..node("Badge",34,378,img("nav2-crest.png",6,0,66,66)..
        node("Label",88,7,"RANKED SOLO / DUO")..node("Num",88,33,"Tin IV     ·     0 LP"))..
        node("Button",120,503,"CHANGE BACKDROP","map")
    if l.pfView~=3 then return left..history(l,champs) end
    local rows={left,node("Label",488,74,"CHAMPION MASTERY     /     GAMES PLAYED")}
    for n,i in ipairs({1,2,4,5,6,7,8,9,10,3}) do
        local c=champs[i]
        rows[#rows+1]=node("Stat",486,110+46*(n-1),img("av-"..c.id..".png",2,1,38,38)..
            node("Num",52,8,c.name)..'<div class="pfBar" style="width:'..math.floor(records[i][1]*.47)..'px;"></div>'..
            node("Small",398,8,records[i][1].." games"),"show"..i)
    end
    return table.concat(rows)
end
local function album(l,champs)
    if l.pfChamp then
        local i=l.pfChamp
        local c,m=champs[i],records[i]
        return img(c.id.."-splash.jpg",555,0,497,642)..img("shade-l.png",538,0,197,592)..
            node("Button",46,85,"BACK TO COLLECTION","back")..node("Label",46,186,c.role.."   /   "..m[1].." GAMES   /   "..m[2].."% WON")..
            node("Big",46,220,c.name)..node("Label",46,286,l.owned and l.owned[c.id] and ("SKIN   /   "..skins[c.id]) or c.title)..node("Num",46,359,m[3])..
            node("Text",46,397,m[4])..node("Button",46,505,l.pfStars[i] and "REMOVE FAVOURITE" or "ADD FAVOURITE","star")
    end
    local lane=l.pfLane or 1
    local rows={node("Label",23,86,"POSITION"),node("Button narrow",20,502,l.pfAlpha and "SORT  /  A-Z" or "SORT  /  DEFAULT","sort")}
    for n,v in ipairs(lanes) do
        rows[#rows+1]=node("Lane"..(lane==n and " current" or ""),20,129+54*(n-1),
            img(n==1 and "i-g-grid.png" or "party2-"..v:lower()..".png",12,10,26,26)..node("Label",51,10,v),"lane"..n)
    end
    local order={}
    for i,c in ipairs(champs) do
        if (lane==1 or c.role==lanes[lane]) and (l.album~=2 or l.pfStars[i]) and (l.album~=3 or l.owned and l.owned[c.id]) then
            order[#order+1]=i
        end
    end
    if l.pfAlpha then table.sort(order,function(i,j) return champs[i].name<champs[j].name end) end
    for n,i in ipairs(order) do
        local c=champs[i]
        rows[#rows+1]=node("Card",216+(n-1)%5*165,76+((n-1)//5)*250,
            img(c.id.."-card.jpg",0,0,150,205)..img("shade-b.png",0,88,150,117)..
            img("party2-"..c.role:lower()..".png",8,8,26,26)..(l.pfStars[i] and img("nav2-crest.png",109,4,36,36) or "")..
            node("Caption",0,170,l.album==3 and skins[c.id] or c.name)..node("Count",0,201,l.album==3 and c.name or records[i][1].." GAMES"),"show"..i)
    end
    if #order==0 then
        rows[#rows+1]=node("Big",295,245,"Nothing here yet")
        rows[#rows+1]=node("Text",295,325,l.album==3 and "Open a chest in Loot to unlock a skin." or "Try another position or mark a champion as a favourite.")
    end
    return table.concat(rows)
end
function Profile.draw(l,champs)
    l.pfStars=l.pfStars or {[1]=true,[2]=true,[5]=true}
    local profile=l.tab=="profile"
    return '<div class="pfRoot"><img class="lrFeatureArt" src="art/lr/'..(profile and maps[l.pfMap or 1] or "select")..'.jpg"/>'..
        img("shade-b.png",0,0,1052,592)..node("Veil",0,0,"")..(profile and overview(l,champs) or album(l,champs))..menu(l)..'</div>'
end
function Profile.command(l,a,champs)
    local op,arg=a:match("^pf:(%a+)(%d*)$")
    local i=tonumber(arg)
    if op=="view" and i and i>=1 and i<=3 then
        if l.tab=="profile" then l.pfView=i else l.album,l.pfChamp,l.pfLane=i,nil,1 end
    elseif op=="map" then l.pfMap=(l.pfMap or 1)%#maps+1
    elseif op=="match" and matches[i] then l.pfView,l.pfMatch=2,i
    elseif op=="show" and champs[i] then l.tab,l.pfChamp="collection",i
    elseif op=="back" then l.pfChamp=nil
    elseif op=="sort" then l.pfAlpha=not l.pfAlpha
    elseif op=="lane" and lanes[i] then l.pfLane=i
    elseif op=="star" and l.pfChamp then l.pfStars[l.pfChamp]=not l.pfStars[l.pfChamp] end
end
return Profile
