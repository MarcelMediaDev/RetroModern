-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/JohnGregoryCourt.lua
--  Description: Worcester opening. JohnGregoryCourt camera and scene bindings.
-- =====================================================================================================================

local Worcester=require("Worcester")
local Visibility=require("CourtVisibility")
local Courier=require("Courier")
local Chapter=require("ChapterReveal")
local start=80
local film=Worcester.scene("court",start,105,"Flat",{
    marcel="",head="",foreL="",foreR="",desk="",rain="",rainB="",moon="",score="",veil="",
    court="",cherub="",halo="",wingL="",wingR="",tail0="",
    tail1="",tail2="",tail3="",tail4="",tail5="",tail6="",
    tail7="",tail8="",tail9="",finL="",finR="",
})

-- The street trail vanishes in the glass. A pinprick of light on the inside
-- unfurls its wings, banks past Marcel and disappears into the display.
local function curve(u,a,b,c,d)
    local v=1-u
    return v*v*v*a+3*v*v*u*b+3*v*u*u*c+u*u*u*d
end

local function flight(s,t,dt,rotation)
    local u=(t-101.1)/2.15
    if u<=0 or u>=1 then
        Courier.pose(s,t+110,dt,rotation,false,nil)
        return
    end
    local pos=Vec3(curve(u,106.21,106.18,106.995,107.055),
                   curve(u,10.46,10.62,10.44,10.29)+.026*math.sin(u*math.pi*4),
                   curve(u,-.145,-1.05,-1.50,-1.64))
    local size=math.min(1,u*9,(1-u)*6)
    Courier.pose(s,t+110,dt,rotation,false,pos,.06*size*size*(3-2*size),curve(u,-22,-3,34,-12))
end

local begin,advance=film.onStart,film.onUpdate
function film:onStart()
    begin(self)
    self.insideFlight=flight
    self.actor=Chapter.actor(self.o)
    self.setVisible=Visibility.attach()
    self.setVisible(0)
end

function film:onUpdate(dt)
    advance(self,dt)
    Chapter.perform(self.actor,self.time-self.last)
    if self.time>=103.5 and not self.inRoom then
        self.inRoom=true
        rm.scene.clearFog()
        rm.scene.setCinematicLighting(.88)
    end
    self.setVisible(self.time-start)
end
return film
