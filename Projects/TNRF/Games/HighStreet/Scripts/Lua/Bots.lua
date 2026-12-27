-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Bots.lua
--  Description: Advance rival crews along their assigned lanes and resolve telegraphed attacks.
-- =====================================================================================================================

local Gear=require("Gear")
local Combat=require("Combat")
local Impact=require("Impact")
local Spells=require("BotSpells")
local Bots={}
local grid=require("Trails")
local routes=require("Waves").routes
local sqrt,floor=math.sqrt,math.floor
local origin=(#grid+1)//2
local function open(x,z)
    local row=grid[origin+floor(z+.5)]
    return row and x>=1-origin and row:byte(origin+floor(x+.5))==46
end

local function clear(x,z,u,v)
    local a,b=floor(x+.5),floor(z+.5)
    local sx,sz=u>x and 1 or -1,v>z and 1 or -1
    local dx,dz=math.abs(u-x),math.abs(v-z)
    local endX,endZ=floor(u+.5),floor(v+.5)
    while a~=endX or b~=endZ do
        local tx=a==endX and math.huge or math.abs(a+.5*sx-x)*dz
        local tz=b==endZ and math.huge or math.abs(b+.5*sz-z)*dx
        if tx==tz and (not open(a+sx,b) or not open(a,b+sz)) then return false end
        if tx<=tz then a=a+sx end
        if tz<=tx then b=b+sz end
        if not open(a,b) then return false end
    end
    return true
end

local function distance(u,v)
    return sqrt((u.x-v.x)^2+(u.z-v.z)^2)
end

local function radius(v)
    if v.neutral then return (v.scale or 0)*.86 end
    return v.structure and (v.radius or 1.5) or 0
end

-- Structures occupy blocked cells. Test vision up to their near edge.
local function visible(u,v)
    local f=math.min(1,(radius(v)+(v.structure and .8 or .15))/math.max(.001,distance(u,v)))
    return clear(u.x,u.z,v.x+(u.x-v.x)*f,v.z+(u.z-v.z)*f)
end

function Bots.reset(u)
    u.shopping=nil
    u.recall,u.lastHurt,u.wisp=nil,nil,nil
    u.lane,u.rally=u.homeLane or u.lane,nil
    u.attack,u.target,u.strike,u.viaX=nil,nil,nil,nil
    u.waypoint,u.cd,u.moving,u.retry=1,0,false,0
    u.cast,u.intent,u.goal,u.gx,u.returning,u.think=nil,nil,nil,nil,nil,nil
    u.returning=u.padX~=nil
    u.scan=((u.seat or u.botIndex)%5)*.025
end

local function point(u,i)
    local path=routes[u.lane]
    local sign=u.team==1 and 1 or -1
    -- Rally between the final two guards. Walking to the core itself would
    -- pin a flanking melee hero against its collision circle.
    if i==2*#path+1 and u.lane~=2 then return 73*sign,8*(u.lane-2) end
    if i>2*#path then return 74*sign,0 end
    if i>#path then
        i=2*#path+1-i
        sign=-sign
    end
    local k=path[i]
    return k[1]*sign,k[2]*(u.lane==2 and sign or u.lane-2)
end

local function approach(u,x,z,dt)
    if u.immobile then return end
    dt=dt*(u.walkRate or 1)
    local dx,dz=x-u.x,z-u.z
    local d=sqrt(dx*dx+dz*dz)
    if d<.05 then return end
    local step=math.min(d,dt*Combat.walkSpeed)
    local tx,tz=u.x+dx*step/d,u.z+dz*step/d
    if open(tx,tz) then
        u.moving,u.yaw,u.x,u.z=true,math.atan(-dx,-dz),tx,tz
    elseif u.retry<=0 then
        -- Route around the base of a tower. Reuse the same detour until reached.
        local best=math.huge
        for r=2,8,2 do
            for i=0,15 do
                local angle=i*math.pi/8
                local a,b=u.x+r*math.cos(angle),u.z+r*math.sin(angle)
                local cost=sqrt((x-a)^2+(z-b)^2)+r
                if cost<best and clear(u.x,u.z,a,b) and clear(a,b,x,z) then
                    best,u.viaX,u.viaZ=cost,a,b
                end
            end
            if u.viaX then break end
        end
        u.retry=.25
    end
end

-- Search only when changing destination or dislodged from a route. Scratch
-- storage is shared by sequential searches, never saved on a live actor.
local width=#grid
local dirs={1,-1,width,-width}
local marks,parent,cost,heap={},{},{},{}
local generation=0
local function unpackCell(k)
    return (k-1)%width+1-origin,(k-1)//width+1-origin
end
local function route(u,x,z)
    generation=generation+1
    local start=(origin+floor(u.z+.5)-1)*width+origin+floor(u.x+.5)
    local n,closest,near=1,start,math.huge
    heap[1],marks[start],cost[start]=start,generation,0
    -- Greedy best-first search. A blocked goal (e.g. a pit wall) is
    -- approached from the nearest open cell instead of crossing the wall.
    for visit=1,1800 do
        if n==0 then break end
        local cell,last=heap[1],heap[n]
        n=n-1
        local j=1
        while 2*j<=n do
            local k=2*j
            if k<n and cost[heap[k+1]]<cost[heap[k]] then k=k+1 end
            if cost[last]<=cost[heap[k]] then break end
            heap[j],j=heap[k],k
        end
        heap[j]=last
        local a,b=unpackCell(cell)
        local d=(a-x)^2+(b-z)^2
        if d<near then closest,near=cell,d end
        if d<=.51 then break end
        for _,dir in ipairs(dirs) do
            local id=cell+dir
            if marks[id]~=generation then
                marks[id]=generation
                local px,pz=unpackCell(id)
                if open(px,pz) then
                    parent[id],cost[id]=cell,(px-x)^2+(pz-z)^2
                    n=n+1
                    local i=n
                    while i>1 and cost[heap[i//2]]>cost[id] do
                        heap[i]=heap[i//2]
                        i=i//2
                    end
                    heap[i]=id
                end
            end
        end
    end
    local path=u.trail or {}
    local i=0
    while closest~=start do
        i=i+1
        path[i]=closest
        closest=parent[closest]
    end
    u.trail,u.cursor,u.gx,u.gz=path,i,x,z
end

local function travel(u,x,z,dt)
    if not u.gx or (x-u.gx)^2+(z-u.gz)^2>16 then
        route(u,x,z)
    end
    local i=u.cursor
    if i>0 then
        local tx,tz=unpackCell(u.trail[i])
        if (tx-u.x)^2+(tz-u.z)^2<.003 then i=i-1 end
        while i>1 and clear(u.x,u.z,unpackCell(u.trail[i-1])) do i=i-1 end
        u.cursor=i
        if i>0 then
            x,z=unpackCell(u.trail[i])
        end
    end
    local px,pz=u.x,u.z
    approach(u,x,z,dt)
    if u.x==px and u.z==pz and u.retry==.25 then u.gx=nil end
end

local function rejoin(u)
    local best=math.huge
    for i=1,2*#routes[u.lane] do
        local x,z=point(u,i)
        local d=(x-u.x)^2+(z-u.z)^2
        if d<best then best,u.waypoint=d,i end
    end
    u.returning=true
end

-- One call per team. Use allied wave positions and revealed threats only.
-- Commit to a lane for a few seconds instead of chasing a different wave every scan.
local function callLane(s,team,call)
    local sign=team==1 and 1 or -1
    local danger,push,back,front=nil,nil,49,31
    for _,v in ipairs(s.drill.units) do
        if v.hp>0 and v.lane then
            local advance=v.x*sign
            if v.team==team then
                if advance>front then push,front=v,advance end
            elseif not v.unseen and -advance>back then
                danger,back=v,-advance
            end
        end
    end
    for _,v in ipairs(s.teams) do
        if v.team~=team and v.hp>0 and not v.unseen and -v.x*sign>math.max(58,back) then
            danger,back=v,-v.x*sign
        end
    end
    if danger then
        local lane=math.abs(danger.z)<10 and 2 or danger.z<0 and 1 or 3
        call.lane,call.guard,call.expires=lane,true,s.time+5
        call.lastStand=back>68 and front<64
        call.x,call.z=danger.x,danger.z
        return
    end
    if call.expires and s.time<call.expires then return end
    call.lane,call.guard,call.lastStand,call.group=nil,false,false,false
    -- From twenty minutes both teams group mid and push with the wave.
    if s.time>=1200 then
        local lead,front=nil,-200
        for _,v in ipairs(s.drill.units) do
            if v.team==team and v.hp>0 and v.lane==2 and v.x*sign>front then lead,front=v,v.x*sign end
        end
        call.lane,call.group,call.expires=2,true,s.time+6
        if lead then call.x,call.z=lead.x,lead.z else call.x,call.z=8*sign,0 end
        return
    end
    local buff=team==1 and s.dredge or team==2 and s.enemyDredge
    if push and (s.time>=600 or buff or front>56) then
        local escort=0
        for _,v in ipairs(s.drill.units) do
            if v.team==team and v.hp>0 and v.lane==push.lane and distance(v,push)<18 then escort=escort+1 end
        end
        if escort>=3 then
            call.lane,call.x,call.z,call.expires=push.lane,push.x,push.z,s.time+12
        end
    end
end

-- Read the public pit timer once per team. Count visible opposition and
-- allies who can actually join the fight, not units behind the pit wall.
local function callPit(s,team,call)
    local pit=s.jungle and s.jungle.units[9]
    call.baron,call.startPit,call.fallBack=nil,false,false
    if not pit or pit.role~="baron" or
        (pit.hp<=0 and (not pit.spawnAt or pit.spawnAt>s.time+22)) then return end
    -- A single side wave can be answered by its laner. Pull the river
    -- group back only when the enemy breaks through to the inhibitors.
    if call.guard and math.abs(call.x)>=68 then return end
    local allies,enemies,available,reinforcing=0,0,0,0
    for _,v in ipairs(s.teams) do
        if v.hp>0 and (v.team==team or not v.unseen) then
            local near=distance(v,pit)<15 and
                (clear(v.x,v.z,pit.x,pit.z) or clear(v.x,v.z,pit.x-6,pit.z))
            if v.team==team then
                if near or (v.bot and v.intent~="retreat" and v.hp>v.maxHp*.25) then available=available+1 end
                if near then allies=allies+1 end
                if v.goal==pit and not near and distance(v,pit)<20 then reinforcing=reinforcing+1 end
            elseif near then enemies=enemies+1 end
        end
    end
    -- A surviving jungler can steal an exposed, nearly dead boss. Otherwise
    -- collect reinforcements before starting or walking into a larger team.
    if available<2 and allies==0 and reinforcing==0 then return end
    call.baron=pit
    call.fallBack=enemies>=2 and allies+reinforcing<math.max(2,enemies-1)
    call.startPit=allies>=2 and allies>=enemies
end

local function rotate(u,lane,call)
    local guard=call and call.guard and lane or nil
    local recall=guard and u.rally~=guard and (u.x-call.x)^2+(u.z-call.z)^2>18^2
    u.rally=guard
    if u.lane==lane and not recall then return end
    u.lane,u.gx,u.viaX=lane,nil,nil
    if not call then rejoin(u) return end
    local best=math.huge
    for i=1,2*#routes[lane] do
        local x,z=point(u,i)
        local d=(x-call.x)^2+(z-call.z)^2
        if d<best then best,u.waypoint=d,i end
    end
    u.waypoint=math.max(1,u.waypoint-1)
    u.returning=true
end

local function plan(s,u)
    local units=s.jungle and s.jungle.units
    if not units or not units[1] then return "lane" end
    u.jungler=u.botIndex==2 or u.botIndex==6
    local retreat=.19
    if s.time<480 and not u.jungler and s.teams then
        local outnumbered=0
        for _,v in ipairs(s.teams) do
            if v.hp>0 and (v.team==u.team or not v.unseen) and distance(u,v)<16 then
                outnumbered=outnumbered+(v.team==u.team and -1 or 1)
            end
        end
        retreat=outnumbered>0 and .51 or .32
    end
    -- Bank a completed purchase between fights, away from active objectives.
    if u.padX and u.gold and u.gold>=1400 and not u.buildComplete and not u.target and not u.rally
        and (s.time>=(u.shopAfter or 0)) and (u.x-u.padX)^2+(u.z-u.padZ)^2>18^2 then
        u.shopping=true
    end
    if u.shopping and (u.x-u.padX)^2+(u.z-u.padZ)^2<=4.15^2 then u.shopping=nil end
    if u.shopping or u.hp<u.maxHp*retreat or (u.intent=="retreat" and u.hp<u.maxHp*.82) then
        u.rally=nil
        return "retreat"
    end
    u.homeLane=u.homeLane or u.lane
    local call=s.calls and s.calls[u.team]
    local support=u.botIndex==4 or u.botIndex==9
    local flex=u.jungler or support or u.homeLane==2
    local baron=call and call.baron
    if baron and (baron.hp>0 or (baron.spawnAt and baron.spawnAt<=s.time+22)) and
        (flex or u.homeLane==1 or distance(u,baron)<28) and
        not (call.guard and u.homeLane==call.lane and not u.jungler and not support) then
        return "objective",baron
    end
    local clearing=u.jungler and s.time<300
    if call and call.guard and (call.lastStand or (not clearing and (flex or u.homeLane==call.lane))) then
        rotate(u,call.lane,call)
        return "lane"
    end
    -- Spend a live Dredge buff escorting the strongest wave before diverting to smaller pits.
    local boost=u.team==1 and s.dredge or u.team==2 and s.enemyDredge
    if call and call.lane and not call.guard and boost and boost>s.time then
        rotate(u,call.lane,call)
        return "lane"
    end
    -- Junglers and the nearby duo rotate first. The far lane keeps pushing.
    local pick,best=nil,math.huge
    for i=7,#units do
        local v=units[i]
        if v.role~="baron" and (v.hp>0 or (v.spawnAt and v.spawnAt-s.time<12)) then
            local d=distance(u,v)
            local nearLane=v.z>0 and 3 or 1
            if (u.jungler or u.homeLane==nearLane or (u.homeLane==2 and d<65)) and d<best then
                pick,best=v,d
            end
        end
    end
    if pick then return "objective",pick end
    -- Side lanes and the jungle stop holding anyone once the mid group is called.
    if call and call.group and not call.guard then
        rotate(u,2,call)
        return "lane"
    end
    if call and call.lane and not call.guard and flex and not clearing then
        rotate(u,call.lane,call)
        return "lane"
    end
    rotate(u,u.homeLane)
    if not u.jungler then return "lane" end
    if u.intent=="gank" and u.goal and not u.goal.unseen and u.goal.hp>0 and s.time<u.untilTime
        and u.goal.x*(u.team==1 and 1 or -1)<22 then return "gank",u.goal end
    if u.intent=="camp" and u.goal and u.goal.hp>0 then return "camp",u.goal end
    if s.teams and s.time>=72 and s.time>=(u.nextGank or 0) then
        for _,v in ipairs(s.teams) do
            if v.team~=u.team and v.hp>0 and not v.unseen and not v.jungler then
                local push=v.x*(u.team==1 and 1 or -1)
                local d=distance(u,v)
                local score=d+push*.5+v.hp/v.maxHp*16
                local supported=false
                for _,ally in ipairs(s.teams) do
                    if ally~=u and ally.team==u.team and ally.hp>0 and distance(ally,v)<15 then
                        supported=true
                        score=score-13
                    end
                end
                if d<=45 and push<17 and (v.hp<=v.maxHp*.6 or (supported and push< -5))
                    and score<best then pick,best=v,score end
            end
        end
        if pick then
            u.untilTime,u.nextGank=s.time+12,s.time+60
            return "gank",pick
        end
    end
    local first=u.team==1 and 1 or 4
    -- A vacant jungle is downtime between clears, never an extra mid seat.
    local nextCamp
    for i=first,first+2 do
        local v=units[i]
        if v.hp>0 then
            local d=distance(u,v)
            if d<best then pick,best=v,d end
        elseif v.spawnAt and (not nextCamp or v.spawnAt<nextCamp.spawnAt) then
            nextCamp=v
        end
    end
    if pick then return "camp",pick end
    if nextCamp and (s.time<55 or nextCamp.spawnAt-s.time<=15) then return "camp",nextCamp end
    -- Patrol the river-side den and the nearby buff until a camp or play opens.
    local patrol=units[first+1]
    if u.intent=="camp" and (u.goal==patrol or u.goal==units[first]) then
        patrol=u.goal
        if distance(u,patrol)<2 then patrol=patrol==units[first] and units[first+1] or units[first] end
    end
    return "camp",patrol
end

local function decide(s,u)
    local intent,goal=plan(s,u)
    if u.intent~=intent or u.goal~=goal then
        if intent=="lane" and u.intent and not u.returning then rejoin(u) end
        if intent~="lane" then u.returning=nil end
        u.intent,u.goal,u.gx,u.viaX=intent,goal,nil,nil
    end
    u.think=s.time+.45+(u.seat or u.botIndex)*.017
end

local function consider(u,v,best,score,bias)
    if not v or v.unseen or v.hp<=0 or v.team==u.team or (v.structure and v.locked) then return best,score end
    local d=distance(u,v)-radius(v)
    if d>math.max(11,u.range+2) then return best,score end
    local rank=d+bias-(v.hp<=u.damage and 5 or 0)-(v==u.target and 1.6 or 0)
    if rank<score and visible(u,v) then return v,rank end
    return best,score
end

-- Prefer a wounded champion already being pressed by a nearby ally.
-- A shared target never bypasses sight, range or the wall test in consider.
local function champion(s,u,v,best,score)
    if v.team==u.team or v.unseen or v.hp<=0 or distance(u,v)>math.max(11,u.range+2) then return best,score end
    -- Crossing a lane between camps must not turn into an unscheduled chase.
    if u.intent=="camp" and distance(u.goal,v)>10 and s.time-(u.lastHurt or -10)>2 then
        return best,score
    end
    local bias=v.maxHp and 3*(v.hp/v.maxHp-1) or 0
    for _,ally in ipairs(s.bots) do
        if ally~=u and ally.team==u.team and ally.hp>0 and ally.target==v and distance(ally,v)<11 then
            bias=bias-3.6
            break
        end
    end
    return consider(u,v,best,score,bias)
end

-- Match.acquire fires on a worker before a champion. An escort behind us
-- offers no protection until it actually crosses the tower's 12 m boundary.
local function screened(s,u,t)
    for _,v in ipairs(s.drill.units) do
        if v.team==u.team and v.hp>0 and not v.unseen and (v.x-t.x)^2+(v.z-t.z)^2<=144 then return true end
    end
    return false
end

local function scan(s,u)
    local best,score=nil,math.huge
    if not u.think or s.time>=u.think then decide(s,u) end
    local backed=false
    for _,v in ipairs(s.drill.units) do
        if u.intent=="lane" and v.lane==u.lane and v.hp>0 then
            if v.team==u.team then
                if (v.x-u.x)^2+(v.z-u.z)^2<144 then backed=true end
            else best,score=consider(u,v,best,score,-1) end
        end
    end
    for _,v in ipairs(s.bots) do best,score=champion(s,u,v,best,score) end
    if u.team==2 then best,score=champion(s,u,s,best,score) end
    local goal=u.goal
    local pit=goal and goal.role=="baron" and s.calls and s.calls[u.team]
    u.grouping=nil
    if pit and (not pit.startPit or goal.hp<=0) then
        local steal=u.jungler and goal.hp>0 and goal.hp<=2*u.damage and distance(u,goal)<=11 and visible(u,goal)
        if not steal then
            u.grouping=true
            if pit.fallBack or (best and distance(best,goal)>15 and distance(u,goal)<16) then best=nil end
        end
    end
    if not u.grouping and goal and goal.neutral and goal.hp>0 and distance(u,goal)<=11 and visible(u,goal) then
        -- Finish a contested objective in execute range, otherwise peel first.
        if not best or goal.hp<=u.damage*2 or (u.jungler and goal.hp<goal.maxHp*.25) then best=goal end
    end
    local hold=false
    u.evade=nil
    for _,v in ipairs(s.structures) do
        if v.hp>0 and v.team~=u.team and distance(u,v)<15 then
            local lane=not v.lane or v.lane==u.lane
            -- Minions cannot protect a bot that has drawn a live retaliation lock.
            local marked=v.aggressor==u and (v.alertUntil or 0)>s.time
            if v.role=="Tower" and (marked or not screened(s,u,v)) then
                -- Locked towers can still shoot. Check both guards in the base.
                local d=distance(u,v)
                if d<12.6 and (not u.evade or d<distance(u,u.evade)) then u.evade=v end
                if d<13.6 and lane then hold=true end
                if best and distance(v,best)<12.6 and distance(u,best)>u.range+radius(best) then
                    best,score=nil,math.huge
                end
            elseif u.intent=="lane" and lane and not v.locked then
                if backed or v.role=="Tower" then
                    best,score=consider(u,v,best,score,1)
                elseif distance(u,v)<14 then hold=true end
            end
        end
    end
    if u.intent=="retreat" or u.evade then best=nil end
    -- Estimate motion from successive visible scans, never from a hidden destination.
    if best~=u.target then u.viaX,u.gx=nil,nil end
    u.leadX,u.leadZ=0,0
    if best and (best.bot or best==s) then
        if best==u.observed and s.time>u.observedAt and s.time-u.observedAt<=.32 then
            local span=s.time-u.observedAt
            local vx,vz=(best.x-u.observedX)/span,(best.z-u.observedZ)/span
            if vx*vx+vz*vz<=100 then u.leadX,u.leadZ=vx,vz end
        end
        u.observedX,u.observedZ,u.observedAt=best.x,best.z,s.time
        u.observed=best
    else u.observed=nil end
    u.target,u.hold=best,hold
end

-- Skip a basic that would leave a worker just above last-hit range while an
-- opposing champion watches and allied workers wear it down. Trade with that
-- champion instead when it stands in reach. Healthier workers are hit as usual.
local function waiting(s,u,v)
    if not v.slot or u.intent~="lane" or v.hp<=u.damage*1.35 or v.hp>u.damage*2.6 then return nil end
    local escorted=false
    for _,w in ipairs(s.drill.units) do
        if w.team==u.team and w.hp>0 and (w.x-v.x)^2+(w.z-v.z)^2<100 then escorted=true break end
    end
    if not escorted then return nil end
    local watched
    for _,e in ipairs(s.teams or s.bots) do
        if e.team~=u.team and e.hp>0 and not e.unseen and (e.x-u.x)^2+(e.z-u.z)^2<324 then
            if distance(u,e)<=u.range+radius(e) and visible(u,e) then return e end
            watched=true
        end
    end
    return watched
end

local function retreat(s,u,dt)
    local d=(u.x-(u.padX or u.homeX))^2+(u.z-(u.padZ or u.homeZ))^2
    if d<=4.15^2 then
        if not u.padX then u.hp=math.min(u.maxHp,u.hp+240*dt) end
        u.recall=nil
        return
    end
    local safe=d>18^2 and (not u.lastHurt or s.time-u.lastHurt>=2.5) and not u.immobile
    if safe then
        for _,v in ipairs(s.teams or s.bots) do
            if v.team~=u.team and v.hp>0 and not v.unseen and distance(u,v)<13 then safe=false break end
        end
    end
    if not safe then
        u.recall=nil
        travel(u,u.homeX,u.homeZ,dt)
    elseif not u.recall then
        u.recall=s.time+8
        u.gx,u.viaX=nil,nil
    elseif s.time>=u.recall then
        u.x,u.z=u.homeX,u.homeZ
        Bots.reset(u)
        u.intent,u.scan="retreat",0
        Impact.recall(s,"arrive",u)
    elseif s.time>=(u.wisp or 0) then
        Impact.recall(s,"channel",u)
        u.wisp=s.time+.2
    end
end

local function step(s,u,dt)
    if u.hp<=0 then return end
    if not u.waypoint then Bots.reset(u) end
    u.moving=false
    u.cd=math.max(0,u.cd-dt)
    u.immobile=(u.pinned or 0)>s.time
    u.walkRate=Gear.walkRate(s,u)
    if u.padX and (u.x-u.padX)^2+(u.z-u.padZ)^2<=4.15^2 then
        u.hp=math.min(u.maxHp,u.hp+240*dt)
        if u.book then
            u.book.mana=math.min(u.maxMana or Spells.maxMana,u.book.mana+160*dt)
            u.book.last=s.time
        end
    elseif u.padX then
        u.hp=math.min(u.maxHp,u.hp+3*dt)
    end
    if s.openUntil and s.time<s.openUntil then return end
    if (u.stunned or 0)>s.time then u.recall=nil return end
    u.retry,u.scan=u.retry-dt,u.scan-dt
    if u.goal and u.goal.unseen then u.goal,u.think,u.scan=nil,nil,0 end
    if u.target and u.target.unseen then u.target,u.scan=nil,0 end
    if u.strike and u.strike.unseen then u.attack,u.strike=nil,nil end
    if u.attack then
        local old,v=u.attack,u.strike
        u.attack=old+dt/(u.period*.61)
        if old<.45 and u.attack>=.45 and v and v.hp>0 and not (v.structure and v.locked)
            and distance(u,v)<=u.range+radius(v)+Combat.contactTolerance and visible(u,v) then
            s:botAttack(u,v,s.botBasic and s:botBasic(u,v) or u.damage)
        end
        if u.attack>=1 then u.attack,u.strike=nil,nil end
        return
    end
    if u.scan<=0 or (u.target and (u.target.hp<=0 or (u.target.structure and u.target.locked))) then
        u.scan=.15
        scan(s,u)
    end
    if u.intent=="retreat" and not u.cast then
        retreat(s,u,dt)
        return
    end
    u.recall=nil
    -- Finish committed casts but do not start one against a stale target.
    if s.botSpell and s:botSpell(u,dt,clear) then return end
    if u.evade then
        approach(u,2*u.x-u.evade.x,2*u.z-u.evade.z,dt)
        return
    end
    local v=u.target
    if v then
        -- Dodge a committed slam by stepping across its edge during the tell.
        if v.neutral and v.tell and v.tell<.54 and (u.x-v.tx)^2+(u.z-v.tz)^2<v.radius^2 then
            local side=u.team==1 and 1 or -1
            local dx,dz=v.x-u.x,v.z-u.z
            local a,b=u.x+side*dz,u.z-side*dx
            if open(a,b) then approach(u,a,b,dt) return end
        end
        u.yaw=math.atan(u.x-v.x,u.z-v.z)
        if distance(u,v)<=u.range+radius(v) then
            local hold=u.cd==0 and waiting(s,u,v)
            if hold and hold~=true then v=hold u.yaw=math.atan(u.x-v.x,u.z-v.z) hold=nil end
            if u.cd==0 and not hold then
                u.cd,u.attack,u.strike=u.period,0,v
            elseif u.cd>.08 and u.range>=6 and (v.botIndex or v==s) and distance(u,v)<u.range*.76 then
                -- Move during recovery only, stopping inside the next attack's reach.
                local d=math.max(.01,distance(u,v))
                local x,z=u.x+(u.x-v.x)/d,u.z+(u.z-v.z)/d
                if clear(u.x,u.z,x,z) then
                    local safe=true
                    for _,tower in ipairs(s.structures) do
                        if tower.role=="Tower" and tower.hp>0 and tower.team~=u.team
                            and (tower.x-x)^2+(tower.z-z)^2<156.25 then safe=false break end
                    end
                    if safe then approach(u,x,z,dt) end
                end
            end
        else approach(u,v.x,v.z,dt) end
        return
    end
    if u.hold and u.intent=="gank" then return end
    if u.goal then
        local goal=u.goal
        if u.grouping and goal.role=="baron" then
            -- The pit opens west. Group on opposite banks, outside the
            -- narrow mouth, with the ranged line a step behind the front.
            local side=u.team==1 and -1 or 1
            local x=goal.x-(u.range>=6 and 11 or 8)
            local z=goal.z+side*(s.calls[u.team].fallBack and 11 or 1)
            if (u.x-x)^2+(u.z-z)^2>1 then travel(u,x,z,dt) end
            return
        end
        if distance(u,goal)>1.5 then travel(u,goal.x,goal.z,dt) end
        return
    end
    if u.hold and not u.returning then return end
    if u.returning then
        local x,z=point(u,u.waypoint)
        if (u.x-x)^2+(u.z-z)^2>1 then travel(u,x,z,dt) return end
        u.returning,u.gx=nil,nil
    end
    if u.viaX then
        if (u.x-u.viaX)^2+(u.z-u.viaZ)^2<.36 then u.viaX=nil
        else approach(u,u.viaX,u.viaZ,dt) return end
    end
    local x,z=point(u,u.waypoint)
    if (u.x-x)^2+(u.z-z)^2<1 then
        -- Meet the first escort outside the outer turret before walking to the river.
        local release=s.teams and (u.lane==2 and 43 or 47) or 30
        if u.waypoint>=2*#routes[u.lane]+(u.lane==2 and 1 or 2) or (s.time<release and u.waypoint>=7) then return end
        u.waypoint=u.waypoint+1
        x,z=point(u,u.waypoint)
    end
    approach(u,x,z,dt)
end

function Bots.update(s,dt)
    if s.teams and s.time>=(s.nextCall or 0) then
        s.calls=s.calls or {{},{}}
        callLane(s,1,s.calls[1])
        callLane(s,2,s.calls[2])
        callPit(s,1,s.calls[1])
        callPit(s,2,s.calls[2])
        s.nextCall=s.time+1
    end
    for i,u in ipairs(s.bots) do
        step(s,u,dt)
        if u.hp>0 then
            for j=1,i-1 do
                local v=s.bots[j]
                local dx,dz=u.x-v.x,u.z-v.z
                local d=dx*dx+dz*dz
                if d<1.96 and v.hp>0 and not u.recall and not v.recall then
                    if d<.0001 then d,dz=.0001,.01 end
                    local span=sqrt(d)
                    local push=math.min(5*dt,(1.4-span)*.5)/span
                    dx,dz=dx*push,dz*push
                    if open(u.x+dx,u.z+dz) then u.x,u.z=u.x+dx,u.z+dz end
                    if open(v.x-dx,v.z-dz) then v.x,v.z=v.x-dx,v.z-dz end
                end
            end
        end
    end
end

return Bots
