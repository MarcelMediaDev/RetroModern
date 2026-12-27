-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-15
--  File:        Projects/TNRF/Scripts/Lua/Crowd.lua
--  Description: Worcester pedestrians select connected destinations, yield at crossings and walk by distance travelled.
-- =====================================================================================================================

local Crowd={}
local sqrt,min,max,abs=math.sqrt,math.min,math.max,math.abs
local groups={
    ["a3dfac3391865f6eb34917bb2d3f8df7"]="poses",
    ["5d2fbba3362f503fac6645af58c49985"]="river",
    ["4fe5bba44e0a512eb799b3c733979f6f"]="street",
    ["0799cbc1472b5450aba9a5496a9f4715"]="pub",
    ["222c90fe4a375e679d9564ba9401fdbe"]="market",
    ["60728aa952da536580945fc31426c641"]="quay",
}

-- Walkable links in local metres. A start is the current link, optional fraction
-- already walked and a wait in seconds. No timing marks are tied to the camera.
local maps={
    street={height=.14,
        nodes={{-5.35,-36},{-5.38,-21},{-5.26,-8},{-5.32,1},{-5.06,12.5},
               {-5.07,15},{-5.17,21},{-5.127,27},{-5.12,35},
               {5.18,-36},{5.48,-20},{5.47,-10},{5.49,1},{5.14,12.5},{5.11,19},{5.36,27},{5.32,34}},
        paths={{1,2,3,4,5,6,7,8,9},{10,11,12,13,14,15,16,17},{5,14}},
        -- The parked cars leave no passing room. Feed each narrow pavement in one
        -- direction and let the crossing join the stream at the opposite kerb.
        starts={{4,5,.31},{14,5},{11,10},{2,3},{16,15,.21},{13,12},{3,4},{17,16},{1,2},{15,14}},
        obstacles={{-4.65,35.36,.45},{-4.36,8.93,.46},{4.93,-17.31,.46}}},
    -- Sample the surveyed Severn rail at three-metre intervals. The footway slopes from 1.97 to 1.99.
    river={height=1.98,
        edge={145.29,142.51,140.29,137.76,136.4,134.32,131.15,131.04,129.79,126.65,124.93,123.15,
              122.15,122.18,121.04,118.76,117.51,117.29,116.51,116.29,115.51,115.4,115.4,114.76,114.4},
        nodes={{-104,139.51},{-95,133.4},{-83,126.79},{-74,120.15},{-65,118.04},{-56,114.29},{-41,112.4}},
        paths={{1,2,3,4,5,6,7}},starts={{2,3},{5,4},{6,7}}},
    -- The standalone Cathedral lighting study keeps its original short curved bank.
    study={height=2.025,
        nodes={{-9,-26.28},{-6,-23.46},{-3,-21.218},{0,-19.55},{6,-16.79},{11,-14.49}},
        paths={{1,2,3,4,5,6}},starts={{1,2},{3,4},{5,6}}},
    pub={height=.14,
        nodes={{-10.1,1.28},{-5.77,1.45},{-.32,1.62},{4.85,1.56},{9.84,1.18}},
        -- Two friends chat beyond the outdoor tables. Leave room behind the
        -- waiting pair for the two arrivals to slow to a stop.
        paths={{1,2,3,4,5}},starts={{1,2},{2,3},{4,5,.65,15},{5,4,0,15}}},
    -- At Blackpole the rail closes the patio's front edge. The two aisles beside the tables
    -- are separate from the narrow pavement between the storefront and the car park.
    market={height=.14,
        nodes={{-16.15,.69},{-10.22,.66},{-5.21,.52},{-.75,.51},{2.61,.63},
               {.57,-.63},{.57,-8.87},{2.85,-.63},{2.85,-8.87}},
        paths={{1,2,3,4,5},{6,7},{8,9}},starts={{1,2},{2,3},{3,4},{6,7,0,4.6},{9,8}}},
    quay={height=.43,
        nodes={{-7.61,7.99},{-4.17,7.13},{-.34,7.06},{3.64,7.32},{8.64,8.57},{12.17,7.81},
               {1.11,9.43},{-4.62,9.16}},
        paths={{1,2,3,4,5,6},{8,7,4},{3,7}},starts={{1,2},{4,5,0,1.45},{3,4},{7,8}},
        obstacles={{5.657,7.315,.52}}},
}
for _,map in pairs(maps) do
    local links={}
    for i=1,#map.nodes do links[i]={} end
    for _,path in ipairs(map.paths) do
        for i=2,#path do
            local u,v=path[i-1],path[i]
            links[u][#links[u]+1]=v
            links[v][#links[v]+1]=u
        end
    end
    map.links=links
end

local function random(p)
    -- Per-agent choices stay reproducible across previews without changing the game's random stream.
    p.seed=(p.seed*48271)%2147483647
    return p.seed/2147483647
end

local function place(p,map,i)
    local first=map.starts[i]
    local x,z=map.nodes[first[1]][1],map.nodes[first[1]][2]
    local goal=map.nodes[first[2]]
    local offset=first[3] or 0
    x,z=x+(goal[1]-x)*offset,z+(goal[2]-z)*offset
    p.x,p.z,p.vx,p.vz=x,z,0,0
    p.from,p.to,p.seed=first[1],first[2],971*i+427
    p.yaw=math.atan(goal[1]-x,goal[2]-z)
    p.pause,p.frame,p.rest,p.look=first[4] or 0,0,0,false
    p.pace=(1.02+.42*random(p))*p.scale
    p.pace=p.pace+.27*random(p)
    p.phase=random(p)
    if p.pause>0 then
        p.rest=p.phase*5
        p.look=i%2==0
    else
        p.vx,p.vz=math.sin(p.yaw)*p.pace,math.cos(p.yaw)*p.pace
    end
end

function Crowd.start(root,film)
    local state={frames={},zones={}}
    local children=root:getChildren()
    for _,group in ipairs(children) do
        local key=assert(groups[group.guid],"Unknown pedestrian group")
        if key=="poses" then
            -- Shared, inactive mesh references bring the entire clip library into the scene import.
            for i,pose in ipairs(group:getChildren()) do
                state.frames[i]=pose:getProperty("MeshRenderer","mesh")
            end
        else
            local map=key=="river" and not film and #children==2 and maps.study or maps[key]
            local zone={object=group,map=map,agents={},looping=not film and #children==2}
            for i,walker in ipairs(group:getChildren()) do
                local tr=walker:getTransform()
                local p={object=walker,tr=tr,scale=tr.scale.y}
                place(p,map,i)
                zone.agents[i]=p
            end
            state.zones[key]=zone
        end
        group.active=false
    end
    assert(#state.frames==90,"Missing walker poses")
    return state
end


local function choose(p,map)
    local choices=map.links[p.to]
    -- Continue along the same footway wherever possible. A change of
    -- destination is a reason to stop, an intermediate waypoint isn't.
    local nextNode,best=choices[1],-2
    for _,id in ipairs(choices) do
        if id~=p.from then
            local node=map.nodes[id]
            local heading=math.atan(node[1]-p.x,node[2]-p.z)
            local alignment=math.cos(heading-p.yaw)
            if alignment>best then best,nextNode=alignment,id end
        end
    end
    if map==maps.street then
        if p.to==5 and p.from==14 then nextNode=6 end
        if p.to==14 and p.from==15 and random(p)<.7 then nextNode=5 end
    end
    p.from,p.to=p.to,nextNode
    if #choices==1 then
        p.pause=9+random(p)*6
        p.look=random(p)<.66
    end
end

local function steer(p,zone,dt,taxiZ,cameraX,cameraZ)
    local map=zone.map
    local goal=map.nodes[p.to]
    local x,z=p.x,p.z
    local dx,dz=goal[1]-x,goal[2]-z
    local length=sqrt(dx*dx+dz*dz)
    if length<.47 then
        choose(p,map)
        goal=map.nodes[p.to]
        dx,dz=goal[1]-x,goal[2]-z
        length=sqrt(dx*dx+dz*dz)
    end
    dx,dz=dx/length,dz/length
    local pace=p.pace
    -- Ease onto the last paving slab before settling into a waiting pose.
    if #map.links[p.to]==1 then pace=min(pace,max(0,(length-.37)*1.7)) end
    local crossing=map==maps.street and (p.from==5 and p.to==14 or p.from==14 and p.to==5)
    local waiting=false
    if crossing and taxiZ then
        -- Foregate runs the car at 4.45 m/s in the study and 1.2 times that in the film.
        -- Reserve a gap at the faster speed plus room to clear the far wing.
        local ahead=(1.74-x)*dx
        local carDistance=12.5-taxiZ
        if ahead>=0 and abs(x)>4.38 and carDistance> -3.5 and carDistance<3.5+5.34*(ahead+2)/pace then
            waiting=true
            pace=0
        end
    end
    if p.pause>0 then
        p.pause=max(0,p.pause-dt)
        pace=0
    end
    local lateral=0
    for _,neighbor in ipairs(zone.agents) do
        if neighbor~=p then
            local ax,az=neighbor.x-x,neighbor.z-z
            local forward=dx*ax+dz*az
            local side=dz*ax-dx*az
            if forward>0 and forward<3 and abs(side)<1.05 then
                local ahead=neighbor.vx*dx+neighbor.vz*dz
                if ahead<-.15 then
                    lateral=lateral-(3-forward)*(1.05-abs(side))
                else
                    -- Match the person ahead. Avoid sidestepping into furniture
                    -- and using the same gap as an oncoming pedestrian.
                    pace=min(pace,max(0,ahead+1.45*(forward-1.38)))
                end
            end
        end
    end
    if cameraX and cameraZ then
        local ax,az=cameraX-x,cameraZ-z
        local forward=dx*ax+dz*az
        local side=dz*ax-dx*az
        if forward>-.5 and forward<3 and abs(side)<1.32 then
            lateral=lateral+(side>=0 and -1 or 1)*(3-forward)*(1.32-abs(side))
        end
    end
    lateral=max(-1.09,min(1.09,lateral))
    local speed=pace/sqrt(1+lateral*lateral)
    local vx,vz=(dx+dz*lateral)*speed,(dz-dx*lateral)*speed
    -- Lead a corner with the shoulders. A pedestrian leaving a stop should
    -- finish turning before stepping off, particularly in the looping studies.
    if pace>.2 or waiting then
        local turn=(math.atan(dx+dz*lateral,dz-dx*lateral)-p.yaw+math.pi)%(2*math.pi)-math.pi
        local step=turn*(1-math.exp(-7*dt))
        p.yaw=p.yaw+max(-3.25*dt,min(3.25*dt,step))
        if abs(turn)>1.05 and p.vx*p.vx+p.vz*p.vz<.04 then vx,vz=0,0 end
    end
    -- Smooth changes in speed and heading, including a pause at the kerb.
    local alpha=1-math.exp(-6*dt)
    p.nextX=p.vx+(vx-p.vx)*alpha
    p.nextZ=p.vz+(vz-p.vz)*alpha
    p.crossing=crossing
end

-- Resolve residual closing velocity after steering, including queues where an agent is looking away.
local function separate(agents,dt)
    for i=2,#agents do
        local a=agents[i]
        for j=1,i-1 do
            local b=agents[j]
            local x,z=a.x-b.x,a.z-b.z
            local d2=x*x+z*z
            if d2<1 and d2>1e-8 then
                local d=sqrt(d2)
                x,z=x/d,z/d
                local closing=(b.nextX-a.nextX)*x+(b.nextZ-a.nextZ)*z
                local impulse=.5*(closing-min(2,(d-.98)/dt))
                if impulse>0 then
                    a.nextX,a.nextZ=a.nextX+x*impulse,a.nextZ+z*impulse
                    b.nextX,b.nextZ=b.nextX-x*impulse,b.nextZ-z*impulse
                end
            end
        end
    end
end

local function advance(p,map,dt,frames)
    p.vx,p.vz=p.nextX,p.nextZ
    local x,z=p.x+dt*p.vx,p.z+dt*p.vz
    local y=map.height
    if map.obstacles then
        for _,obstacle in ipairs(map.obstacles) do
            local u,v=x-obstacle[1],z-obstacle[2]
            local d2=u*u+v*v
            if d2<obstacle[3]^2 and d2>1e-8 then
                local factor=obstacle[3]/sqrt(d2)
                x,z=obstacle[1]+u*factor,obstacle[2]+v*factor
            end
        end
    end
    if map==maps.street then
        if p.crossing then
            z=max(11.77,min(13.22,z))
            y=.017+.123*max(0,min(1,(abs(x)-3.42)/.28))
        elseif map.nodes[p.to][1]<0 then
            -- Four parked cabs intrude on the pavement north of the bridge.
            local cabs=max(0,min(1,(-z-5)/2,(z+32)/2))
            x=max(-5.61,min(-4.55-.36*cabs,x))
        else
            x=max(4.51,min(5.76,x))
        end
    elseif map==maps.pub then
        -- Keep clear of the two outside tables and their chairs.
        local chairs=max(0,min(1,2.1-min(abs(x+2.34),abs(x-3.03))))
        z=max(.91+.50*chairs,min(1.91,z))
    elseif map==maps.market then
        if p.to<=5 then
            local bollards=max(0,min(1,x+8.73,1.42-x))
            z=max(.39,min(.903-.299*bollards,z))
        else
            local aisle=p.to<=7 and .57 or 2.85
            x=max(aisle-.142,min(aisle+.142,x))
            z=max(-9.02,min(-.49,z))
        end
    elseif map==maps.quay then
        x=max(-7.96,min(12.86,x))
        z=max(6.82,min(9.743,z))
        if x>=4.79 and z>=6.658 then y=.435 end
    elseif map==maps.river then
        local s=max(0,min(#map.edge-1.001,(x+107)/3))
        local i=math.floor(s)+1
        local edge=map.edge[i]+(map.edge[i+1]-map.edge[i])*(s-i+1)
        z=max(edge-4.45,min(edge-1.984,z))
        y=1.97+.02*(edge-z-.37)/4.73
    elseif map==maps.study then
        local bank=-19.55+.46*x-.032*min(x,0)^2
        z=max(bank-.29,min(bank+.39,z))
    end
    local dx,dz=x-p.x,z-p.z
    local travel=sqrt(dx*dx+dz*dz)
    local index
    if travel>(p.frame<=30 and .09 or .22)*dt then
        -- Tevy's planted foot moves 1.30 metres per cycle at native scale.
        p.phase=(p.phase+travel/(1.30*p.scale))%1
        index=1+math.floor(p.phase*30)
        p.rest=0
    else
        p.rest=(p.rest+dt)%5
        if p.look then index=51+math.floor(8*p.rest)
        else index=31+math.floor(4*p.rest) end
    end
    if index~=p.frame then
        p.object:setProperty("MeshRenderer","mesh",frames[index])
        p.frame=index
    end
    p.x,p.z=x,z
    p.tr.position=Vec3(x,y,z)
    p.tr.rotation=Quat.fromEuler(0,math.deg(p.yaw),0)
end

function Crowd.update(state,dt,key,taxiZ,cameraX,cameraZ)
    local zone=state.zones[key]
    if state.current~=zone then
        if state.current then state.current.object.active=false end
        if zone then
            -- A paused preview can start on a zero-length frame. Place everyone before showing the group.
            if dt<=0 then
                for _,p in ipairs(zone.agents) do
                    p.nextX,p.nextZ=p.vx,p.vz
                    advance(p,zone.map,0,state.frames)
                end
            end
            zone.object.active=true
        end
        state.current=zone
    end
    if not zone or dt<=0 then return end
    -- All walkers see the same neighbourhood before any of them moves.
    dt=min(dt,.1)
    -- The two standalone studies cut back to the start of their rails (7 m
    -- and 81 m in Z). Restart the walkers there too, reusing the same actors.
    if zone.looping and cameraZ and zone.lastZ and cameraZ-zone.lastZ>5 then
        for i,p in ipairs(zone.agents) do place(p,zone.map,i) end
    end
    -- The Foregate camera sweeps across the footway faster than a pedestrian can sidestep.
    -- Estimate its closest approach, ignoring discontinuities when the study loops.
    local vx,vz=0,0
    if cameraX and cameraZ and zone.lastX and zone.lastZ and zone.map==maps.street then
        local dx,dz=cameraX-zone.lastX,cameraZ-zone.lastZ
        if dx*dx+dz*dz<(10*dt)^2 then vx,vz=dx/dt,dz/dt end
    end
    zone.lastX,zone.lastZ=cameraX,cameraZ
    for _,p in ipairs(zone.agents) do
        local lead=0
        if vx~=0 or vz~=0 then
            local u,v=p.vx-vx,p.vz-vz
            lead=max(0,min(1.5,((cameraX-p.x)*u+(cameraZ-p.z)*v)/max(.01,u*u+v*v)))
        end
        steer(p,zone,dt,taxiZ,cameraX and cameraX+lead*vx,cameraZ and cameraZ+lead*vz)
    end
    separate(zone.agents,dt)
    for _,p in ipairs(zone.agents) do advance(p,zone.map,dt,state.frames) end
end

return Crowd
