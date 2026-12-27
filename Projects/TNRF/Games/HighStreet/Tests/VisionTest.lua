-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/VisionTest.lua
--  Description: Check team-specific vision, authored cover, wall occlusion and ward detection.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
rm={input={}}
local Arena=require("Arena")
local V=require("Vision")
local function unit(team,x,z) return {team=team,x=x,z=z,hp=1} end
local a,b=unit(1,0,0),unit(2,0,10)
local s=setmetatable({time=1,teams={a,b},wards={},drill={units={}}},{__index=Arena})
V.update(s,0)
local groups={}
for _,p in ipairs({{-2,-12},{1,10},{9,30},{16,44},{-16,54},{-30,42},{39,30},
    {-9,-30},{-15,-45},{17,-54},{30,-42},{-39,-30}}) do
    local id=V.brush(p[1],p[2])
    assert(id and not groups[id])
    groups[id]=true
end
assert(not V.brush(0,0) and V.brush(0,-12)~=V.brush(0,10))
assert(V.seen(s,2,a) and not V.seen(s,1,b))
assert(V.fog(s,1,0,10)==1 and V.fog(s,2,0,10)==0)
b.revealedUntil=2
assert(V.seen(s,1,b))
-- Attacks expose the attacker in brush, never the whole camp or a distant fight.
assert(V.fog(s,1,b.x,b.z)==1)
a.x=-70
V.update(s,0)
assert(not V.seen(s,1,b))
a.x=0
V.update(s,0)
s.time=2
assert(not V.seen(s,1,b))
local scout=unit(1,2,10)
s.drill.units[1]=scout
V.update(s,0)
assert(V.seen(s,1,b))
scout.hp=0
assert(not V.seen(s,1,b))
local ward=unit(1,0,10)
ward.ward,ward.expires=true,8
s.wards[1]=ward
V.update(s,.01)
assert(V.seen(s,1,b) and not V.seen(s,2,ward))
local control=unit(2,2,10)
control.ward,control.control=true,true
s.wards[2]=control
V.update(s,.01)
assert(V.seen(s,2,ward) and V.seen(s,1,control))
ward.disabledUntil=5
assert(not V.seen(s,1,b))
s.time=5
assert(V.seen(s,1,b))
s.time=8
assert(not V.seen(s,1,b))
assert(V.fog(s,1,0,0)==0)
assert(V.fog(s,1,15,0)>0 and V.fog(s,1,15,0)<1)
assert(not V.point(s,1,17,0))
-- The central lane is open. A cliff on its south bank separates two
-- nearby walkable points which cannot see each other.
a.x,a.z,b.x,b.z=-9,6,-4,6
V.update(s,0)
assert(not V.seen(s,1,b) and not V.seen(s,2,a))
a.revealedUntil,b.revealedUntil=s.time+1.5,s.time+1.5
assert(not V.seen(s,1,b) and not V.seen(s,2,a))
assert(V.fog(s,1,b.x,b.z)==1)
local tower=unit(1,1,6)
tower.structure,tower.radius=true,2.35
s.structures={tower}
V.update(s,0)
assert(V.seen(s,1,b))
tower.hp=0
assert(not V.seen(s,1,b))
print("Shared sight, twelve brush groups, ward detection, cover and fog passed")

local Fog=require("Fog")
local samples,writes=0,0
s.aspect=16/9
function s:pointAt(p)
    samples=samples+1
    return p.x*38,-p.y*22
end
Fog.update(s,0)
assert(s.mist==false and samples==0)
s.mist=nil
local panels={}
rm.scene={findByGuid=function(id)
    assert(#id==32 and not panels[id])
    local obj={active=false}
    function obj:setProperty(_,k,value)
        writes=writes+1
        self[k]=value
    end
    panels[id]=obj
    return obj
end}
a.x,a.z=0,0
V.update(s,0)
Fog.update(s,0)
assert(samples==273 and s.mist[1].obj.active and not s.mist[137].obj.active)
local corner=s.mist[1].obj
assert(corner.opacity==1 and math.abs(corner.width-3*1280/19)<.001)
assert(math.abs(corner.height-3*720/11)<.001 and corner.x<0 and corner.y<0)
assert(s.mist[137].obj.x==0 and s.mist[137].obj.y==0)
local initial=writes
s.time=s.time+.01
Fog.update(s,.01)
assert(samples==273 and writes==initial)
s.time=s.time+.2
Fog.update(s,.2)
assert(samples==546 and writes==initial)
s.aspect=4/3
Fog.update(s,.01)
assert(math.abs(corner.width-3*960/19)<.001 and writes==initial+4*273)
-- A lone visible sample surrounded by darkness should not punch a clear hole.
function s:pointAt(p)
    if p.x==0 and p.y==0 then return 0,0 end
    return 70,70
end
s.time=s.time+.2
Fog.update(s,.2)
local centre=s.mist[137].obj
assert(centre.active and centre.opacity>.5 and centre.opacity<.7)
assert(s.mist[136].obj.opacity==s.mist[138].obj.opacity)
assert(s.mist[136].obj.opacity>centre.opacity and s.mist[136].obj.opacity<1)
print("Optional fog, stable sampling, aspect adaptation and unchanged property suppression passed")

local count,mask,ox,oz=0
rm.scene.setGroundMask=function(land,water,x,z,data)
    assert(#land==32 and #water==32 and land~=water and #data==4096)
    count,mask,ox,oz=count+1,data,x,z
end
local function shade(x,z) return mask:byte((z-oz)*64+x-ox+1) end
s.cx,s.cz=0,0
s.pointAt=function() error("Ground fog must not use screen coordinates") end
Fog.update(s,0)
assert(count==1 and shade(0,0)==0 and shade(30,0)==212)
local map=require("Trails")
for z=-32,31 do
    for x=-32,31 do
        if map[z+129]:byte(x+129)~=46 then assert(shade(x,z)==0) end
    end
end
s.cx=1.1
s.time=s.time+.1
for i=1,3 do Fog.update(s,.01) assert(count==1) end
Fog.update(s,.01)
assert(count==2 and ox==-31 and shade(30,0)==212)
s.cx=-80
Fog.update(s,.01)
assert(count==3 and ox==-112)
print("Terrain-only visibility, stable pan coordinates, atomic updates and jumps passed")
