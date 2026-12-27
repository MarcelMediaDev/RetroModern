-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/SignatureTest.lua
--  Description: Verify champion combos, death resets and simultaneous area hits for both pilots.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local S=require("Signature")
local T=require("Techniques")
local Arsenal=require("Arsenal")

local function actor(x,team)
    return {x=x,z=0,team=team,hp=500,maxHp=900,gold=100,mana=200,maxMana=420,shield=0,shieldTime=0,
        abilities={Q={cd=4},E={cd=6}},book={shield=0,expires=0,mana=200,Q=4,E=6,charges=0}}
end
local function setup(id,bot)
    local s,b=actor(0,1),actor(3,2)
    s.champion,s.time,s.teams,s.drill,s.jungle=id,0,{s,b},{units={}},{units={}}
    s.stacks,s.route,s.next,s.book=0,{},1,nil
    b.heroId,b.bot=id,true
    local u,v=bot and b or s,bot and s or b
    s.spellCC=T.cc
    s.fx=0
    function s:spellFX(source,style,x,z,tx,tz,r,d)
        assert(source==u and type(style)=="string" and r>0 and d>0)
        self.fx=self.fx+1
    end
    function s:botVisible() return true end
    function s:visible() return true end
    local function advance(dt)
        s.time=s.time+dt
        S.update(s,dt)
    end
    advance(0)
    assert(s.signatureHint)
    return s,u,v,advance
end

for _,bot in ipairs({false,true}) do
    local s,u,v,tick=setup("binlid",bot)
    for i=1,4 do
        S.hit(s,u,v,145,"Q")
        S.hit(s,u,v,90,"E")
        tick(.4)
    end
    assert(u.signatureLabel=="SCRAP 3")
    S.cast(s,u,"W")
    S.cast(s,u,"W")
    assert((bot and u.book.shield or u.shield)==36)

    s,u,v,tick=setup("forklift",bot)
    u.x=90
    tick(.05)
    assert(S.hit(s,u,v,115,"Q")==115)
    for i=1,25 do u.x=u.x+.5 tick(.1) end
    assert(u.signatureLabel=="MOMENTUM")
    assert(S.hit(s,u,v,115,"Q")==139)
    assert(S.hit(s,u,v,115,"Q")==115)

    s,u,v,tick=setup("hedge",bot)
    S.hit(s,u,v,70,"W")
    S.hit(s,u,v,185,"R")
    assert(u.gold==108)
    tick(10)
    S.hit(s,u,v,185,"R")
    assert(u.gold==116)

    s,u,v,tick=setup("badger",bot)
    S.hit(s,u,v,85,"E")
    S.hit(s,u,v,100,"Q")
    S.hit(s,u,v,100,"Q")
    assert(u.hp==532)
    S.hit(s,u,v,85,"E")
    tick(3.1)
    S.hit(s,u,v,100,"Q")
    assert(u.hp==532)

    s,u,v,tick=setup("kettle",bot)
    for i=1,3 do
        S.hit(s,u,v,55,"Q")
        S.hit(s,u,v,55,"Q")
        assert(u.signature.meter==i)
        tick(.5)
    end
    assert(u.signatureLabel=="BOILING")
    S.cast(s,u,"R")
    S.cast(s,u,"R")
    assert((bot and u.book.mana or u.mana)==245)

    s,u,v,tick=setup("pylon",bot)
    S.hit(s,u,v,125,"Q")
    S.hit(s,u,v,245,"R")
    assert((bot and u.book.shield or u.shield)==42 and s.fx==2)

    s,u,v,tick=setup("warden",bot)
    S.hit(s,u,v,130,"Q")
    S.hit(s,u,v,130,"Q")
    assert(not v.pinned)
    S.hit(s,u,v,85,nil)
    assert(v.pinned==1.25)

    s,u,v,tick=setup("dart",bot)
    S.hit(s,u,v,120,"Q")
    assert(u.signature.meter==0)
    for i=1,5 do S.hit(s,u,v,105,"R") end
    assert((bot and u.book.Q or u.abilities.Q.cd)==3)
    assert((bot and u.book.E or u.abilities.E.cd)==3)

    s,u,v,tick=setup("lollipop",bot)
    local ally=actor(u.x+4,u.team)
    local far=actor(u.x+7,u.team)
    s.teams={u,v,ally,far}
    v.hindered,ally.hindered,far.hindered=1,1,1
    S.hit(s,u,v,105,"Q")
    S.cast(s,u,"W")
    assert(not ally.hindered and far.hindered==1 and v.hindered==1)

    s,u,v,tick=setup("seer",bot)
    for i=1,3 do
        S.hit(s,u,v,110,"Q")
        S.hit(s,u,v,110,"Q")
        assert(S.hit(s,u,v,205,"R")== (i==3 and 229 or 205))
        assert(S.hit(s,u,v,205,"R")==205)
        tick(.6)
    end
    assert(u.hp==536 and (bot and u.book.mana or u.mana)==235)
    u.hp=0
    tick(.1)
    assert(not u.signature and not u.signatureLabel)

    -- Run a real multi-pulse field through the match's spell callbacks.
    s,u,v,tick=setup("kettle",bot)
    function s:botMagic(caster,target,n) target.hp=target.hp-n end
    function s:onRivalHit(target,n) target.hp=target.hp-n end
    s.spellHit=T.hit
    Arsenal.cast(s,u,"Q",v.x,v.z)
    for i=1,30 do s.time=s.time+.05 T.update(s,.05) end
    assert(v.hp==335 and u.signatureLabel=="BOILING")
end
print("Ten mirrored signatures and live spell delivery passed")
