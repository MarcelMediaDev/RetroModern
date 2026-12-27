-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Vision.lua
--  Description: Share line of sight between allied units while preserving High Street's brush cover.
-- =====================================================================================================================

local Vision={}
local floor,sqrt=math.floor,math.sqrt

-- Half-metre silhouettes measured from Art/groves.py shrub centres and
-- radii after bank trimming. Rows start at 2*z, followed by inclusive 2*x
-- spans. The north and south riverbanks really are different widths.
local cover={}
for id,rows in ipairs({
    {-27,-15,8,-15,8,-15,8,-15,8,-15,8,-15,7,-15,7,-14,5},
    {16,-11,9,-12,17,-12,18,-12,17,-12,17,-12,15,-13,14,-12,13,-11,-11},
    {54,17,17,16,21,15,21,15,22,15,21,15,21,15,20,14,19,15,19,14,19,14,19,15,19,17,18},
    {84,31,32,31,33,30,35,31,35,32,36,31,35,30,34,31,33,32,32},
    {104,-32,-30,-36,-29,-37,-29,-37,-29,-37,-28,-36,-28,-36,-29,-36,-31},
    {80,-60,-58,-62,-57,-63,-56,-65,-55,-65,-55,-65,-56,-65,-58,-64,-58,-62,-60},
    {56,80,82,76,82,75,82,74,83,73,83,73,83,73,83,73,80,73,75},
    {-66,-20,-19,-21,-15,-21,-14,-21,-14,-21,-15,-21,-15,-20,-15,-17,-15,-21,-15,-22,-15,-22,-15,-22,-16,-18,-16},
    {-96,-30,-28,-30,-26,-30,-25,-32,-24,-33,-24,-34,-25,-34,-26,-36,-26,-36,-27,-36,-28,-35,-30,-33,-30,-32,-30},
    {-112,35,39,31,40,29,40,29,39,29,40,29,40,30,40,30,36,30,31},
    {-88,60,63,58,63,57,64,55,65,55,65,55,64,56,62,57,61,57,60},
    {-64,-75,-74,-82,-73,-83,-73,-83,-73,-83,-73,-83,-73,-83,-73,-82,-74,-81,-79},
}) do
    local z=rows[1]
    for i=2,#rows,2 do
        for x=rows[i],rows[i+1] do cover[z*1024+x]=id end
        z=z+1
    end
end

function Vision.brush(x,z)
    return cover[floor(z*2+.5)*1024+floor(x*2+.5)]
end

local function active(u,time)
    return u.hp>0 and (not u.expires or u.expires>time) and (u.disabledUntil or 0)<=time
end

-- Bucket observers by the cells they can reach. Reuse the lists between
-- ticks and check exact positions on demand, even during a dash.
local function index(state,list,r,time)
    if not list then return end
    for _,u in ipairs(list) do
        if active(u,time) then
            local bins=state[u.team]
            local radius=r or 11.5
            local margin=radius+1
            for j=floor((u.z-margin)/12),floor((u.z+margin)/12) do
                for i=floor((u.x-margin)/12),floor((u.x+margin)/12) do
                    local k=j*64+i
                    local bucket=bins[k]
                    if not bucket then bucket={} bins[k]=bucket end
                    local n=#bucket
                    bucket[n+1],bucket[n+2]=u,radius*radius
                end
            end
        end
    end
end

function Vision.update(s,dt)
    if not s.teams then return end
    local state=s.vision
    local count=s.wards and #s.wards or 0
    if not state then
        state={{},{},edge={}}
        s.vision=state
    elseif state.next>s.time and dt>0 and state.count==count then return end
    state.count=count
    state.next=s.time+1/12
    for team=1,2 do
        for _,bucket in pairs(state[team]) do
            for i=#bucket,1,-1 do bucket[i]=nil end
        end
    end
    -- League's sight ratios at High Street's combat scale, where reach and tower range run at about 0.73.
    index(state,s.teams,17.5,s.time)
    index(state,s.structures,17.5,s.time)
    index(state,s.drill and s.drill.units,15.5,s.time)
    index(state,s.wards,nil,s.time)
end

local function visible(s,team,x,z,hiddenWard,targetRadius,shade,exposed)
    local state=s.vision
    if not state then return true,0 end
    local bucket=state[team][floor(z/12)*64+floor(x/12)]
    if not bucket then return false,1 end
    local brush=not exposed and Vision.brush(x,z)
    local alpha=1
    for i=1,#bucket,2 do
        local v=bucket[i]
        local dx,dz=x-v.x,z-v.z
        local d=dx*dx+dz*dz
        if d<=bucket[i+1] and active(v,s.time) and (not hiddenWard or v.control or v.structure)
            and (not brush or Vision.brush(v.x,v.z)==brush) then
            -- A structure occupies impassable cells. Cast the same supercover
            -- ray as movement, but terminate at the closest face of the fort.
            local from,tx,tz=v,x,z
            if v.structure or targetRadius then
                local len=sqrt(d)
                local a=v.structure and (v.radius or 1.5)+.8 or 0
                local b=targetRadius and targetRadius+.8 or 0
                if len<=a+b then return true,0 end
                if a>0 then
                    from=state.edge
                    from.x,from.z=v.x+dx*a/len,v.z+dz*a/len
                end
                tx,tz=x-dx*b/len,z-dz*b/len
            end
            if s:botVisible(from,tx,tz) then
                if not shade then return true end
                local t=1+(sqrt(d)-sqrt(bucket[i+1]))/3
                if t<=0 then return true,0 end
                if t<alpha then alpha=t end
            end
        end
    end
    return false,alpha
end

function Vision.fog(s,team,x,z)
    local _,alpha=visible(s,team,x,z,false,nil,true)
    return alpha*alpha*(3-2*alpha)
end

function Vision.point(s,team,x,z)
    return (visible(s,team,x,z,false))
end

function Vision.seen(s,team,u)
    if u.team==team then return true end
    local exposed=(u.revealedUntil or 0)>s.time
    -- Ward detection already checks detector range. Combat only cancels brush cover.
    if u.ward and exposed then return true end
    return (visible(s,team,u.x,u.z,u.ward and not u.control,u.structure and u.radius,false,exposed))
end

return Vision
