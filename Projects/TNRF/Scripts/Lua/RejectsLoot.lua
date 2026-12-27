-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Scripts/Lua/RejectsLoot.lua
--  Description: Scrap Emporium and crafting inventory. All unlocks live in Marcel's simulated client session.
-- =====================================================================================================================

local M={}
local items={
    {"seer","Lucky Dip","f-emporium",1350,"Know exactly how much you'll lose."},
    {"pylon","Stormchaser","f-volt",975,"Lightning sold separately."},
    {"binlid","Golden Lid","f-lids",1820,"The council would like it back."},
    {"kettle","Brewmistress","f-kettle",975,"Two sugars. No survivors."},
    {"lollipop","Road Closed","f-street",750,"Follow the diversion. It leads back here."},
}
local function inventory(l)
    if not l.vault then
        l.owned=l.owned or {}
        l.coins=l.coins or 160
        l.crystals=l.crystals or 141000
        l.vault={section=1,choice=1,chests=2,shards={[2]=true,[4]=true}}
    end
    return l.vault
end
local function image(file,cls)
    return '<img class="'..cls..'" src="art/lr/'..file..'"/>'
end
local function button(label,action,style)
    return '<div class="ltAction '..(style or '')..'" data-action="12:lt:'..action..'">'..label..'</div>'
end
local function price(l,i)
    return l.owned[items[i][1]] and 'OWNED' or image("nav2-crystal.png","ltCurrency")..items[i][4]
end
local function shop(l,v,role)
    local out={}
    local labels={"FEATURED","SKINS","PURCHASES"}
    for i,label in ipairs(labels) do
        out[#out+1]='<div class="riseLink '..(v.section==i and "chosen" or "")..'" data-action="12:lt:section:'..i..'">'..label..'</div>'
    end
    local nav='<div class="riseMenu">'..table.concat(out)..'</div><div class="riseTime" data-action="12:tab:loot">MY LOOT  &gt;</div>'
    local choice=v.choice
    local item=items[choice]
    local selected=l.owned[item[1]]
    local rows={}
    local order=v.section==2 and {5,2,4,1,3} or {1,2,3,4,5}
    for _,i in ipairs(order) do
        local t=items[i]
        if v.section~=3 or l.owned[t[1]] then
            rows[#rows+1]='<div class="ltOffer '..(choice==i and "active" or "")..'" data-action="12:lt:inspect:'..i..'">'..
                image(t[3]..'.jpg','ltPicture')..'<div class="ltOfferLabel">'..t[2]..'</div><div class="ltPrice">'..price(l,i)..'</div></div>'
        end
    end
    if #rows==0 then rows[1]='<div class="ltEmpty">No purchases this session. Your bank is delighted.</div>' end
    local label=v.section==1 and "THIS WEEK'S OFFERS" or v.section==2 and "SKINS   /   LOWEST PRICE FIRST" or "YOUR UNLOCKS"
    local action=selected and button("VIEW LOOT","vault") or v.confirm and button("CONFIRM  "..item[4],"buy")..button("CANCEL","cancel","ltCancel") or button("UNLOCK &#160;&#160;&#160;&#160;&#160;&#160;"..price(l,choice),"ask")
    return image(item[3]..'.jpg','ltFeature')..image('shade-l.png','ltShade')..image('shade-b.png','ltFade')..nav..
        '<div class="ltCopy"><div class="ltOver">'..(selected and "IN COLLECTION" or v.confirm and "SPEND BLUE CRYSTALS?" or "SCRAP EMPORIUM")..
        '</div><div class="ltHeading">'..item[2]..'</div><div class="ltOwner">'..role(item[1]).name..'</div>'..
        '<div class="ltDesc">'..item[5]..'</div>'..action..'</div><div class="ltShelf"><div class="ltLabel">'..label..'</div>'..table.concat(rows)..'</div>'
end
local function vault(l,v,role)
    local id=v.shard
    local rows={}
    for i,t in ipairs(items) do
        if v.shards[i] then
            rows[#rows+1]='<div class="ltShard '..(id==i and "active" or "")..'" data-action="12:lt:shard:'..i..'">'..image(t[1]..'-tile.jpg','ltThumb')..'</div>'
        end
    end
    local name,subtitle,art,action
    if id then
        local t=items[id]
        name=t[2]
        subtitle=role(t[1]).name.."   /   Skin shard"
        art=image(t[1]..'-card.jpg','ltCard')
        action=(not l.owned[t[1]] and button("UNLOCK   60","forge") or '')..button("SALVAGE   +25","salvage","ltSalvage")
    else
        name="Scrap Chest"
        subtitle=v.chests>0 and "Contains one skin shard" or "No chests left. Try your skin shards."
        art=image("lt2-vault.png","ltBox")
        action=v.chests>0 and button("OPEN","open") or button("VISIT STORE","shop")
    end
    return image("loading.jpg","ltBackdrop")..'<div class="ltDock"><div class="ltLabel">MATERIALS</div>'..
        '<div class="ltShard '..(not id and "active" or "")..'" data-action="12:lt:chest">'..image("lt2-vault.png","ltThumb")..'<div class="ltQty">'..v.chests..'</div></div>'..
        '<div class="ltShard">'..image("nav2-coin.png","ltGold")..'<div class="ltQty">'..l.coins..'</div></div>'..
        '<div class="ltLabel">SKIN SHARDS</div>'..table.concat(rows)..'<div class="ltHelp">Salvage spare shards for coins or spend 60 to unlock a skin.</div></div>'..
        '<div class="ltForge">'..image('mode2-seal.png','ltSeal')..art..'<div class="ltOver">'..(v.message or "LOOT  /  CRAFTING")..'</div>'..
        '<div class="ltName">'..name..'</div><div class="ltSub">'..subtitle..'</div>'..action..'</div>'
end
function M.draw(l,champs,party,role)
    local v=inventory(l)
    return '<div class="ltRoot">'..(l.tab=="loot" and vault(l,v,role) or shop(l,v,role))..'</div>'
end
function M.command(l,a)
    local v=inventory(l)
    local op,n=a:match("^lt:(%a+):?(%d*)$")
    local i=tonumber(n)
    if l.tab=="store" then
        local item=items[v.choice]
        local ask=v.confirm
        v.confirm=nil
        if op=="section" and i and i>=1 and i<=3 then
            v.section=i
            if i==1 then v.choice=1 elseif i==2 then v.choice=5 end
            if i==3 then
                for k,t in ipairs(items) do if l.owned[t[1]] then v.choice=k break end end
            end
        elseif op=="inspect" and items[i] then v.choice=i
        elseif op=="ask" and not l.owned[item[1]] then v.confirm=v.choice
        elseif op=="buy" and ask==v.choice and not l.owned[item[1]] and l.crystals>=item[4] then
            l.crystals=l.crystals-item[4]
            l.owned[item[1]]=true
        elseif op=="vault" then l.tab="loot" end
    elseif l.tab=="loot" then
        v.message=nil
        if op=="shop" then l.tab="store"
        elseif op=="shard" and v.shards[i] then v.shard=i
        elseif op=="chest" then v.shard=nil
        elseif op=="open" and v.chests>0 and not v.shard then
            v.shard=v.chests==2 and 3 or 1
            v.chests=v.chests-1
            v.shards[v.shard]=true
            v.message="NEW SKIN SHARD"
        elseif v.shard then
            local id=items[v.shard][1]
            if op=="forge" and not l.owned[id] then
                if l.coins<60 then v.message="NOT ENOUGH COINS" return end
                l.coins=l.coins-60
                l.owned[id]=true
                v.message=items[v.shard][2]:upper().." UNLOCKED"
            elseif op=="salvage" then
                l.coins=l.coins+25
                v.message="SALVAGED   +25 COINS"
            else return end
            v.shards[v.shard]=nil
            v.shard=nil
        end
    end
end
return M
