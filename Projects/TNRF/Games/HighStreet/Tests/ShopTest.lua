-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/ShopTest.lua
--  Description: Exercise recipes, slot limits, undo, player death and base restrictions.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
rm={}
local Shop=require("Shop")
local function start()
    local s={x=0,z=0,spawnX=0,spawnZ=0,gold=500,maxHp=840,maxMana=420,hp=420,mana=210,
        attackDamage=84,attackPeriod=1.05}
    Shop.start(s)
    return s
end
local s=start()
assert(Shop.buy(s,1) and s.gold==150 and s.attackDamage==90)
assert(Shop.quote(s,7)==600 and not Shop.buy(s,7))
s.gold=s.gold+100
assert(Shop.undo(s) and s.gold==600 and s.attackDamage==84 and #s.shop.slots==0)
assert(not Shop.undo(s) and not Shop.sell(s,nil))
s.gold=50000
for i=1,6 do assert(Shop.buy(s,1)) end
assert(Shop.quote(s,7)==250)
assert(not Shop.buy(s,2))
assert(Shop.buy(s,7) and #s.shop.slots==5 and s.gold==50000-2350)
assert(Shop.sell(s,5) and s.gold==50000-2350+665)
assert(Shop.undo(s) and s.gold==50000-2350)
s.x=6
assert(not Shop.buy(s,1) and not Shop.sell(s,1))
s.hp=0
assert(Shop.buy(s,2) and s.hp==0)
s=start()
s.gold=50000
for _,i in ipairs({2,1,13,17,15,18}) do
    assert(Shop.buy(s,i))
    if i>12 then assert(not Shop.buy(s,i)) end
end
assert(s.attackPeriod>=.8999 and s.attackDamage<=144 and s.maxHp<=1490 and s.maxMana<=720)
assert(s.hp==s.maxHp/2 and s.mana==s.maxMana/2)
s.attackDamage=s.attackDamage+4
assert(Shop.sell(s,2))
assert(not Shop.buy(s,1)) -- already at the damage ceiling
assert(#s.shop.slots==3)
for i=#s.shop.slots,1,-1 do assert(Shop.sell(s,i)) end
assert(s.attackDamage==88 and s.maxHp==840 and s.maxMana==420 and math.abs(s.attackPeriod-1.05)<.00001)
for id,item in ipairs(Shop.items) do
    s=start()
    s.gold=item.price
    for _,part in ipairs(item.parts) do assert(Shop.buy(s,part)) end
    assert(Shop.buy(s,id) and s.gold==0 and #s.shop.slots==1)
end
-- Each of the 16 subsets of a four-leaf recipe must debit exactly once.
for id=13,18 do
    local item=Shop.items[id]
    for mask=0,15 do
        s=start()
        s.gold=item.price
        for i=0,3 do
            if mask & (1<<i)~=0 then
                local part=item.parts[1+i//2]
                assert(Shop.buy(s,Shop.items[part].parts[1+i%2]))
            end
        end
        assert(Shop.quote(s,id)==s.gold)
        assert(Shop.buy(s,id) and s.gold==0 and #s.shop.slots==1)
        while Shop.undo(s) do end
        assert(s.gold==item.price and #s.shop.slots==0)
    end
end
s=start()
s.gold=5000
for _,id in ipairs({10,4,1,4,2,6}) do assert(Shop.buy(s,id)) end
assert(Shop.quote(s,16)==650 and Shop.buy(s,16))
assert(#s.shop.slots==4 and s.shop.slots[1]==4 and s.shop.slots[4]==16)
s.x=8
Shop.update(s)
s.x=0
assert(not Shop.undo(s))
print("Guild Exchange recipes, limits, stat caps, resale, undo and death passed")

-- Input coordinates use the same centred FitScreen canvas as the match HUD.
local pressed={}
rm.input={wasKeyPressed=function(k) return pressed[k] end,isKeyDown=function(k) return pressed[k] end,
    wasMousePressed=function(k) return pressed[k] end}
rm.scene={findByGuid=function() return {setProperty=function(self,_,k,v) self[k]=v end} end}
Vec3=function(...) return {...} end
s=start()
s.aspect=16/9
local function pointer(x,y,down)
    return {x=(x-456)/640,y=(288-y)/360,down=down}
end
pressed.P=true
assert(Shop.input(s,nil))
Shop.update(s)
pressed={}
local m=s.shop
assert(m.open and m.ui.Window.object.active)
for i=1,3 do
    local id=m.offers[i]
    assert(id>12 and m.ui["Offer"..i].texture==Shop.items[id].icon)
    assert(m.ui["Title"..i].text==Shop.items[id].name)
end
pressed.Right=true
assert(Shop.input(s,pointer(130,190)))
assert(m.selected==13 and #m.slots==0 and s.gold==500)
assert(Shop.input(s,pointer(30,78)))
Shop.update(s)
assert(m.slots[1]==1 and m.ui.Kit1.object.active and m.ui.Kit1.object.texture==Shop.items[1].icon)
pressed={}
Shop.input(s,pointer(92,480,true))
Shop.input(s,pointer(92,480,false))
Shop.input(s,pointer(370,480,true))
Shop.update(s)
assert(#m.slots==0 and not m.ui.Kit1.object.active and s.gold==395)
Shop.input(s,pointer(500,468,false))
Shop.input(s,pointer(500,468,true))
assert(m.slots[1]==1 and s.gold==150)
local function click(x,y)
    Shop.input(s,pointer(x,y,false))
    Shop.input(s,pointer(x,y,true))
    Shop.update(s)
end
click(310,22)
assert(m.tab==2 and #m.grid==18)
click(110,350)
assert(m.selected==13 and m.tree[2]==7 and m.tree[7]==3)
click(651,192)
assert(m.selected==7 and m.tree[1]==13 and m.ui.Quote1.text=="2100")
do
    local old=s
    s=start()
    s.aspect,s.time,s.gold=16/9,10,2000
    local shop=s.shop
    shop.open=true
    click(310,22)
    click(335,350)
    assert(shop.tree[1]==16)
    click(611,255)
    assert(shop.selected==4 and shop.tree[1]==16 and shop.ui.Select.x==593 and #shop.slots==0)
    s.time=10.1
    click(773,255)
    assert(shop.node==6 and shop.ui.Select.x==755 and #shop.slots==0)
    s.time=10.6
    click(773,255)
    assert(#shop.slots==0)
    s.time=10.8
    click(773,255)
    assert(shop.tree[1]==16 and shop.slots[1]==4 and s.gold==1550)
    local ui=shop.ui
    assert(ui.Quote6.text=="Owned" and ui.Tree6.opacity<.4 and not ui.Select.active)
    assert(ui.Quote4.text=="450" and ui.Tree4.opacity==1)
    assert(ui.Quote1.text=="2050" and ui.Quote2.text=="1050" and ui.Quote3.text=="600")
    assert(ui.Action.text=="OWNED")
    assert(ui.Status.text=="Builds into Chief Persuader")
    click(611,255)
    assert(ui.Tree4.opacity==1 and ui.Tree6.opacity<.4)
    click(773,255)
    assert(#shop.slots==1)
    click(730,480)
    assert(#shop.slots==1 and s.gold==1550)
    click(611,255)
    click(730,480)
    assert(shop.slots[2]==4 and s.gold==1100 and shop.tree[1]==16)
    assert(ui.Tree4.opacity<.4 and ui.Tree6.opacity<.4)
    assert(Shop.undo(s))
    Shop.update(s)
    assert(ui.Tree4.opacity==1 and ui.Tree6.opacity<.4)
    click(611,255)
    click(730,480)
    assert(Shop.undo(s))
    Shop.update(s)
    assert(ui.Tree4.opacity==1 and ui.Tree6.opacity<.4)
    assert(Shop.sell(s,1))
    Shop.update(s)
    assert(ui.Tree6.opacity==1 and ui.Quote6.text=="450")
    assert(Shop.undo(s))
    click(813,190)
    click(730,480)
    assert(shop.slots[1]==10 and ui.Quote3.text=="Owned")
    assert(ui.Tree6.opacity<.4 and ui.Tree7.opacity<.4 and ui.Tree4.opacity==1)
    click(732,112)
    assert(shop.selected==16 and shop.ui.Select.width==53)
    click(110,350)
    assert(shop.tree[1]==13 and shop.ui.Select.width==48)
    s.time=12
    click(110,145)
    s.time=12.2
    click(110,145)
    assert(shop.slots[2]==1)
    pressed.Right=true
    Shop.input(s,pointer(135,480))
    Shop.update(s)
    pressed={}
    assert(#shop.slots==1)
    click(472,480)
    assert(shop.slots[2]==1)
    click(472,480)
    assert(#shop.slots==1)
    s=old
end
click(470,22)
assert(m.tab==3 and #m.grid==21)
click(135,68)
for _,key in ipairs({"S","L","U","S","H"}) do
    pressed={[key]=true}
    Shop.input(s,nil)
    Shop.update(s)
end
assert(m.query=="slush" and #m.grid==1 and m.grid[1]==5)
pressed={}
click(145,22)
assert(m.tab==1 and m.query=="" and m.ui.Offer1.active)
click(130,190)
assert(m.selected==13 and m.tree[1]==13 and m.ui.Value1.text=="2100 g")
s.gold=4000
assert(Shop.buy(s,7))
Shop.update(s)
assert(m.offers[1]==13 and m.ui.Value1.text=="1500 g")
assert(Shop.buy(s,13))
Shop.update(s)
assert(m.grid[1]~=13 and m.grid[2]~=13 and m.grid[3]~=13)
for i=1,3 do assert(m.offers[i]>12 and m.offers[i]~=13) end
pressed.Tab=true
Shop.input(s,nil)
Shop.update(s)
assert(not m.open and not m.ui.Window.object.active)
print("Trading canvas pointer handling and item icons passed")
