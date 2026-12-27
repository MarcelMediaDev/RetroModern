-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/ShopNavigationTest.lua
--  Description: Check catalogue navigation, quick purchases, ability keys and stack feedback.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local key,wheel,right
rm={input={
    isKeyDown=function(k) return key==k end,
    wasKeyPressed=function(k) return key==k end,
    wasMousePressed=function(k) return right and k=="Right" end,
    mouseWheel=function() return 0,wheel or 0 end
},scene={findByGuid=function()
    return {setProperty=function(self,_,k,v) self[k]=v end}
end}}
Vec3=function(...) return {...} end
local Shop=require("Shop")
local s={x=0,z=0,spawnX=0,spawnZ=0,gold=9000,maxHp=840,maxMana=420,hp=840,mana=420,
    attackDamage=84,attackPeriod=1.05,aspect=16/9,champion="pylon",time=0}
Shop.start(s)
local m=s.shop
local function frame(x,y,down)
    s.time=s.time+.25
    local p=x and {x=(x-456)/640,y=(288-y)/360,down=down}
    Shop.input(s,p)
    Shop.update(s)
    key,wheel,right=nil,nil,nil
end
local function click(x,y,quick)
    frame(x,y,false)
    right=quick
    frame(x,y,not quick)
end
local function press(k) key=k frame() end

press("P")
assert(m.offers[1]==31 and m.ui.Title1.text==Shop.items[31].name)
assert(m.grid[1]==39 and m.selected==39 and not Shop.items[39].active)
click(98,387,true)
assert(m.slots[1]==39 and m.grid[1]==11 and s.maxMana==500 and not Shop.buy(s,37))
assert(Shop.buy(s,11))
frame()
assert(m.grid[1]==19)
assert(Shop.buy(s,19))
frame()
assert(m.grid[1]==31)
assert(Shop.buy(s,31))
for i=1,4 do Shop.undo(s) end
frame()
assert(#m.slots==0 and s.gold==9000 and m.grid[1]==39)
click(310,20)
assert(m.total==39 and m.grid[1]==1 and m.grid[18]==18)
assert(m.ui.More.active and not m.ui.Previous.active)
click(501,430)
assert(m.page==2 and m.grid[1]==19 and m.grid[18]==36)
assert(m.ui.More.active and m.ui.Previous.active)
click(490,353)
assert(m.selected==36 and m.ui.Effect.text==Shop.items[36].effect)
wheel=1
frame(240,135)
assert(m.page==1 and m.grid[1]==1 and m.hover==nil)
press("PageDown")
assert(m.page==2)
click(355,102)
assert(m.page==1 and #m.grid==5 and m.grid[1]==19 and m.grid[5]==23)
click(415,103)
assert(#m.grid==4 and m.grid[1]==24 and m.grid[4]==27)
click(509,102)
assert(#m.grid==8 and m.grid[8]==36)
click(99,104)
press("Slash")
for _,k in ipairs({"B","E","L","L"}) do press(k) end
assert(m.query=="bell" and #m.grid==1 and m.grid[1]==33)
click(390,68)
assert(m.query=="" and #m.grid==18)
click(470,20)
assert(#m.grid==21 and m.grid[1]==31 and m.grid[2]==34)
for i=1,21 do assert(Shop.items[m.grid[i]]) end

click(30,477)
assert(m.bank==2 and m.ui.Rail1.texture==Shop.items[24].icon)
click(30,78,true)
click(30,78,true)
click(30,202,true)
assert(m.slots[1]==24 and m.slots[2]==26)
assert(m.ui.Count1.text=="2" and m.ui.BagCount1.text=="2")
assert(m.ui.Hotkey1.text=="1" and m.ui.Hotkey2.text=="2")
click(30,22)
assert(m.bank==1 and m.ui.Rail1.texture==Shop.items[1].icon)
press("P")
assert(not m.open)
s.itemReady={[24]=s.time+4}
frame()
assert(m.ui.Timer1.text=="4" and m.ui.Veil1.active and m.ui.Hotkey1.text=="")
s.time=s.time+4
frame()
assert(m.ui.Timer1.text=="" and not m.ui.Veil1.active and m.ui.Hotkey1.text=="1")
print("Shop navigation, quick supplies, key hints, stack count and cooldown overlays passed")

for _,hero in ipairs({'binlid','forklift','hedge','badger','kettle','pylon','warden','dart','lollipop','seer'}) do
    s.champion=hero
    press("P")
    click(120,25)
    for i=1,3 do
        local id=m.offers[i]
        assert(id and Shop.items[id].unique and not Shop.items[id].boot)
        assert(m.ui["Role"..i].text and m.ui["Title"..i].text==Shop.items[id].name)
    end
    click(465,20)
    assert(#m.grid==21 and m.grid[1]==m.offers[1] and m.grid[2]==m.offers[2] and m.grid[3]==m.offers[3])
    click(330,25)
    for page=1,3 do
        for i=1,math.min(18,39-18*(page-1)) do
            click(115+78*((i-1)%6),150+105*((i-1)//6))
            assert(m.selected==18*(page-1)+i and m.tree[1]==m.selected)
            assert(m.ui.Effect.text==(Shop.items[m.selected].effect or ''))
            assert(#m.upgrades<=6)
        end
        if page<3 then click(480,428) end
    end
    press("P")
end
print("All champion recommendations, sets and all 39 pointer targets verified")
