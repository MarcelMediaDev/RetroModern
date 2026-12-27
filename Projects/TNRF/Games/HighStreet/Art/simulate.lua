-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Art/simulate.lua
--  Description: Measure objective pacing with idle and attack-move controls.
-- =====================================================================================================================

-- Run from the repository root with Lua 5.4. Compare runs at the same HIGHSTREET_STEP.
package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local v,q={},{}
function v.__sub(a,b) return Vec3(a.x-b.x,a.y-b.y,a.z-b.z) end
function Vec3(x,y,z) return setmetatable({x=x,y=y,z=z},v) end
function v.__add(a,b) return Vec3(a.x+b.x,a.y+b.y,a.z+b.z) end
function v.__mul(a,b) return Vec3(a.x*b,a.y*b,a.z*b) end
Quat={fromEuler=function() return setmetatable({},q) end}
function q.__mul(a,b) return b end
local objects={}
local function noop() return false end
local function find(id)
    if not objects[id] then
        local p=id=="f0240e69862a4c109e43caeb1165cb7d" and -96 or 0
        local t={position=Vec3(p,2.44,0),rotation=Quat.fromEuler(),scale=Vec3(1,1,1)}
        objects[id]={active=true,setProperty=function(_,component,k,value)
            if component=="UiImage" and k=="texture" then
                assert(type(value)=="string" and #value==32 and value:match("^%x+$"),"Invalid texture GUID")
            end
        end,getTransform=function() return t end}
    end
    return objects[id]
end
local key
local function pressed(k) return k==key end
rm={scene={findByGuid=find},input={isKeyDown=pressed,wasKeyPressed=pressed,isMouseDown=noop,wasMousePressed=noop,
    pointer=function() return {x=0,y=0,aspect=16/9,down=false} end,mouseWheel=function() return 0,0 end}}
local Arena=require("Arena")
local s=setmetatable({gameObject=find("camera")},{__index=Arena})
s:onStart()
key="Enter"
s:onUpdate(1/30)
key=nil
-- The second control sends a basic mid push without spending gold or casting spells.
local pushing=os.getenv("HIGHSTREET_PUSH")=="1"
local combat=require("Combat")
local nextOrder=30
print("Control",pushing and "attack move" or "idle")
-- Skip only presentation modules. Crew still advances the actual waves.
for _,module in ipairs({"Board","World","Fog","Hud"}) do require(module).update=noop end
local dt=tonumber(os.getenv("HIGHSTREET_STEP")) or 1/30
assert(dt>0 and dt<=.1)
print("Seconds per step",dt)
local firstKill,firstTower,firstDrake
local contested,blueHits,redHits,nearby,nextSample=0,0,0,0,1200
local jungle=require("Jungle")
local hit=jungle.damage
function jungle.damage(match,unit,amount,source)
    if unit.role=="baron" and unit.hp>0 and amount>0 then
        if (source or match).team==1 then blueHits=blueHits+1 else redHits=redHits+1 end
    end
    return hit(match,unit,amount,source)
end
local nextReport=300
local function objective(role)
    local a=s.objectives and s.objectives[role]
    return a and a[1].."-"..a[2] or "0-0"
end
local towers={0,0}
local kills={0,0}
local lastTower,longestGap,count=0,0,0
repeat
    if pushing and s.hp>0 and s.time>=nextOrder and not s.focus and not s.action then
        combat.command(s,74,0,nil,true)
        nextOrder=s.time+6
    end
    s:onUpdate(dt)
    if s.time>=nextSample then
        nextSample=nextSample+1
        local pit=s.jungle.units[9]
        if pit.hp>0 then
            local blue,red=0,0
            for _,u in ipairs(s.bots) do
                if u.hp>0 and (u.x-pit.x)^2+(u.z-pit.z)^2<16^2 then
                    if u.team==1 then blue=blue+1 else red=red+1 end
                end
            end
            nearby=math.max(nearby,blue+red)
            if blue>0 and red>0 then contested=contested+1 end
        end
    end
    kills[1],kills[2]=s.kills,0
    for _,u in ipairs(s.bots) do kills[u.team]=kills[u.team]+u.kills end
    towers[1],towers[2]=0,0
    for _,t in ipairs(s.structures) do
        if t.role=="Tower" and t.hp<=0 then towers[3-t.team]=towers[3-t.team]+1 end
    end
    if towers[1]+towers[2]>count then
        count=towers[1]+towers[2]
        firstTower=firstTower or math.floor(s.time)
        longestGap=math.max(longestGap,s.time-lastTower)
        lastTower=s.time
    end
    if not firstKill and kills[1]+kills[2]>0 then firstKill=math.floor(s.time) end
    if not firstDrake and s.objectives and s.objectives.dragon then firstDrake=math.floor(s.time) end
    if s.time>=nextReport or s.result then
        print(("%4ds kills %d-%d towers %d-%d drakes %s herald %s baron %s %s"):format(
            math.floor(s.time),kills[1],kills[2],towers[1],towers[2],objective("dragon"),
            objective("herald"),objective("baron"),s.result or ""))
        io.flush()
        nextReport=nextReport+300
    end
until s.result or s.time>=2400
print("First kill, tower, drake (seconds)",firstKill,firstTower,firstDrake)
print("Baron pit peak bots, contested samples (1 Hz), blue hits, red hits",nearby,contested,blueHits,redHits)
print("Longest stretch without tower loss (seconds)",math.floor(math.max(longestGap,s.time-lastTower)))
if not s.result then print("No core destroyed in 40 minutes") end
print("Hero, kills, deaths, CS, final intent, x, z")
for _,u in ipairs(s.bots) do
    print(u.heroId,u.kills,u.deaths,u.cs,u.intent,math.floor(u.x),math.floor(u.z))
end
