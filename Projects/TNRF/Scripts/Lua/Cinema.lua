-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Cinema.lua
--  Description: Stages the chapter inlay and paired dialogue runs on the common canvas.
-- =====================================================================================================================


-- ASCII advances in thousandths of the baked line height, Alegreya Sans.
local medium={160,260,310,529,437,836,701,182,291,303,378,480,229,306,229,286,525,351,462,420,490,423,475,424,482,475,229,229,480,480,480,335,833,587,554,519,650,493,443,599,689,279,321,563,423,792,688,639,534,643,570,483,495,631,573,897,606,541,536,291,286,291,431,447,389,470,518,385,521,465,314,492,525,250,275,472,254,803,521,492,513,514,334,376,327,515,433,685,446,435,417,291,311,291,480}
local bold={151,264,354,549,450,854,711,205,295,300,383,480,229,304,229,284,521,360,471,431,503,432,483,432,493,483,229,229,480,480,480,340,844,600,579,517,655,509,456,598,696,295,335,584,433,797,695,643,553,649,590,498,503,638,587,903,623,558,547,295,284,295,441,444,389,481,523,385,526,472,329,500,533,261,285,495,263,807,529,494,518,519,348,384,338,522,445,698,461,447,424,295,307,295,480}
local C={}
local people={
    MARCEL={"Marcel",.29,1,.83}, PIPIT={"Pipit",1,.78,.24}, SOGGY={"Soggy",1,.41,.57},
    ["FIN A"]={"Fin A",.71,.65,1}, ["FIN B"]={"Fin B",.68,1,.46},
    ["JOSH PB"]={"Josh PB",1,.65,.24}, JOSH={"Josh",1,.65,.24}, GEORGE={"George",.35,.81,1},
    ["A VOICE IN THE BOX"]={"Voice in the box",1,.81,.52}, ATTENDANT={"Attendant",1,.81,.52},
    ["ALL SIX"]={"All six",1,.81,.52}
}
local function measure(str,face)
    local width=0
    for i=1,#str do width=width+(face[string.byte(str,i)-31] or 420) end
    -- The typeface uses a 1200-unit vertical span on a 1000-unit em.
    return width*.0125
end
local function reset(s)
    local o=s.objects
    o.speaker.active=false
    o.words.active=false
    o.secondLine.active=false
    o.meridian.active=false
    o.locator.active=false
    o.folio.active=false
    s.speech=nil
    s.inlay=nil
end
local function smooth(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end
local function inlay(s,t,duration,place,chapter)
    local o=s.objects
    if s.inlay~=place then
        reset(s)
        s.inlay=place
        o.locator:setProperty("UiText","text",place)
        o.folio:setProperty("UiText","text",chapter)
        o.meridian.active=true
        o.locator.active=true
        o.folio.active=true
    end
    local out=smooth((duration-t)/.81)
    local base=smooth(t/.86)
    local a=smooth((t-.23)/.76)
    local b=smooth((t-.56)/.79)
    o.meridian:setProperty("UiRect","x",20-12*(1-base))
    o.meridian:setProperty("UiImage","opacity",base*out)
    o.locator:setProperty("UiRect","x",53-9*(1-a))
    o.locator:setProperty("UiText","opacity",a*out)
    o.folio:setProperty("UiRect","x",53-7*(1-b))
    o.folio:setProperty("UiText","opacity",b*out)
end
local function put(obj,str,x,y)
    obj.active=str~=""
    if not obj.active then return end
    obj:setProperty("UiText","text",str)
    obj:setProperty("UiRect","x",x)
    obj:setProperty("UiRect","y",y)
end
local function speak(s,person,line)
    if s.speech==line and s.person==person then return end
    reset(s)
    s.speech,s.person=line,person
    local o=s.objects
    local name=person and person[1] or ""
    if person then o.speaker:setProperty("UiText","color",Vec3(person[2],person[3],person[4])) end
    local body=(person and "- " or "")..string.gsub(line,"\n"," ")
    local prefix=person and measure(name,bold)+3.3 or 0
    local width=measure(body,medium)
    local tail=""
    if prefix+width>296 then
        local best=math.huge
        for index in string.gmatch(body,"() ") do
            local first=string.sub(body,1,index-1)
            local last=string.sub(body,index+1)
            local score=math.max(prefix+measure(first,medium),measure(last,medium))
            if score<best then best=score tail=last end
        end
        body=string.sub(body,1,#body-#tail-1)
        width=measure(body,medium)
    end
    local x=(prefix-width)*.5
    local y=tail=="" and -25 or -38
    put(o.speaker,name,x-3.3,y)
    put(o.words,body,x,y)
    put(o.secondLine,tail,-measure(tail,medium)*.5,-22)
end
function C.present(s,h,c,b)
    local skip=b and string.find(b,"Skip",1,true)
    if s.phase=="midnight" and s.midnight and not s.midnight.stage and s.midnight.time<7.36 then
        inlay(s,s.midnight.time-1.12,6.24,"Marcel's Room","23:59    /    THE LAST GOOD BUILD")
        return true
    elseif h=="TNRF" then
        inlay(s,s.clock-11.46,3.54,"Soggy's Tits of Time","I    /    THE SCATTERED KINGDOM")
        return true
    end
    local person=people[h]
    if c and not person and (skip or s.phase=="lastCall" or s.phase=="talk") then
        local key,rest=string.match(c,"^([A-Z ]-)   (.+)$")
        if people[key] then person,c=people[key],rest end
    end
    if c and (person or skip and not h) then
        speak(s,person,c)
        return true
    end
    if s.inlay or s.speech then reset(s) end
    return false
end
return C
