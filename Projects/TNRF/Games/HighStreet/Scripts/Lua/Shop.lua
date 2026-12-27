-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Shop.lua
--  Description: Trade gear, combine components and present the Guild Exchange in a running arena.
-- =====================================================================================================================

local Sound=require("Sound")
local refs=require("ShopRefs")
local Shop={}
local items={}
Shop.items=items
local function item(name,price,ad,hp,mana,haste,flavour,a,b,effect,stack)
    local id=#items+1
    local boot=id>=19 and id<=23
    local stats={}
    if ad>0 then stats[#stats+1]="+"..ad.." damage" end
    if hp>0 then stats[#stats+1]="+"..hp.." HP" end
    if mana>0 then stats[#stats+1]="+"..mana.." mana" end
    if haste>0 then stats[#stats+1]="-"..haste.." ms per hit" end
    if boot then stats[#stats+1]=id==19 and "+5% move" or id==20 and "+11% move" or "+7% move" end
    if stack then stats[#stats+1]="Consumable   Limit "..stack end
    items[id]={name=name,price=price,ad=ad,hp=hp,mana=mana,haste=haste,flavour=flavour,
        effect=effect,stack=stack,boot=boot,starter=id>=37,active=stack~=nil or (id>=33 and id<=36),unique=id>=13 and not stack,
        stats=table.concat(stats,"   "),parts={a,b},icon=refs.icons[#items+1]}
end

item("Rusty Scraper",350,6,0,0,0,"One previous owner. Several fingers.")
item("Lunch Tray",350,0,80,0,0,"Still has gravy on it.")
item("Flexitime",300,0,0,0,16,"Stolen from payroll.")
item("Rubber Mallet",450,4,40,0,0,"For delicate conversations.")
item("Blue Slush",250,0,0,75,0,"Seven flavours of blue.")
item("Hi-Vis Hat",400,0,45,0,10,"Visible from the Moon.")
item("Kerb Cutter",950,15,0,0,10,"Cuts costs. Also kerbs.",1,1)
item("Riot Lid",950,0,185,0,10,"Wheelie bin sold separately.",2,2)
item("Night Shift",850,4,0,0,40,"No breaks until dawn.",3,3)
item("Chief Persuader",1050,13,95,0,0,"Resolves most disputes.",4,1)
item("Civic Tonic",800,0,100,120,0,"May contain Worcester sauce.",5,2)
item("Foreman",950,0,120,0,32,"Inspect the site from a safe distance.",6,3)
item("Final Notice",2450,32,0,0,55,"Payment due yesterday.",7,9)
item("Fortress Permit",2400,0,395,0,55,"Planning committee approved.",8,12)
item("Overtime",2100,14,0,0,90,"A full week in a single swing.",9,9)
item("Demolition Order",2500,30,245,0,0,"Objections closed.",10,10)
item("Severn Reserve",2100,0,270,270,0,"Bottled upstream. Probably.",11,11)
item("Union Standard",2350,18,275,0,45,"United we stand. Mostly.",12,10)

item("Work Boots",300,0,0,0,0,"Council issue. Both left.",nil,nil,"Upgrade into one pair of boots.")
item("Winged Steps",900,0,45,0,10,"Clock out at speed.",19,6,"Slows are 30% weaker.")
item("Steel Toes",1000,0,85,0,0,"Certified against falling anvils.",19,2,"Champion attacks deal 6% less.")
item("Hex Walkers",950,0,0,80,0,"Enchanted on the night shift.",19,5,"Basic spells recharge 8% faster.")
item("Spike Soles",1000,6,0,0,30,"Banned from the leisure centre.",19,1,"Faster basic attacks.")
item("Health Potion",50,0,0,0,0,"Cherry cough syrup.",nil,nil,"Heal 120 over 12s. Shared 15s cooldown.",3)
item("Mana Potion",50,0,0,0,0,"Industrial strength squash.",nil,nil,"Gain 90 mana in 12s. Shared 15s CD.",3)
item("Stealth Ward",60,0,0,0,0,"The neighbourhood watch.",nil,nil,"Hidden camera for 105s. Two active.",2)
item("Control Ward",75,0,0,0,0,"CCTV for your CCTV.",nil,nil,"Reveals wards for 240s. One active.",2)
item("Blood Bond",2600,25,95,0,20,"Red ink only.",7,10,"Attacks heal 10% vs champions, 4% vs units.")
item("Cold Snap",2550,19,230,0,10,"Gritters on strike.",10,8,"Slow a champion 22% for 1.2s. 5s CD.")
item("Second Heart",2450,0,320,100,10,"One spare per household.",8,11,"Below 30% HP shield 145 for 3s. 75s CD.")
item("Static Ledger",2300,8,110,190,35,"Charged by the page.",11,9,"Spell hits on champs give 30 mana. 4s CD.")
item("Storm String",2500,16,0,0,65,"Thunder on demand.",7,9,"Every fourth attack adds 42 damage.")
item("Parish Bell",2350,0,275,0,38,"Visiting hours extended.",8,12,"Heal allies within 8m for 115. 75s CD.")
item("Stolen Time",2250,0,180,120,30,"Time off in lieu.",11,12,"Reduce Q/W/E cooldowns by 3s. 65s CD.")
item("Cinder Cape",2350,12,200,0,30,"Keep away from the bins.",10,12,"Hit enemies within 5m for 95. 50s CD.")
item("Guiding Light",2200,0,270,120,10,"Follow the diversion.",11,8,"Allies in 8m move 18% faster for 3s. 60s CD.")

item("Apprentice Blade",450,7,45,0,0,"The sharp end of probation.")
item("Crossing Guard",450,0,110,0,8,"Stops traffic. Occasionally swords.")
item("Clerk's Signet",450,3,35,80,0,"One ring to stamp them all.")

local function home(s)
    return s.hp<=0 or (s.x-(s.padX or s.spawnX))^2+(s.z-(s.padZ or s.spawnZ))^2<=4.15^2
end
Shop.atFountain=home

local function totals(slots,extra,mask)
    local ad,hp,mp,haste=0,0,0,0
    if extra then ad,hp,mp,haste=extra.ad,extra.hp,extra.mana,extra.haste end
    for index,id in ipairs(slots) do
        if not mask or mask & (1<<index)==0 then
            local i=items[id]
            ad,hp,mp,haste=ad+i.ad,hp+i.hp,mp+i.mana,haste+i.haste
        end
    end
    return math.min(60,ad),math.min(650,hp),math.min(300,mp),math.min(150,haste)
end

Shop.totals=totals

local function capped(m,item,mask)
    local ad,hp,mp,haste=totals(m.slots,item,mask)
    return ad<=m.ad and hp<=m.hp and mp<=m.mp and haste<=m.haste
end

local function equip(s,slots)
    local m=s.shop
    local ad,hp,mp,haste=totals(slots)
    local maxHp,maxMana=s.maxHp+hp-m.hp,s.maxMana+mp-m.mp
    s.attackDamage=s.attackDamage+ad-m.ad
    s.attackPeriod=s.attackPeriod+(m.haste-haste)/1000
    s.hp,s.mana=s.hp*maxHp/s.maxHp,s.mana*maxMana/s.maxMana
    s.maxHp,s.maxMana=maxHp,maxMana
    m.ad,m.hp,m.mp,m.haste,m.slots=ad,hp,mp,haste,slots
end

-- Credit each component at most once, including repeated ingredients.
local function match(slots,id,skip)
    for i,v in ipairs(slots) do
        if i~=skip and v==id then return i end
    end
end

-- The tree and checkout consume the same slot masks. Each owned parent
-- replaces its entire branch. Loose ingredients can only pay for one node.
local function plan(m,id,tree)
    local key=tree and "recipe" or "quote"
    local p=m[key]
    if not p then
        p={remaining={},consume={},nodes={}}
        m[key]=p
    end
    local nodes,consume,remaining=p.nodes,p.consume,p.remaining
    local preferred=tree and m.preferred or 0
    local used,done=0,0
    nodes[1]=id
    for i=2,7 do
        local parent=nodes[i//2]
        nodes[i]=parent and items[parent].parts[1+i%2]
    end
    for depth=0,2 do
        for pass=1,2 do
            for i=1<<depth,(2<<depth)-1 do
                local flag=1<<i
                local key=nodes[i]
                if key and ((preferred & flag~=0)==(pass==1)) then
                    consume[i]=0
                    if done & (1<<(i//2))~=0 then
                        done=done | flag
                    elseif i>1 or items[id].unique then
                        for slot,held in ipairs(m.slots) do
                            if held==key and used & (1<<slot)==0 then
                                consume[i]=1<<slot
                                used=used | consume[i]
                                done=done | flag
                                break
                            end
                        end
                    end
                end
            end
        end
    end
    for i=7,1,-1 do
        local key=nodes[i]
        if key then
            local item=items[key]
            if done & (1<<i)~=0 then
                remaining[i]=0
            elseif item.parts[1] then
                local left,right=i*2,i*2+1
                consume[i]=consume[left] | consume[right]
                remaining[i]=item.price-items[item.parts[1]].price-items[item.parts[2]].price
                    +remaining[left]+remaining[right]
            else
                remaining[i]=item.price
            end
        end
    end
    p.done=done
    return p
end

function Shop.quote(s,id)
    local p=plan(s.shop,id,false)
    return p.remaining[1],p.consume[1]
end

local function checkout(s,id,node,cart)
    local m=cart or s.shop
    local p=plan(m,node and m.tree[1] or id,node~=nil)
    local i=node or 1
    local price,mask=p.remaining[i],p.consume[i]
    local item=items[id]
    local stack=item.stack and match(m.slots,id)
    local blocked
    if p.done & (1<<i)~=0 then blocked="Owned"
    elseif not home(s) then blocked="Return to the fountain"
    elseif stack and m.counts[stack]>=item.stack then blocked="Stack full"
    elseif #m.slots>=6 and mask==0 and not stack then blocked="Inventory full"
    elseif not item.stack and not item.boot and not item.effect and capped(m,item,mask) then blocked="Stat limit reached"
    elseif s.gold<price then blocked=math.ceil(price-s.gold).." gold short" end
    if item.starter then
        for _,held in ipairs(m.slots) do
            if items[held].starter then blocked="One starting item" end
        end
    end
    if item.boot then
        for slot,held in ipairs(m.slots) do
            if items[held].boot and held~=id and mask & (1<<slot)==0 then blocked="One pair of boots" end
        end
    end
    return price,mask,blocked
end

-- Bot orders contain only permanent equipment. Check the same recipe, caps,
-- slots, gold and location as the player's purchase before replacing a part.
function Shop.botPrice(u,id,slot)
    local cart=u.cart or {}
    u.cart=cart
    cart.slots=u.items
    cart.ad,cart.hp,cart.mp,cart.haste=totals(u.items)
    local price,mask,blocked=checkout(u,id,nil,cart)
    if blocked then return nil,blocked=="Stat limit reached" end
    if mask~=(u.items[slot] and 1<<slot or 0) then return nil end
    return price
end

local function transact(s,slots,cost,counts)
    local m=s.shop
    m.undo={slots=m.slots,counts=m.counts,cost=cost,root=m.root,preferred=m.preferred,previous=m.undo}
    m.counts=counts
    -- Bound history even if the player repeatedly trades at the fountain.
    local tail=m.undo
    for i=1,15 do
        if not tail.previous then break end
        tail=tail.previous
    end
    tail.previous=nil
    m.selectedSlot,m.lastNode=nil,nil
    s.gold=s.gold-cost
    equip(s,slots)
    m.dirty=true
end

function Shop.buy(s,id,node)
    local m=s.shop
    if not items[id] or (node and m.tree[node]~=id) then return false end
    local price,mask,blocked=checkout(s,id,node)
    if blocked then return false end
    local nextSlots,counts={},{}
    local stack=items[id].stack and match(m.slots,id)
    for i,v in ipairs(m.slots) do
        if mask & (1<<i)==0 then
            nextSlots[#nextSlots+1]=v
            counts[#nextSlots]=(m.counts[i] or 1)+(stack==i and 1 or 0)
        end
    end
    if not stack then
        nextSlots[#nextSlots+1]=id
        counts[#nextSlots]=1
    end
    transact(s,nextSlots,price,counts)
    Sound.play(s,items[id].price>=2000 and "Forge" or "Bought",.27,.08)
    if node then m.preferred=(m.preferred or 0) | (1<<node) end
    return true
end

local function removeOne(m,index)
    local slots,counts={table.unpack(m.slots)},{table.unpack(m.counts)}
    if counts[index]>1 then counts[index]=counts[index]-1
    else table.remove(slots,index) table.remove(counts,index) end
    return slots,counts
end

function Shop.consume(s,index)
    local m=s.shop
    local item=items[m.slots[index]]
    if not item or not item.stack then return false end
    m.slots,m.counts=removeOne(m,index)
    m.undo,m.selectedSlot,m.lastNode,m.dirty=nil,nil,nil,true
    return true
end

function Shop.sell(s,index)
    local m=s.shop
    local id=m.slots[index]
    if not home(s) or not id then return false end
    local slots,counts=removeOne(m,index)
    transact(s,slots,-(items[id].price*7//10),counts)
    Sound.play(s,"Sold",.23,.08)
    return true
end

function Shop.undo(s)
    local m=s.shop
    local undo=m.undo
    if not undo or not home(s) or s.gold+undo.cost<0 then return false end
    Sound.play(s,"Cancel",.17,.08)
    s.gold=s.gold+undo.cost
    m.counts=undo.counts
    equip(s,undo.slots)
    if m.root==undo.root then m.preferred=undo.preferred end
    m.undo,m.selectedSlot,m.dirty=undo.previous,nil,true
    return true
end

function Shop.start(s)
    local m={open=false,slots={},counts={},selected=1,ad=0,hp=0,mp=0,haste=0,dirty=true,
        tab=1,query="",grid={},offers={},tree={},upgrades={}}
    s.shop=m
    if not rm.scene or not rm.scene.findByGuid(refs.Canvas) then return end
    m.ui={}
    for key,id in pairs(refs) do
        if type(id)=="string" then m.ui[key]={object=assert(rm.scene.findByGuid(id),"Missing shop "..key)} end
    end
    m.enabled,m.disabled=Vec3(.015,.19,.18),Vec3(.032,.054,.07)
end

local function selectItem(m,id,index)
    m.lastNode=nil
    if not id then return end
    if m.root~=id then m.preferred=0 end
    m.root,m.node=id,nil
    m.selected,m.selectedSlot,m.dirty=id,index,true
end

local builds={
    binlid={14,35,30},forklift={16,30,35},hedge={13,28,16},badger={16,28,29},kettle={17,34,33},
    pylon={31,34,13},warden={13,29,32},dart={32,15,28},lollipop={18,33,36},seer={17,36,31}
}
local roles={"Burst damage","Front line","Rapid attacks","Bruiser","Sustain","Team fights"}
local titles={"Sharpen your hits","Hold the line","Attack faster","Trade up close","Keep casting","Lead the charge"}
local extras={
    {"Life steal","Recover on hit"},{"Control","Slow a pursuer"},{"Survival","Survive a burst"},
    {"Mana sustain","Recover on hit"},{"Fourth strike","Keep attacking"},{"Team healing","Regroup and heal"},
    {"Spell haste","Cast again sooner"},{"Area damage","Fight in a crowd"},{"Team speed","Lead a chase"}
}
for i,info in ipairs(extras) do roles[15+i],titles[15+i]=info[1],info[2] end
local finals={13,14,15,16,17,18,28,29,30,31,32,33,34,35,36}
local commons={19,24,26,7,10,11,12,8}
local rails={{1,2,3,4,5,6},{24,25,26,27,19,20}}
local filters={"All","Damage","Defence","Boots","Supplies","Actives"}
local keys={"1","2","3","5","6","7"}
local pageSize=18
local index={}
for id,item in ipairs(items) do
    local tags=(item.starter and " starter starting" or "")..(item.boot and " boots" or "")..(item.active and " active" or "")
        ..(id>=24 and id<=27 and " supplies" or "")..(item.hp>0 and " health defence" or "")
    index[id]=(item.name.." "..item.stats.." "..(item.effect or "")..tags):lower()
end
local function filtered(m) return m.query~="" or m.tab==2 end
local function accepts(id,item,category)
    if category==2 then return item.ad>0 end
    if category==3 then return item.hp>0 end
    if category==4 then return item.boot end
    if category==5 then return id>=24 and id<=27 end
    if category==6 then return item.active end
    return true
end
local treeX={732,651,813,611,691,773,853}
local treeY={93,176,176,245,245,245,245}
local letters={}
for i=65,90 do letters[#letters+1]=string.char(i) end

local starters={binlid=38,forklift=38,lollipop=38,pylon=39,kettle=39,seer=39}
local openings={[37]={37,38,39,24,26},[38]={38,37,39,24,26},[39]={39,37,38,24,26}}

local function purchases(s,m,order)
    local gear,boots,finished=false,false,false
    for _,id in ipairs(m.slots) do
        local it=items[id]
        if not it.stack then gear=true end
        if it.boot then boots=true end
        if it.unique and not it.boot and not it.starter then finished=true end
    end
    if not gear and (s.time or 0)<180 then
        local id=starters[s.champion] or 37
        m.common="STARTING ITEMS     /     "..items[id].name.." recommended"
        return openings[id]
    end
    m.common="COMMONLY BUILT"
    if finished then return commons end
    local goal=m.goal or order[1]
    local part=items[goal].parts[1]
    local nextId=not (match(m.slots,part) or match(m.slots,items[goal].parts[2])) and part or not boots and 19 or goal
    m.common="NEXT BUY     /     "..items[nextId].name
    return commons,nextId
end

local function layout(s)
    local m=s.shop
    local order=builds[s.champion] or builds.hedge
    local list=m.grid
    for i=#list,1,-1 do list[i]=nil end
    if filtered(m) then
        local total=0
        local offset=((m.page or 1)-1)*pageSize
        for id,item in ipairs(items) do
            if accepts(id,item,m.category) and index[id]:find(m.query,1,true) then
                total=total+1
                if total>offset and total<=offset+pageSize then list[#list+1]=id end
            end
        end
        m.total,m.pages=total,math.max(1,math.ceil(total/pageSize))
    elseif m.tab==3 then
        for i,id in ipairs(order) do
            local a,b=table.unpack(items[id].parts)
            list[i],list[i+3],list[i+6]=id,a,b
            list[i+9],list[i+12]=items[a].parts[1],items[a].parts[2]
            list[i+15],list[i+18]=items[b].parts[1],items[b].parts[2]
        end
    else
        for i=1,3 do m.offers[i]=nil end
        for n=1,#finals+3 do
            local id=order[n] or finals[n-3]
            local _,mask=Shop.quote(s,id)
            if not match(list,id) and not match(m.slots,id) and not capped(m,items[id],mask) then
                list[#list+1]=id
                m.offers[#list]=id
                if #list==3 then break end
            end
        end
        for i=1,3 do list[i]=nil end
        local options,suggestion=purchases(s,m,order)
        if suggestion then list[#list+1]=suggestion end
        for _,id in ipairs(options) do
            if #list==8 then break end
            if not match(list,id) and not (items[id].boot and match(m.slots,id)) then list[#list+1]=id end
        end
    end
    local tree=plan(m,m.root or m.selected,true).nodes
    m.tree=tree
    local count=0
    for i,item in ipairs(items) do
        if item.parts[1]==tree[1] or item.parts[2]==tree[1] then
            count=count+1
            m.upgrades[count]=i
        end
    end
    for i=count+1,6 do m.upgrades[i]=nil end
end

local function cards(m) return m.query=="" and m.tab==1 end
local function gridPos(m,i)
    if cards(m) then return 84+(i-1)*58,367 end
    if m.tab==3 and m.query=="" then
        local col=(i-1)%3
        if i<=3 then return 128+158*col,117 end
        if i<=9 then return 100+158*col+(i>6 and 56 or 0),193 end
        return 100+158*col+56*(((i-10)//3)%2),278+78*((i-10)//6)
    end
    return 96+78*((i-1)%6),129+105*((i-1)//6)
end

local function hit(m,x,y)
    if x>=10 and x<53 and y>=56 and y<446 and (y-56)%65<57 then
        return rails[m.bank or 1][1+(y-56)//65]
    end
    if cards(m) and y>=117 and y<333 and x>=78 and x<542 and (x-78)%158<148 then
        local i=1+(x-78)//158
        return m.offers[i],nil,i
    end
    for i,id in ipairs(m.grid) do
        local a,b=gridPos(m,i)
        if x>=a-3 and x<a+47 and y>=b-3 and y<b+68 then return id,i end
    end
    if x>=579 and x<873 and (x-579)%49<39 and y>=45 and y<84 then return m.upgrades[1+(x-579)//49] end
    for i=1,7 do
        local half=i==1 and 26 or 21
        if math.abs(x-treeX[i])<half and y>=treeY[i] and y<treeY[i]+half*2+17 then return m.tree[i],nil,nil,i end
    end
end

local function resetFocus(m)
    m.cell,m.card,m.hover,m.hoverNode,m.lastNode=nil,nil,nil,nil,nil
    m.dirty=true
end

local function turnPage(m,dir)
    m.page=math.max(1,math.min(m.pages or 1,(m.page or 1)+dir))
    resetFocus(m)
end

function Shop.input(s,p)
    if not s.shop then Shop.start(s) end
    local m=s.shop
    if not m.ui then return false end
    local input=rm.input
    local down=p and p.down or false
    local click=down and not m.down
    m.down=down
    local right=input.wasMousePressed("Right")
    local press=input.wasKeyPressed
    if input.isKeyDown("Tab") or press("Escape") then
        local was=m.open
        m.open,m.typing,m.lastNode=false,false,nil
        return was
    end
    if m.open and press("Slash") then
        m.typing,m.dirty=true,true
    elseif m.typing then
        local old=m.query
        if press("Backspace") then m.query=m.query:sub(1,-2)
        elseif press("Enter") then m.typing=false m.dirty=true
        elseif #old<30 then
            for _,key in ipairs(letters) do
                if press(key) then m.query=old..key:lower() break end
            end
            if press("Space") then m.query=old.." " end
        end
        if m.query~=old then
            m.page=1
            resetFocus(m)
            return true
        end
    elseif press("P") then
        m.open,m.dirty=not m.open,true
        if not m.open then m.lastNode=nil return true end
        if not m.visited then
            m.selected=#m.slots==0 and (s.time or 0)<180 and (starters[s.champion] or 37) or (builds[s.champion] or builds.hedge)[1]
            m.visited=true
        end
    end
    local height=math.max(720,math.ceil(944/s.aspect))
    local x,y=-1,-1
    if p then x,y=p.x*height*s.aspect*.5+456,288-p.y*height*.5 end
    local fit=height/(s.hud and s.hud.h or height)
    local dx,dy=(x-456)/fit-184,(y-288-height*.5)/fit+80+(s.hud and s.hud.kitLift or 0)
    if (click or right) and dx>=0 and dx<84 and dy>=0 and dy<56 then
        local index=dx//28+3*(dy//28)+1
        m.open,m.typing,m.dirty,m.visited=true,false,true,true
        selectItem(m,m.slots[index],index)
        return true
    end
    if not m.open then return false end
    s.hover,s.heldMove,s.armed=nil,false,nil
    if s.hud then s.hud.cursor,s.hud.tip=false,nil end
    if filtered(m) and not m.typing then
        local wheel=input.mouseWheel and x>=66 and x<552 and y>=92 and y<=442 and select(2,input.mouseWheel()) or 0
        if wheel~=0 or press("PageDown") or press("PageUp") then
            turnPage(m,(wheel<0 or press("PageDown")) and 1 or -1)
            return true
        end
    end
    local hover,cell,card,node=hit(m,x,y)
    if cell~=m.cell or card~=m.card or hover~=m.hover or node~=m.hoverNode then
        m.cell,m.card,m.hover,m.hoverNode,m.dirty=cell,card,hover,node,true
    end
    if click or right then
        m.typing,m.dirty=false,true
        -- Duplicate ingredients are distinct targets, even when they share an item ID.
        local target=node or (card and 10+card) or (cell and 20+cell)
            or (hover and (x<59 and 50 or 80)+hover)
        local double=click and target and m.lastNode==target and m.lastItem==hover
            and s.time and s.time<=m.clickUntil
        m.lastNode=nil
        if hover and node then
            m.root,m.node,m.selected,m.selectedSlot=m.tree[1],node,hover,nil
            if right or double then
                Shop.buy(s,hover,node)
            elseif s.time then
                m.lastNode,m.lastItem,m.clickUntil=target,hover,s.time+.35
            end
        elseif hover then
            if match(finals,hover) then m.goal=hover end
            selectItem(m,hover)
            if right or double then Shop.buy(s,hover)
            elseif s.time then m.lastNode,m.lastItem,m.clickUntil=target,hover,s.time+.35 end
        elseif click and x>=860 and x<=907 and y>=4 and y<43 then m.open=false
        elseif click and x>=66 and x<552 and y>=4 and y<44 then
            m.tab,m.query=1+(x-66)//162,""
            m.category,m.page=1,1
            resetFocus(m)
        elseif click and x>=3 and x<59 and (y>=454 and y<506 or y>=15 and y<46) then
            m.bank=3-(m.bank or 1)
            resetFocus(m)
        elseif click and x>=379 and x<407 and y>=55 and y<85 and m.query~="" then
            m.query,m.page="",1
            resetFocus(m)
        elseif click and x>=77 and x<407 and y>=55 and y<85 then
            m.typing=true
        elseif click and filtered(m) and x>=78 and x<542 and y>=92 and y<117 then
            m.category,m.page=1+(x-78)//78,1
            resetFocus(m)
        elseif click and filtered(m) and y>=414 and y<442 and (x>=78 and x<165 or x>=455 and x<542) then
            turnPage(m,x<165 and -1 or 1)
        elseif x>=78 and x<336 and y>=463 and y<502 then
            local i=1+(x-78)//43
            if right then Shop.sell(s,i)
            elseif m.slots[i] then selectItem(m,m.slots[i],i)
            else m.selectedSlot=nil end
        elseif click and y>=465 and y<499 and x>=345 and x<439 then Shop.sell(s,m.selectedSlot)
        elseif click and y>=465 and y<499 and x>=445 and x<539 then Shop.undo(s)
        elseif click and x>=575 and x<889 and y>=466 and y<502 then Shop.buy(s,m.selected,m.node) end
    end
    return true
end

local function set(n,component,key,v)
    if n[key]~=v then n.object:setProperty(component,key,v) n[key]=v end
end
local function text(n,label) set(n,"UiText","text",label) end
local function show(n,on)
    if n.active~=on then n.object.active=on n.active=on end
end
local function picture(n,id)
    show(n,id~=nil)
    if id then set(n,"UiImage","texture",items[id].icon) end
end
local function move(n,x,y)
    set(n,"UiRect","x",x)
    set(n,"UiRect","y",y)
end

local function highlight(n,m,i)
    show(n,i~=nil)
    if i then
        local x,y=gridPos(m,i)
        move(n,x-2,y-2)
    end
end

local function cost(s,id)
    if items[id].unique and match(s.shop.slots,id) then return "Owned" end
    return tostring((Shop.quote(s,id)))
end

local labels={"Title","Value","Role","Note","Hint","Offer","Card"}
local function pageControls(m,ui)
    local browsing=filtered(m)
    local category=m.category or 1
    local page=m.page or 1
    for i,caption in ipairs(filters) do
        local chip=ui["FilterBox"..i]
        local label=ui["Filter"..i]
        show(chip,browsing)
        show(label,browsing)
        if browsing then
            set(chip,"UiPanel","color",i==category and m.enabled or m.disabled)
            text(label,caption)
        end
    end
    show(ui.FilterBar,browsing)
    if browsing then move(ui.FilterBar,78+(category-1)*78,115) end
    local previous=browsing and page>1
    local more=browsing and page<m.pages
    show(ui.PreviousBox,previous)
    show(ui.Previous,previous)
    show(ui.MoreBox,more)
    show(ui.More,more)
    text(ui.Previous,"<  PREV")
    text(ui.More,"NEXT  >")
    text(ui.Page,browsing and (m.total==0 and "NO ITEMS FOUND" or
        (m.total..(m.total==1 and " item" or " items")..(m.pages>1 and ("    /    Page "..page.." of "..m.pages) or ""))) or "")
end

local function slotInfo(s,m,ui)
    for i=1,6 do
        local id=m.slots[i]
        if id then
            local active=items[id].active
            local remaining=math.ceil((s.itemReady and s.itemReady[id] or 0)-(s.time or 0))
            local cooldown=remaining>0
            local count=m.counts and m.counts[i] or 1
            show(ui["Veil"..i],cooldown)
            show(ui["KeyPlate"..i],active and not cooldown or false)
            text(ui["Hotkey"..i],active and not cooldown and keys[i] or "")
            text(ui["BagKey"..i],active and keys[i] or "")
            text(ui["BagCount"..i],count>1 and tostring(count) or "")
            text(ui["Count"..i],count>1 and not cooldown and tostring(count) or "")
            text(ui["Timer"..i],cooldown and tostring(remaining) or "")
        end
    end
end

-- Remember a kit icon's authored layout so it can be rescaled onto the HUD's squares.
local function capture(obj,out)
    local e={obj=obj}
    if obj:hasComponent("UiRect") then
        e.x,e.y=obj:getProperty("UiRect","x"),obj:getProperty("UiRect","y")
        e.w,e.h=obj:getProperty("UiRect","width"),obj:getProperty("UiRect","height")
    end
    if obj:hasComponent("UiText") then e.size=obj:getProperty("UiText","size") end
    out[#out+1]=e
    for _,c in ipairs(obj:getChildren()) do capture(c,out) end
    return out
end

local function fitKit(parts,fit,y)
    local r=function(n) return math.floor(n*fit+.5) end
    for i,e in ipairs(parts) do
        if e.x then
            e.obj:setProperty("UiRect","x",r(e.x))
            e.obj:setProperty("UiRect","y",i==1 and r(y) or r(e.y))
            e.obj:setProperty("UiRect","width",r(e.w))
            e.obj:setProperty("UiRect","height",r(e.h))
        end
        if e.size then e.obj:setProperty("UiText","size",r(e.size)) end
    end
end

function Shop.update(s)
    local m=s.shop
    if not m then return end
    if not home(s) then m.undo=nil end
    if not m.ui then return end
    local ui=m.ui
    local height=math.max(720,math.ceil(944/s.aspect))
    local near=home(s)
    set(ui.Canvas,"UiCanvas","referenceHeight",height)
    show(ui.Window,m.open)
    local lift=s.hud and s.hud.kitLift or 0
    -- Inside TNRF the HUD canvas is shorter than this one, so scale the kit icons to land on its squares.
    local fit=height/(s.hud and s.hud.h or height)
    if ui.kitLift~=lift or ui.kitFit~=fit then
        for i=1,6 do
            local kit=ui["Kit"..i]
            kit.parts=kit.parts or capture(kit.object,{})
            fitKit(kit.parts,fit,-79+28*((i-1)//3)-lift)
        end
        ui.kitLift,ui.kitFit=lift,fit
    end
    if m.dirty then
        for i=1,6 do
            picture(ui["Kit"..i],m.slots[i])
            picture(ui["Bag"..i],m.slots[i])
        end
    end
    local tick=math.floor((s.time or 0)*10)
    if m.dirty or m.tick~=tick then
        m.tick=tick
        slotInfo(s,m,ui)
    end
    if not m.open then m.dirty=false m.balance=nil return end
    if m.recipe and not m.dirty and m.balance==s.gold and m.near==near then return end
    m.dirty,m.balance,m.near=false,s.gold,near
    layout(s)
    text(ui.Rec,"RECOMMENDED")
    text(ui.All,"ALL ITEMS")
    text(ui.Sets,"ITEM SETS")
    move(ui.Tab,78+162*(m.tab-1),41)
    text(ui.Query,m.typing and (m.query.."|") or m.query~="" and m.query or "Search items, stats or effects    /")
    text(ui.Clear,m.query~="" and "x" or "")
    text(ui.Heading,filtered(m) and "" or m.tab==1 and "SUGGESTED ITEMS" or "CHAMPION BUILDS")
    pageControls(m,ui)
    text(ui.Gold,math.floor(s.gold).." gold")
    local rec=cards(m)
    text(ui.Common,rec and m.common or "")
    for i=1,3 do
        local visible=rec and m.offers[i]~=nil
        for _,key in ipairs(labels) do show(ui[key..i],visible) end
        if visible then
            local offer=m.offers[i]
            local branch=offer-12
            picture(ui["Offer"..i],offer)
            set(ui["Card"..i],"UiImage","texture",refs.cards[(m.card==i or (not m.card and m.selected==offer)) and 2 or 1])
            text(ui["Title"..i],items[offer].name)
            text(ui["Value"..i],cost(s,offer).." g")
            text(ui["Role"..i],roles[branch])
            text(ui["Note"..i],titles[branch])
            text(ui["Hint"..i],items[offer].stats:match("^(.-)   ") or items[offer].stats)
        end
    end
    local selected
    for i=1,21 do
        local id=m.grid[i]
        local icon,label=ui["Stock"..i],ui["Cost"..i]
        picture(icon,id)
        show(label,id~=nil)
        if id then
            if id==m.selected then selected=i end
            local x,y=gridPos(m,i)
            move(icon,x,y)
            move(label,x-8,y+42)
            text(label,cost(s,id))
            set(icon,"UiImage","opacity",s.gold>=Shop.quote(s,id) and 1 or .79)
        end
    end
    highlight(ui.Focus,m,m.cell)
    local done=m.recipe.done
    if m.node then
        local size=m.node==1 and 49 or m.node<=3 and 36 or 33
        show(ui.Select,done & (1<<m.node)==0)
        move(ui.Select,treeX[m.node]-size//2-2,treeY[m.node]-2)
        set(ui.Select,"UiRect","width",size+4)
        set(ui.Select,"UiRect","height",size+4)
    else
        set(ui.Select,"UiRect","width",48)
        set(ui.Select,"UiRect","height",48)
        highlight(ui.Select,m,selected)
    end
    show(ui.Slot,m.selectedSlot~=nil)
    if m.selectedSlot then move(ui.Slot,76+(m.selectedSlot-1)*43,461) end
    local bank=m.bank or 1
    text(ui.Bank,bank==1 and "PARTS" or "FIELD")
    text(ui.Switch,bank==1 and "FIELD" or "PARTS")
    for i=1,6 do
        local stock=rails[bank][i]
        picture(ui["Rail"..i],stock)
        text(ui["Tag"..i],cost(s,stock))
        picture(ui["Next"..i],m.upgrades[i])
    end
    local id=m.selected
    local item=items[id]
    local price,mask,blocked=checkout(s,id,m.node)
    for i=1,7 do
        local child=m.tree[i]
        local icon=ui["Tree"..i]
        picture(icon,child)
        local owned=done & (1<<i)~=0
        set(icon,"UiImage","opacity",owned and .26 or 1)
        text(ui["Quote"..i],child and (owned and "Owned" or tostring(m.recipe.remaining[i])) or "")
    end
    for i=1,12 do show(ui["Link"..i],m.tree[i<=4 and 2 or i<=8 and 4 or 6]~=nil) end
    picture(ui.Hero,id)
    text(ui.Name,item.name)
    local tag=item.active and "    ACTIVE" or item.effect and "    PASSIVE" or ""
    text(ui.Price,(blocked~="Owned" and mask~=0 and (price.." gold left  /  "..item.price) or item.price.." gold")..tag)
    text(ui.Stats,item.stats)
    text(ui.Effect,item.effect or "")
    text(ui.Flavour,item.flavour)
    local resale=m.selectedSlot and ((item.stack and "Sell one for " or "Sell for ")..(item.price*7//10).." gold")
    local status=resale or blocked or (m.undo and "Undo available" or "At the fountain")
    if not resale and blocked=="Owned" then
        status=m.node and m.node>1 and ("Builds into "..items[m.tree[m.node//2]].name) or "One per champion"
    end
    if m.hover and (m.hover~=id or m.hoverNode~=m.node) then
        local n=m.hoverNode
        local value=n and m.tree[n]==m.hover and (done & (1<<n)~=0 and "Owned" or tostring(m.recipe.remaining[n])) or cost(s,m.hover)
        status=items[m.hover].name.."   "..value..(value=="Owned" and "" or " g")
    end
    text(ui.Status,status)
    set(ui.Button,"UiPanel","color",blocked and m.disabled or m.enabled)
    text(ui.Action,blocked=="Owned" and "OWNED" or (mask~=0 and "COMBINE    " or "PURCHASE    ")..price.." g")
end

return Shop
