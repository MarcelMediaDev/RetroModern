-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/MobilityTest.lua
--  Description: Exercise all player and bot mobility spells with mirrored targets.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local M=require("Mobility")

local function setup(id,bot)
    local function actor(team,x)
        return {x=x,z=0,hp=600,maxHp=1000,team=team,book={Q=4,W=4,mana=100,shield=0,expires=0,charges=2}}
    end
    local s=actor(1,0)
    s.book=nil
    s.champion,s.shield,s.stacks,s.mana,s.maxMana=id,0,2,100,420
    s.abilities={Q={cd=4},W={cd=4}}
    local b=actor(2,2)
    b.heroId=id
    local u,v=bot and b or s,bot and s or b
    u.x,v.x=0,2
    local ally=actor(u.team,1)
    s.teams,s.drill,s.jungle={s,b,ally},{units={}},{units={}}
    s.time,s.fx=0,0
    function s:visible() return true end
    function s:botVisible() return true end
    function s:spellHit(source,t,n)
        assert(source==u and t==v and n>0)
        t.hp=t.hp-n
    end
    function s:spellCC(source,t,kind,d)
        assert(source==u and t==v and d>0)
        t.cc=kind
    end
    function s:spellFX() self.fx=self.fx+1 end
    return s,u,v,ally
end

local function ticks(s,n)
    for _=1,n do
        s.time=s.time+.05
        M.update(s,.05)
    end
end

for _,bot in ipairs({false,true}) do
    for id in pairs(require("Champions")) do
        local s,u,v,ally=setup(id,bot)
        assert(M.info[id].W and M.info[id].E)
        M.cast(s,u,"W",2,0)
        if id=="binlid" or id=="warden" then
            if bot then u.book.shield=20 else s.shield=20 end
        end
        ticks(s,110)
        assert(s.fx>0 and (not s.mobility or #s.mobility==0))
        if id=="binlid" then assert(v.hp==525)
        elseif id=="warden" then assert(v.cc=="stun")
        elseif id=="hedge" then assert(v.hp==530 and v.cc=="root")
        elseif id=="dart" then assert((bot and u.book.shield or u.shield)==95)
        elseif id=="pylon" then assert(v.hp==510)
        elseif id=="badger" then assert(u.hp==720 and v.cc=="slow")
        elseif id=="kettle" then assert(ally.hp==705 and u.hp==705)
        elseif id=="seer" then assert(u.hp==680 and ally.hp==680)
        elseif id=="forklift" then assert(ally.book.shield==110)
        elseif id=="lollipop" then assert(ally.book.shield==130 and u.hp==645) end
        s,u,v=setup(id,bot)
        M.cast(s,u,"E",3,0)
        ticks(s,45)
        assert(v.hp<600 and s.fx>0,id)
        assert(u.x==(M.dash[id] and 3 or 0))
        if id=="kettle" then assert(v.hp==480 and v.scaldEnd) end
        if (M.dash[id] or 0)>0 then
            M.cast(s,u,"E",0,0)
            ticks(s,1)
            local x=u.x
            M.cancel(s,u)
            ticks(s,5)
            assert(u.x==x)
        end
    end
end
print("All 20 W/E abilities passed for both sides, including dash cancellation.")
