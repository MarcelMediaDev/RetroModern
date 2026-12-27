-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Waves.lua
--  Description: Schedule, route and resolve the three council lanes.
-- =====================================================================================================================
local Waves={}
local speed,first,interval=4,15,30
-- Single file through the gates. Keep a little more room for the back line and sweeper.
local gap={0,2.25,4.5,8,10.25,12.5,15.5}
local middle={{-77,0},{-74,0},{-72,-4},{-58,-4},{-49,-2.6},{-39,-2},
    {-29,0},{-19,2},{-5,2.6},{-3,2.3},{-2,0},{-1.25,0}}
local flank={{-82,8},{-75,12},{-68,15},{-64,19},{-57,31},{-46,41},
    {-38,50},{-26,65},{-21,69.5},{-14,74},{-5,78.8},{-1.25,78.8}}

-- Round the corners once. Arc length keeps boots at constant speed on bends.
Waves.routes={flank,middle,flank}
local function road(points)
    for pass=1,3 do
        local curve={points[1]}
        for i=2,#points do
            local a,b=points[i-1],points[i]
            for k=1,3,2 do
                curve[#curve+1]={a[1]+(b[1]-a[1])*k/4,a[2]+(b[2]-a[2])*k/4}
            end
        end
        curve[#curve+1]=points[#points]
        points=curve
    end
    local length=0
    for i=1,#points-1 do
        local a,b=points[i],points[i+1]
        local dx,dz=b[1]-a[1],b[2]-a[2]
        local span=math.sqrt(dx*dx+dz*dz)
        a.start,a.span=length,span
        a.dx,a.dz=dx/span,dz/span
        length=length+span
    end
    points.length=length
    return points
end
local side=road(flank)
local roads={side,road(middle),side}
local function sample(path,i,d)
    while path[i+1].start and d>=path[i+1].start do i=i+1 end
    local a=path[i]
    return a[1]+(d-a.start)*a.dx,a[2]+(d-a.start)*a.dz,i
end

-- The captain takes the outside shoulder while the column closes up
-- into two shallow arcs. Keep the centre road clear of the training post.
local midLine={{-1.6,-2.6},{-1.25,0},{-1.6,2.6},{-8,-2.6},{-8.6,0},{-9,2.6},{-12,0}}
local outerLine={{-1.6,80.6},{-1.25,78},{-1.6,75.4},{-8.5,79.4},{-9,76.8},{-9.4,74.2},{-12,75}}
local function march(u,travel)
    local path=roads[u.lane]
    local stop=path.length-gap[u.rank]
    local d=math.min(travel-gap[u.rank],stop)
    local x,z,i=sample(path,u.segment,d)
    local tx,tz=sample(path,i,math.min(path.length,d+1.1))
    local sign=u.team==1 and 1 or -1
    local bank=u.lane==2 and sign or u.lane-2
    local target=(u.lane==2 and midLine or outerLine)[u.rank]
    local dx,dz=target[1]-x,target[2]-z
    local lead=u.rank==1 and 3 or u.rank==4 and 1 or 0
    local progress=math.min(1,math.max(0,(travel-path.length+lead)/(lead>0 and lead or (u.rank==5 and 3 or 4.5))))
    local shift=progress*progress*(3-2*progress)
    u.segment,u.x,u.z=i,(x+dx*shift)*sign,(z+dz*shift)*bank
    u.moving=progress<1
    local turn=math.min(1,(1-progress)*3)
    if progress>0 then tx,tz=target[1],target[2] end
    u.yaw=math.atan(((x-tx)*turn+turn-1)*sign,(z-tz)*turn*bank)
end

local grid=require("Trails")
local stats={
    Melee ={hp=455,damage=13,range=3.3,period=1.55,swing=.78},
    Ranged={hp=270,damage=15,range=8.2,period=1.95,swing=.94,velocity=12},
    Siege ={hp=765,damage=35,range=5.2,period=2.35,swing=1.14,velocity=20}
}

function Waves.new()
    local s={time=0,wave=0,units={},pool={},fade=1,nextSpawn=first,rank=1}
    -- Three full columns per lane. Survivors can push across the river
    -- and meet the next two waves without borrowing a live actor's rig.
    for slot=1,126 do
        local rank=(slot-1)%7+1
        local role=rank<=3 and "Melee" or rank<=6 and "Ranged" or "Siege"
        s.pool[slot]={slot=slot,team=(slot-1)%42<21 and 1 or 2,lane=(slot-1)//7%3+1,rank=rank,
            role=role,stats=stats[role],hp=0,bolt={}}
    end
    return s
end

local function openLane(match,u)
    if not match or not match.structures then return false end
    -- Enemy base structures use mirrored lane indices.
    local inhibitor=match.structures[u.team==1 and 26+(4-u.lane) or 11+u.lane]
    return inhibitor and inhibitor.hp<=0
end
local function deploy(s,match)
    if s.rank==1 then s.wave=s.wave+1 end
    local bonus=math.min(15,(s.wave-1)//3)
    local base=42*((s.wave-1)%3)
    for i=s.rank,42,7 do
        local u=s.pool[base+i]
        local reinforced=u.rank==7 and openLane(match,u)
        if not u.active and (u.rank<7 or s.wave%3==0 or s.time>=1500 or reinforced) then
            u.formed,u.retry,u.viaX,u.distance=false,0,nil,0
            u.retire=s.nextSpawn+3*interval-1
            u.active,u.wave,u.segment,u.travel=true,s.wave,1,gap[u.rank]
            u.maxHp=u.stats.hp+bonus*18
            u.reinforced=reinforced
            u.hp,u.damage=u.maxHp,u.stats.damage+bonus
            if reinforced then
                local pressure=math.min(1,math.max(0,(s.time-1200)/420))
                u.maxHp=u.maxHp+180+math.floor(240*pressure)
                u.hp,u.damage=u.maxHp,u.damage+12+math.floor(16*pressure)
            end
            u.flash,u.burn,u.cd,u.think,u.aggro,u.attacker=0,0,0,0,0,nil
            u.dead,u.attack,u.shot,u.target,u.dashed,u.push=nil,nil,nil,nil,nil,nil
            u.siege=nil
            u.pinned,u.stunned,u.hindered,u.scaldEnd=nil,nil,nil,nil
            u.strike,u.returning,u.leashX,u.leashZ=nil,false,nil,nil
            march(u,u.travel)
            u.routeX,u.routeZ=u.x,u.z
            s.units[#s.units+1]=u
        end
    end
    if s.rank==7 then
        s.rank,s.nextSpawn=1,(s.first or first)+s.wave*interval
    else
        s.rank=s.rank+1
        s.nextSpawn=(s.first or first)+(s.wave-1)*interval+gap[s.rank]/speed
    end
end

local function distance2(a,b)
    local x,z=a.x-b.x,a.z-b.z
    return x*x+z*z
end

local function hurt(s,u,amount,player)
    if u.hp<=0 then return false end
    u.hp,u.flash=math.max(0,u.hp-amount),.13
    if u.hp>0 then return false end
    u.dead,u.moving,u.attack,u.burn,u.target=0,false,nil,0,nil
    if s and s.onMinionDeath then s:onMinionDeath(u,player) end
    return true
end

local function defend(s,u,attacker)
    -- Nearby workers defend the struck colleague even if it died.
    for _,v in ipairs(s.drill.units) do
        if v.team==u.team and v.hp>0 and distance2(u,v)<49 then
            v.aggro,v.think,v.attacker=2.35,0,attacker
            if v==u then
                v.returning=false
                if not v.leashX then v.leashX,v.leashZ=v.x,v.z end
            end
        end
    end
end

-- Workers near a champion struck by an enemy champion turn on the attacker.
function Waves.rally(s,victim,attacker)
    for _,v in ipairs(s.drill.units) do
        if v.team==victim.team and v.hp>0 and distance2(victim,v)<64 then
            v.aggro,v.think,v.attacker=2.35,0,attacker
        end
    end
end

function Waves.damage(s,u,amount)
    if u.team~=2 or u.hp<=0 or not u.active then return false end
    defend(s,u,s)
    return hurt(s,u,amount,true)
end

local function open(x,z)
    local row=grid[129+math.floor(z+.5)]
    return row and row:byte(129+math.floor(x+.5))==46
end

local function straight(x,z,tx,tz)
    local dx,dz=tx-x,tz-z
    local n=math.ceil(math.sqrt(dx*dx+dz*dz)*2)
    for i=1,n do
        if not open(x+dx*i/n,z+dz*i/n) then return false end
    end
    return true
end

function Waves.strike(s,u,amount,source)
    if source and source.bot and u.hp>0 and u.team~=source.team then defend(s,u,source) end
    return hurt(s,u,amount,false)
end

local function clear(u,v)
    return straight(u.x,u.z,v.x,v.z)
end

local function acquire(d,u,s)
    local attacker=u.attacker
    if u.aggro>0 and attacker and attacker.hp>0 and not attacker.unseen
        and distance2(attacker,u)<100 and clear(u,attacker) then return attacker end
    local nearest,limit=nil,math.max(12,u.stats.range+1)^2
    for _,v in ipairs(d.units) do
        if v.team~=u.team and not v.unseen and v.lane==u.lane and v.hp>0 and (u.formed or v.wave~=u.wave) then
            local r=distance2(u,v)
            if r<limit and clear(u,v) then nearest,limit=v,r end
        end
    end
    if nearest then return nearest end
    if not s then return end
    limit=u.formed and 100 or 36
    if not s.teams then
        if u.team==2 and not s.unseen and s.hp>0 and distance2(s,u)<limit and clear(u,s) then return s end
        return
    end
    for _,hero in ipairs(s.teams) do
        if hero.team~=u.team and hero.hp>0 and not hero.unseen then
            local r=distance2(u,hero)
            if r<limit and clear(u,hero) then nearest,limit=hero,r end
        end
    end
    return nearest
end

local function impact(s,u,v)
    if v.hp<=0 or (v.structure and v.locked) then return end
    if s and s.onImpact then s:onImpact(u,v) end
    if v.structure then
        s:onSiegeHit(u,v)
    elseif v==s or v.bot then
        if s.onMinionStrike then s:onMinionStrike(u,math.max(1,math.floor(u.damage*.55+.5)),v) end
    else
        hurt(s,v,u.damage,false)
    end
end

local function projectile(s,u,dt)
    local b=u.shot
    local v=b.target
    b.progress=math.min(1,b.progress+dt/b.duration)
    local t=b.progress
    b.x,b.z=b.x0+(v.x-b.x0)*t,b.z0+(v.z-b.z0)*t
    b.y=1.1+(u.role=="Siege" and 10 or 1.5)*t*(1-t)
    if t>=1 then
        u.shot=nil
        impact(s,u,v)
    end
end

function Waves.structureReach(u,t)
    return (u.role=="Melee" and 3.6 or 8)+t.radius
end

local function swing(s,u,dt)
    local v=u.strike
    local t=u.attack
    u.attack=t+dt/u.stats.swing
    if t<.45 and u.attack>=.45 and v.hp>0 and
        (v.structure and not v.locked and v.team~=u.team and distance2(u,v)<=(Waves.structureReach(u,v)+.7)^2
        or not v.structure and distance2(u,v)<(u.stats.range+.7)^2 and clear(u,v)) then
        if u.stats.velocity then
            local b=u.bolt
            b.x0,b.z0,b.x,b.y,b.z=u.x,u.z,u.x,1.1,u.z
            b.target,b.progress,b.duration=v,0,math.max(.12,math.sqrt(distance2(u,v))/u.stats.velocity)
            u.shot=b
            if s and s.onShot then s:onShot(u,v,b.duration) end
        else
            impact(s,u,v)
        end
    end
    if u.attack>=1 then u.attack,u.strike=nil,nil end
end

-- A hook or a crowded fight can leave a returning unit on the wrong
-- shoulder of a bend. Look for one clear dogleg around that obstacle.
local function detour(u,x,z,step)
    local best=math.huge
    for r=1,8 do
        for i=0,11 do
            local angle=i*math.pi/6
            local a,b=u.x+r*math.cos(angle),u.z+r*math.sin(angle)
            local cost=r+math.sqrt((a-x)^2+(b-z)^2)
            -- A coarse line sample can skip the corner blocking the first footstep.
            if cost<best and open(u.x+(a-u.x)*step/r,u.z+(b-u.z)*step/r)
                and straight(u.x,u.z,a,b) and straight(a,b,x,z) then
                best,u.viaX,u.viaZ=cost,a,b
            end
        end
        if best<math.huge then return end
    end
end

local function move(u,x,z,dt,slop)
    if u.viaX then
        if (u.x-u.viaX)^2+(u.z-u.viaZ)^2<.25 then u.viaX=nil
        else x,z=u.viaX,u.viaZ end
    end
    local dx,dz=x-u.x,z-u.z
    local span=math.sqrt(dx*dx+dz*dz)
    if span<(u.viaX and .001 or slop or .001) then return not u.viaX end
    local step=math.min(span,dt*speed)
    local tx,tz=u.x+dx*step/span,u.z+dz*step/span
    if not open(tx,tz) then
        if u.retry<=0 then
            u.viaX=nil
            detour(u,x,z,dt*speed)
            u.retry=.35
        end
        return false
    end
    x,z=tx,tz
    u.x,u.z=x,z
    u.yaw,u.moving=math.atan(-dx,-dz),true
    return step==span and not u.viaX
end

-- Follow the lane until the near side of the structure is accessible.
function Waves.closeOnStructure(u,t,dt,time)
    local scale=(Waves.structureReach(u,t)-.5)/math.sqrt(distance2(u,t))
    local x,z=t.x+(u.x-t.x)*scale,t.z+(u.z-t.z)*scale
    if not straight(u.x,u.z,x,z) then return false end
    if u.viaX then return false end
    u.moving=false
    if (u.pinned or 0)<=time then
        if (u.hindered or 0)>time then dt=dt*u.slowFactor end
        if dt<=0 then return true end
        u.retry=u.retry-dt
        move(u,x,z,dt)
        if not u.moving then return false end
    end
    return true
end

-- Rejoin ahead of the nearest point, never back at the start of a chase.
-- Advancing by arc length gives displaced workers separate merge points.
local function merge(u)
    local path=roads[u.lane]
    local sign=u.team==1 and 1 or -1
    local bank=u.lane==2 and sign or u.lane-2
    local x,z=u.x*sign,u.z*bank
    local best,along=math.huge,u.travel-gap[u.rank]
    for i=u.segment,#path-1 do
        local p=path[i]
        local dx,dz=x-p[1],z-p[2]
        local d=math.max(0,math.min(p.span,dx*p.dx+dz*p.dz))
        local r=(dx-d*p.dx)^2+(dz-d*p.dz)^2
        if r<best then best,along=r,p.start+d end
        if p.start>along+18 then break end
    end
    u.travel=math.max(u.travel,math.min(path.length,along+gap[u.rank]+1.9))
    u.viaX=nil
end

local function advance(u,dt)
    local path=roads[u.lane]
    if not u.formed then
        local x,z=u.x,u.z
        if (x-u.routeX)^2+(z-u.routeZ)^2<2.5^2 then
            u.travel=u.travel+speed*dt
        end
        march(u,u.travel)
        u.routeX,u.routeZ=u.x,u.z
        local dx,dz=u.x-x,u.z-z
        if dx*dx+dz*dz>(dt*9)^2 then
            u.x,u.z=x,z
            move(u,u.routeX,u.routeZ,dt*1.25)
        end
        u.formed=not u.moving
        return
    end
    local sign=u.team==1 and 1 or -1
    local bank=u.lane==2 and -sign or u.lane-2
    local i=u.push or #path
    -- A chase may have already carried this worker past several points.
    while i>1 do
        local a,b=path[i],path[i-1]
        local dx,dz=(a[1]-b[1])*sign,(b[2]-a[2])*bank
        if (u.x+a[1]*sign)*dx+(u.z-a[2]*bank)*dz<0 or
            not straight(u.x,u.z,-b[1]*sign,b[2]*bank) then break end
        i=i-1
        u.push=i
    end
    local p=path[i]
    -- Use parallel files instead of funnelling every survivor into one point.
    local x,z=-p[1]*sign,p[2]*bank
    local nextPoint=path[math.max(1,i-1)]
    local dx,dz=-nextPoint[1]*sign-x,nextPoint[2]*bank-z
    local offset=u.rank==7 and 0 or ((u.rank-1)%3-1)*1.8
    local k=offset/math.max(.01,math.sqrt(dx*dx+dz*dz))
    if offset~=0 and open(x-dz*k,z+dx*k) and straight(u.x,u.z,x-dz*k,z+dx*k) then
        x,z=x-dz*k,z+dx*k
    end
    if move(u,x,z,dt,1.05) then
        u.push=i-1
        if i==1 then u.dead,u.hp,u.moving=0,0,false end
    end
end

local function think(d,u,s,dt)
    u.moving=false
    u.retry=u.retry-dt
    u.cd,u.aggro,u.think=u.cd-dt,math.max(0,u.aggro-dt),u.think-dt
    if u.target and u.target.unseen then u.target,u.think=nil,0 end
    if u.strike and u.strike.unseen then u.attack,u.strike=nil,nil end
    if u.attack then swing(s,u,dt) return end
    if (u.pinned or 0)>d.time then dt=0
    elseif (u.hindered or 0)>d.time then dt=dt*u.slowFactor end

    local v=u.target
    if u.think<=0 or (v and v.hp<=0) then
        u.think=.16
        if not v or v.hp<=0 or v==s or v.bot or u.aggro>0 or distance2(u,v)>16^2 or not clear(u,v) then
            v=acquire(d,u,s)
        end
        u.target=v
    end
    if v then
        if not u.leashX then u.leashX,u.leashZ=u.x,u.z end
        local r=distance2(u,v)
        -- Keep a little slack once engaged so crowd spacing cannot nudge a worker out of the fight.
        local reach=u.stats.range+(u.engaged==v and .6 or 0)
        if r<=reach*reach then
            u.engaged=v
            u.yaw=math.atan(u.x-v.x,u.z-v.z)
            if u.cd<=0 then
                u.cd,u.attack,u.strike=u.stats.period,0,v
            end
            return
        end
        u.engaged=nil
        if (v.x-u.leashX)^2+(v.z-u.leashZ)^2<=16^2 then
            -- Fan out around the target instead of queuing behind the nearest colleague.
            local len=math.sqrt(r)
            local spread=((u.slot*7)%5-2)*.42
            local c,n=math.cos(spread),math.sin(spread)
            local dx,dz=(u.x-v.x)/len,(u.z-v.z)/len
            local stand=u.stats.range*.85
            local x,z=v.x+(dx*c-dz*n)*stand,v.z+(dx*n+dz*c)*stand
            if not open(x,z) then x,z=v.x,v.z end
            move(u,x,z,dt)
            return
        end
        u.target,u.aggro=nil,0
    end
    if u.leashX then
        if not u.formed then merge(u) end
        u.leashX,u.leashZ,u.viaX=nil,nil,nil
    end
    advance(u,dt)
end

-- A split correction keeps shoulder room even when a second column
-- catches the first. Never push a boot across an impassable grid cell.
local function separate(d,s,dt)
    for i,u in ipairs(d.units) do
        if u.hp>0 then
            if s and s.hp>0 and u.moving and s.pose~="run" and d.playerX==s.x and d.playerZ==s.z then
                local r=distance2(u,s)
                local radius=u.rank==7 and 2.1 or 1.7
                if r<radius*radius then
                    -- Project the foot soldier around a stationary champion
                    -- rather than pushing the player off their attack spot.
                    local dx,dz=u.x-s.x,u.z-s.z
                    local along,across=math.sin(u.yaw),math.cos(u.yaw)
                    if dx*along+dz*across>0 then
                        local sign=dx*across-dz*along>=0 and 1 or -1
                        dx,dz=dx+sign*across*.9,dz-sign*along*.9
                    end
                    local norm=math.sqrt(dx*dx+dz*dz)
                    if norm<.001 then dx,dz,norm=across,-along,1 end
                    local step=math.min(10*dt,radius-math.sqrt(r))/norm
                    local x,z=u.x+dx*step,u.z+dz*step
                    if open(x,z) then u.x,u.z=x,z end
                end
            end
            if s and s.enemies then
                for _,post in ipairs(s.enemies) do
                    local r=distance2(u,post)
                    if post.hp>0 and r<1.9^2 and r>.001 then
                        local mult=1.9/math.sqrt(r)
                        local x,z=post.x+(u.x-post.x)*mult,post.z+(u.z-post.z)*mult
                        if open(x,z) then u.x,u.z=x,z end
                    end
                end
            end
            for j=1,i-1 do
                local v=d.units[j]
                if v.lane==u.lane and v.hp>0 then
                    local dx,dz=u.x-v.x,u.z-v.z
                    local r=dx*dx+dz*dz
                    local span=(u.rank==7 or v.rank==7) and 1.95 or 1.61
                    if r<span*span then
                        if r<1e-8 then dx,dz,r=0,.001,.000001 end
                        -- Ease crowds apart at walking pace rather than snapping half the overlap each tick.
                        local gap=math.sqrt(r)
                        local scale=math.min(.5*(span-gap),1.6*dt)/gap
                        dx,dz=dx*scale,dz*scale
                        local a,b=open(u.x+dx,u.z+dz),open(v.x-dx,v.z-dz)
                        if a then u.x,u.z=u.x+dx,u.z+dz end
                        if b then v.x,v.z=v.x-dx,v.z-dz end
                    end
                end
            end
        end
    end
end

local function tick(d,dt,s)
    d.time=d.time+dt
    while d.time+1e-8>=d.nextSpawn do deploy(d,s) end
    for i=#d.units,1,-1 do
        local u=d.units[i]
        u.beforeX,u.beforeZ=u.x,u.z
        if u.shot then projectile(s,u,dt) end
        u.flash=math.max(0,u.flash-dt)
        -- End a stalled siege before its third replacement reaches the
        -- gate. This is a withdrawal, never an XP or last-hit event.
        if u.hp>0 and d.time>=u.retire then u.dead,u.hp,u.moving=0,0,false end
        if u.dead then
            u.dead=u.dead+dt
            if u.dead>=.7 and not u.shot then
                if s then
                    if s.focus==u then s.focus=nil end
                    if s.hover==u then s.hover=nil end
                end
                u.active=false
                table.remove(d.units,i)
            end
        else
            if (u.stunned or 0)>d.time then u.moving=false
            elseif not (s and s.siegeTarget and s:siegeTarget(u,dt)) then think(d,u,s,dt) end
        end
    end
    separate(d,s,dt)
    for _,u in ipairs(d.units) do
        if u.moving then
            u.distance=u.distance+math.sqrt((u.x-u.beforeX)^2+(u.z-u.beforeZ)^2)
        end
    end
end

function Waves.update(d,dt,s)
    while dt>1/30 do
        tick(d,1/30,s)
        dt=dt-1/30
    end
    if dt>1e-8 then tick(d,dt,s) end
    if s then d.playerX,d.playerZ=s.x,s.z end
end
return Waves
