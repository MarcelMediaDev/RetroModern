-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Tests/WardsTest.lua
--  Description: Check street cameras, control wards, sweeps, payouts and model reuse.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local Wards=require("Wards")
local Vision=require("Vision")
local function arena()
    local s={time=0,x=0,z=0,team=1,hp=100,gold=150}
    s.teams={s}
    function s:botVisible(u,x,z) return not self.blocked end
    function s:landing(x,z,r) return self.x+math.min(x-self.x,r),z end
    return s
end
local function tick(s,t)
    local dt=t-s.time
    s.time=t
    Wards.update(s,dt)
    Vision.update(s,dt)
end
local s=arena()
assert(Wards.use(s,"Num4",3,0))
assert(not Wards.use(s,"4",3,0))
assert(Wards.use(s,"4",13,0))
local old=s.wards[1]
assert(s.wardRecharge==80 and s.wardCharges==0 and s.wards[2].x==8)
assert(not Wards.use(s,"4",5,0))
tick(s,80)
assert(Wards.use(s,"4",5,0) and #s.wards==2 and old.hp==0)
assert(not Wards.use(s,"Num5",0,4))
assert(Wards.use(s,"control",0,4) and s.gold==150)
assert(Wards.use(s,"control",0,7) and s.gold==150 and #s.wards==3)
assert(not Wards.use(s,"5",0,3))
tick(s,106)
assert(#s.wards==2)
tick(s,321)
assert(#s.wards==0 and s.wardCharges==2 and not s.wardRecharge)

s=arena()
local enemy={team=2,x=7,z=0,hp=3,maxHp=3,ward=true,control=false,expires=120}
s.wards={enemy}
tick(s,0)
assert(not Wards.pick(s,7,0) and not Wards.hit(s,s,enemy))
s.blocked=true
assert(Wards.use(s,"Num8"))
tick(s,.11)
assert(not enemy.disabledUntil)
s.blocked=false
tick(s,.24)
assert(Wards.pick(s,7,0)==enemy and enemy.disabledUntil>s.time)
assert(not Wards.use(s,"8"))
tick(s,9)
assert(not Wards.pick(s,7,0))
assert(Wards.use(s,"control",2,0))
tick(s,10)
assert(Wards.pick(s,7,0)==enemy)
for i=1,3 do assert(Wards.hit(s,s,enemy) and enemy.hp==3-i) end
assert(not Wards.hit(s,s,enemy) and s.gold==180)
tick(s,11)
assert(#s.wards==1 and not Wards.pick(s,7,0))

local count=0
local template={clone=function()
    count=count+1
    local t={}
    return {active=true,getTransform=function() return t end}
end}
s.impacts={}
for _,key in ipairs({"Crown","BlastWave","Shilling","TealShot","RedShot","IceFleck","FireFleck","HoneyWave","IceWave","FireWave"}) do
    s.impacts[key]={{obj=template}}
end
function Vec3(x,y,z) return {x=x,y=y,z=z} end
Quat={fromEuler=Vec3}
function s:height() return 0 end
function s:project() return .5,.5 end
tick(s,91)
assert(Wards.use(s,"8"))
for i=1,120 do Wards.draw(s) end
assert(count==28 and #s.cameraParts.IceFleck==25)
assert(not s.cameraParts.Cut and not s.cameraParts.BlastWave)
local rim=s.cameraParts.IceFleck[1].t
assert(math.abs(rim.position.z-s.z-8)<.001)
local ray=s.cameraParts.IceFleck[17].t
local before=ray.position.x
s.time=s.time+.5
Wards.draw(s)
assert(ray.position.x>before+3 and count==28)
tick(s,250)
Wards.draw(s)
for _,pool in pairs(s.cameraParts) do
    for _,part in ipairs(pool) do assert(not part.obj.active) end
end
s=arena()
local b={x=12,z=0,hp=1,team=2,bot=true,botIndex=3,jungler=true,range=3,cd=0,period=1}
s.teams[2]=b
tick(s,70)
assert(#s.wards==1 and s.wards[1].owner==b and b.sweepUntil==78)
print("Ward limits, recharge, sweep, detection, single payouts, bots and pooled hardware passed")
